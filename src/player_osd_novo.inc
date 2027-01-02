// OSD DO PLAYER NA TV (Fluxo 11, estudo 08, Revela e Lente).
// Incluido por player.c: usa os estados estaticos de la. Medidas em 1920 x 1080.
// So TV, filme e serie; canal ao vivo, toque e janela estreita seguem no OSD de antes.
// Foco nunca tem contorno: e superficie clara, tamanho e sombra.
#define OSDN_BARRA_Y PLR_BARRA_Y
#define OSDN_BARRA_H 4.0f
#define OSDN_TRILHO_CY (OSDN_BARRA_Y + OSDN_BARRA_H * 0.5f)
#define OSDN_BTN_CY  (NV_VTELA_H - 106.0f)
#define OSDN_MARGEM  NV_ILHA_MARGEM_D

// Cinco desenhos do grupo de botoes para comparar na TV; 5 = o OSD de antes.
#ifdef NV_PLAYER_DEBUG
static const char *OSDN_VAR_NOME[] = { "Revela", "Material da Ilha", "Vidro liso", "Vidro com brilho", "Botão com nome", "Atual" };
static const char *OSDN_VEU_NOME[] = { "Leve", "Médio", "Forte" };
#endif
enum { OSDN_VAR_N = 6, OSDN_VEU_N = 3 };
static const struct { float i, g, p, z; int caixa, nome; } OSDN_VAR[] = {
  { 64, 12, 0, 34, 0, 0 }, { 52, 6, 6, 28, 1, 0 }, { 60, 4, 6, 28, 2, 0 }, { 60, 4, 6, 28, 3, 0 }, { 68, 16, 0, 28, 0, 1 } };
static int osdnVar = 0, osdnVeu = 1;

#ifdef NV_PLAYER_DEBUG
// A escolha da TV de teste sobrevive ao fechar do app.
static void osdnLer(void) {
  static int lido;
  char *t;
  if (lido) return;
  lido = 1;
  t = dados_ler("player-debug.txt");
  if (!t) return;
  { int v = 0, u = 1;
    if (sscanf(t, "%d %d", &v, &u) == 2) {
      if (v >= 0 && v < OSDN_VAR_N) osdnVar = v;
      if (u >= 0 && u < OSDN_VEU_N) osdnVeu = u;
    } }
  free(t);
}
static void osdnGravar(void) {
  char b[16];
  snprintf(b, sizeof b, "%d %d", osdnVar, osdnVeu);
  dados_gravar("player-debug.txt", b);
}
static const char *osdnTesteValor(int veu) { osdnLer(); return veu ? OSDN_VEU_NOME[osdnVeu] : OSDN_VAR_NOME[osdnVar]; }
static void osdnTesteCiclar(int veu) {
  osdnLer();
  if (veu) osdnVeu = (osdnVeu + 1) % OSDN_VEU_N; else osdnVar = (osdnVar + 1) % OSDN_VAR_N;
  osdnGravar();
}
#endif

static int osdNovo(void) {
#ifdef NV_PLAYER_DEBUG
  osdnLer();
#endif
  return osdnVar < 5 && layout_tv_ativo() && !telefoneui_ativo() && !ehCanal() &&
         NV_VTELA_W - PLR_MARGEM * 2.0f >= 1280.0f;
}

static int osdRevela(void) { return osdNovo() && osdnVar == 0; }

#define osdnMola anim_mola_exata
typedef struct { float x, v; } OsdnM;
static struct {
  OsdnM foco[PLR_NBTNS], dx[PLR_NBTNS], viz[PLR_NBTNS], larg[PLR_NBTNS], cab;
  int botao, pronto;
  float infoA, ini, fim;
  float extra[PLR_NBTNS], saida;
  unsigned char pediu[PLR_NBTNS];
  int anterior;
  OsdnM toque;
  AnimRelogio t; Uint32 trocou, abriu;
} osdn = { .botao = -1 };

static void osdnReiniciar(void) {
  memset(&osdn, 0, sizeof osdn);
  osdn.botao = -1;
  osdnPressao = 0;
}

static const char *osdnIcone(int i) {
  switch (i) {
    case PLR_PLAY:      return tocando ? "po_pausa" : "po_play";
    case PLR_PROXIMO:   return "po_proximo";
    case PLR_CC:        return "po_legendas";
    case PLR_FONTES:    return "po_fontes";
    case PLR_EPISODIOS: return "po_episodios";
    case PLR_OPTIONS:   return "po_opcoes";
    default:            return iconeBotao(i);
  }
}
static int osdnEsquerda(int i) { return i == PLR_PLAY || i == PLR_PROXIMO || i == PLR_PARTE_ANT || i == PLR_PARTE_PROX; }

// Texto claro direto sobre o video: sombra curta de 1 px para a cena clara.
static void osdnTexto(TxtEstilo e, const char *s, float x, float y, float max, int dir, float a) {
  if (!s || !s[0] || a < 0.004f) return;
  { TxtLinha n = txt_linha_corta(e, s, 0, 0, 0, 255, max), l = txt_linha_corta(e, s, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, max);
    float xx = dir ? x - (float)l.w : x, yy = y - (float)l.h * 0.5f;
    txt_desenhar_alpha(n, xx, yy + 1.5f, a * 0.45f);
    txt_desenhar_alpha(l, xx, yy, a); }
}

static float osdnVeuK(void) { return osdnVeu == 0 ? 0.75f : 1.0f; }
static void osdnVeus(float a) {
  static const float pt[] = { 0.0f, 1.0f };
  // Ao buscar, o tempo e o capítulo sobem junto com os quadros. Desloque
  // os pontos do mesmo véu para manter a leitura sobre uma cena clara.
  float busca = anim_clamp(seekAnim, 0, 1);
  float altura = 620.0f + 280.0f * busca;
  float p[] = { 0.0f, 0.23f, 0.58f - 0.16f * busca, 1.0f };
  float k = osdnVeuK() * a;
  // A faixa escurece junto ao texto e aos botões, mesmo em uma cena branca.
  unsigned c[4] = {0, (unsigned)(48 * k), (unsigned)anim_mistura(170 * k, 198 * a, busca),
                   (unsigned)anim_mistura(227 * k, 227 * a, busca)}, t[2];
  gfx_degrade((GfxRect){ 0, NV_VTELA_H - altura, NV_VTELA_W, altura }, 0, 0, 4, p, c);
  if (osdnVeu == 2) {
    static const float forte[] = { 0.0f, 0.45f, 1.0f };
    c[1] = (unsigned)(0.18f * a * 255.0f); c[2] = (unsigned)(0.24f * a * 255.0f);
    gfx_degrade((GfxRect){ 0, NV_VTELA_H - 800, NV_VTELA_W, 800 }, 0, 0, 3, forte, c);
  }
  if (cheio < 0.01f) return;   // so a barra: nada no alto, nada a escurecer
  t[0] = (unsigned)(48 * a * cheio); t[1] = 0;
  gfx_degrade((GfxRect){ 0, 0, NV_VTELA_W, 220 }, 0, 0, 2, pt, t);
}

static void osdnBarra(float x, float w, float frac, float buf, float atual, int fantasma,
                      const float *ticks, int nt, const float *marcas, int nm, float a) {
  float f = anim_clamp(osdn.cab.x, 0, 1), cy = OSDN_TRILHO_CY;
  float h = OSDN_BARRA_H * (1.0f + 0.7f * f), y = cy - h * 0.5f, ini[MKV_MAX_CAPS + 2];
  int n = 0, i;
  ini[n++] = 0.0f;
  for (i = 0; i < nt && n < MKV_MAX_CAPS + 1; i++)
    if (ticks[i] > 0.005f && ticks[i] < 0.995f && ticks[i] - ini[n - 1] > 0.005f) ini[n++] = ticks[i];
  ini[n] = 1.0f;
  for (i = 0; i < n; i++) {
    float x0 = x + w * ini[i] + (i ? 2.0f : 0.0f), x1 = x + w * ini[i + 1] - (i + 1 < n ? 2.0f : 0.0f);
    float fim = fminf(x1, x + w * frac), bf = fminf(x1, x + w * buf);
    if (x1 - x0 < 2.0f) continue;
    gfx_cor((GfxRect){ x0, y, x1 - x0, h }, 0.25f, 1, 1, 1, 0.24f * a);
    if (bf > x0 + 1.0f && bf > fim) gfx_cor((GfxRect){ x0, y, bf - x0, h }, 0.25f, 1, 1, 1, 0.20f * a);
    if (fim > x0 + 1.0f) gfx_cor((GfxRect){ x0, y, fim - x0, h }, 0.25f, GFX_TOK_RGB(NV_C_HOME21_C_F6F6FA), a);
  }
  for (i = 0; i < nm; i++)
    if (marcas[i] > 0.002f && marcas[i] < 0.998f)
      gfx_cor((GfxRect){ x + w * marcas[i] - 3.0f, y - 11.0f, 6.0f, 6.0f }, 0.5f, 1, 1, 1, 0.88f * a);
  if (fantasma && fabsf(atual - frac) * w >= 7.0f)
    gfx_cor((GfxRect){ x + w * atual - 2.0f, cy - 9.0f, 4.0f, 18.0f }, 0.5f, 1, 1, 1, 0.66f * a);
  { float r = 7.0f * (1.0f + 0.32f * f), cx = x + w * frac;
    for (i = 2; i > 0; i--) { float R = r + 1.5f * i; gfx_cor((GfxRect){ cx - R, cy - R + 1.0f, R * 2, R * 2 }, 0.5f, 0, 0, 0, 0.18f * a); }
    gfx_cor((GfxRect){ cx - r, cy - r, r * 2, r * 2 }, 0.5f, 1, 1, 1, a); }
}

#include "player_osd_selos.inc"
#include "player_osd_revela.inc"

// A coluna do dígito é fixa. A área reservada depende da duração inteira,
// para a barra não saltar quando o contador cruza uma hora ou dez minutos.
static void osdnTempo(const char *tempo, int restante, float passo, float a) {
  TxtEstilo e = TXT_PA_CAP;
  float sep = (float)txt_largura(e, ":"), menos = (float)txt_largura(e, "−");
  float x = OSDN_MARGEM;
  if (restante) {
    x = NV_VTELA_W - OSDN_MARGEM - menos;
    for (const char *p = tempo; *p; p++) x -= *p == ':' ? sep : passo;
    osdnTexto(e, "−", x, OSDN_TRILHO_CY, menos, 0, a);
    x += menos;
  }
  for (const char *p = tempo; *p; p++) {
    char b[2] = {*p, 0};
    float w = (float)txt_largura(e, b), cel = *p == ':' ? sep : passo;
    osdnTexto(e, b, x + (cel - w) * 0.5f, OSDN_TRILHO_CY, w, 0, a);
    x += cel;
  }
}

static float osdnTempoReserva(double dur, float passo) {
  int horas = (int)(dur / 3600.0 + 0.5 / 3600.0);
  float w = 4 * passo + (float)txt_largura(TXT_PA_CAP, ":");
  if (horas) w += (float)txt_largura(TXT_PA_CAP, ":");
  while (horas > 0) { w += passo; horas /= 10; }
  return fmaxf(92, w + 18);
}

static void osdnCaixa(int tipo, GfxRect r, float a) {
  int solido = !ajustes_vidro();
  float raio = r.h * 0.5f;
  if (tipo == 1) plrui_material_video(r, raio, a);
  else if (solido) gfx_cor(r, 0.5f, tipo == 2 ? 0.204f : 0.075f, tipo == 2 ? 0.212f : 0.078f, tipo == 2 ? 0.243f : 0.090f, a);
  else if (tipo == 2) gfx_cor(r, 0.5f, 1, 1, 1, 0.14f * a);
  else {
    plrui_superficie(r, raio, 1.0f, 0.18f * a, 1.0f, 0.08f * a);
    gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.22f * a);
  }
}

static void osdnBotoes(Uint32 agora, float dt, float a) {
  const float vI = OSDN_VAR[osdnVar].i, vG = OSDN_VAR[osdnVar].g, vP = OSDN_VAR[osdnVar].p, vZ = OSDN_VAR[osdnVar].z;
  const int nome = OSDN_VAR[osdnVar].nome, red = playerAnimReduzida();
  PlrAcao ac[PLR_NBTNS];
  int n = transporteAcoes(ac), k, foco = !barraFoco && !capFoco && !scrubbing && !skipFoco ? botao : -1, pf = -1, seg;
  float x[PLR_NBTNS], w[PLR_NBTNS], e = osdn.ini + vP, d = osdn.fim - vP;   // o circulo do foco encosta nas pontas da barra
  int ne = 0;
  for (k = 0; k < n; k++) { if (ac[k].id == foco) pf = k; if (osdnEsquerda(ac[k].id)) ne++; }
  // Seta segurada: a luz so acende e apaga, sem mola nem vizinho.
  seg = agora - osdn.trocou < 140;
  if (foco != osdn.botao) {
    int de = -1;
    for (k = 0; k < n; k++) if (ac[k].id == osdn.botao) de = k;
    if (!red && !seg && de >= 0 && pf >= 0 && osdnEsquerda(osdn.botao) == osdnEsquerda(foco))
      osdn.dx[foco].x = pf > de ? -9.0f : 9.0f;
    osdn.trocou = agora; osdn.botao = foco;
  }
  for (k = 0; k < n; k++) {
    int i = ac[k].id, on = i == foco;
    float alvoW = nome && on ? 20.0f + vZ + 10.0f + (float)txt_largura(TXT_G23B, i18n(rotuloBotao(i))) + 24.0f : vI;
    float viz = !red && !seg && pf >= 0 && abs(k - pf) == 1 && osdnEsquerda(i) == osdnEsquerda(foco) ? (k > pf ? 3.0f : -3.0f) : 0.0f;
    if (osdn.larg[i].x < 1.0f || osdn.pronto != osdnVar + 1) { osdn.larg[i].x = alvoW; osdn.larg[i].v = 0; }
    if (red) {
      osdn.foco[i].x = passoFadeReduzido(osdn.foco[i].x, on ? 1.0f : 0.0f, dt); osdn.foco[i].v = 0;
      osdn.larg[i].x = alvoW; osdn.dx[i].x = osdn.viz[i].x = 0.0f;
    } else {
      osdnMola(&osdn.foco[i].x, &osdn.foco[i].v, on ? 1.0f : 0.0f, dt, 22.0f, on && !seg ? 0.72f : 1.0f);
      osdnMola(&osdn.larg[i].x, &osdn.larg[i].v, alvoW, dt, 18.0f, 0.90f);
      osdnMola(&osdn.dx[i].x, &osdn.dx[i].v, 0.0f, dt, 20.0f, 0.86f);
      osdnMola(&osdn.viz[i].x, &osdn.viz[i].v, viz, dt, 20.0f, 0.90f);
    }
    w[k] = osdn.larg[i].x;
  }
  osdn.pronto = osdnVar + 1;
  for (k = 0; k < ne; k++) { x[k] = e; e += w[k] + vG; }
  for (k = n - 1; k >= ne; k--) { d -= w[k]; x[k] = d; d -= vG; }
  if (OSDN_VAR[osdnVar].caixa) {
    float y = OSDN_BTN_CY - vI * 0.5f - vP, h = vI + vP * 2.0f;
    if (ne > 0) osdnCaixa(OSDN_VAR[osdnVar].caixa, (GfxRect){ x[0] - vP, y, x[ne - 1] + w[ne - 1] - x[0] + vP * 2.0f, h }, a);
    if (n > ne) osdnCaixa(OSDN_VAR[osdnVar].caixa, (GfxRect){ x[ne] - vP, y, x[n - 1] + w[n - 1] - x[ne] + vP * 2.0f, h }, a);
  }
  for (seg = 0; seg < 2; seg++) for (k = 0; k < n; k++) {
    int i = ac[k].id;
    if ((i == foco) != seg) continue;   // o focado por ultimo, por cima dos vizinhos
    { float f = osdn.foco[i].x, fc = anim_clamp(f, 0.0f, 1.0f), al = a * (ac[k].habilitada ? 1.0f : 0.35f);
      float z = red ? 1.0f : 1.0f + (nome ? 0.04f : 0.10f) * f, W = w[k] * z, H = vI * z, ic = vZ * z;
      float cx = x[k] + w[k] * 0.5f + osdn.dx[i].x + osdn.viz[i].x, cy = OSDN_BTN_CY - (red ? 0.0f : 2.5f * f);
      GfxRect r = { cx - W * 0.5f, cy - H * 0.5f, W, H };
      int aberto_ = nome && w[k] > vI + 1.0f;
      float ix = r.x + (aberto_ ? 20.0f * z : (H - ic) * 0.5f), t = 0.953f + (0.043f - 0.953f) * fc;
      if (nome) {
        if (ajustes_vidro()) plrui_superficie(r, H * 0.5f, 1.0f, 0.18f * al * (1 - fc), 1.0f, 0.08f * al * (1 - fc));
        else gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_SOLID_SEG), al * (1 - fc));
      }
      if (fc > 0.01f) {
        gfx_sombra_caixa(r, H * 0.5f, 0, 6, 20, (unsigned)(0.35f * al * fc * 255.0f));
        plrui_superficie(r, H * 0.5f, 1.0f, al * fc, 0.925f, al * fc);
      }
      if (fc < 0.99f && !nome && !OSDN_VAR[osdnVar].caixa)
        gfx_icone((GfxRect){ ix, cy - ic * 0.5f + 1.5f, ic, ic }, osdnIcone(i), 0, 0, 0, al * 0.45f * (1 - fc));
      gfx_icone((GfxRect){ ix, cy - ic * 0.5f, ic, ic }, osdnIcone(i), t, t, t, al);
      if (aberto_ && fc > 0.05f) {
        TxtLinha l = txt_linha(TXT_G23B, i18n(rotuloBotao(i)), 11, 12, 14, 255);
        gfx_recorte(r.x, r.y, r.w, r.h);
        txt_desenhar_alpha(l, ix + ic + 10.0f, cy - (float)l.h * 0.5f, al * anim_clamp((fc - 0.45f) / 0.4f, 0, 1));
        gfx_sem_recorte();
      }
      if (ponteiroNoTransporte() && a > 0.3f)
        ponteiro_alvo(r.x, r.y, r.w, r.h, ac[k].habilitada ? ponteiroBotao : NULL,
                      ac[k].habilitada ? ponteiroAtivarBotao : ponteiroBotaoInativo, i, 0);
    }
  }
}

// A barra, com capitulos, cortes, marcas e os dois tempos. O OSD e o painel de pausa usam a mesma.
typedef struct { MkvCap cc[MKV_MAX_CAPS]; int nc, filme; float x0, x1, frac; double off, tot; } OsdnGeo;
static void osdnTrilho(Uint32 agora, float dt, float a, OsdnGeo *G) {
  double off = 0, tot = 0, dur, val;
  int filme = barraFilme(&off, &tot), red = playerAnimReduzida(), nc = 0, nCaps = 0, nT = 0, nM = 0, i;
  float frac, atual, buf, caps[16], ticks[MKV_MAX_CAPS + 16], marcas[16], x0, x1;
  char t1[24], t2[24];
  MkvCap *cc = G->cc;
  dur = filme ? tot : (double)duracaoSeg;
  if (dur < 1.0) dur = 1.0;
  if (!filme) { off = 0.0; nc = duracaoSeg > 1.0f ? capitulosDoArquivo(cc, MKV_MAX_CAPS) : 0; }
  atual = anim_clamp((float)((off + (scrubbing ? scrubInicio : posVis)) / dur), 0.0f, 1.0f);
  frac = anim_clamp((float)((off + posVis) / dur), 0.0f, 1.0f);
  buf = anim_clamp((float)((off + video_buffer_fim()) / dur), 0.0f, 1.0f);
  if (capAnim > 0.005f && nc >= 2) {   // a cabeca acompanha o capitulo em foco
    float p = anim_clamp(capPos, 0.0f, (float)(nc - 1));
    int a0 = (int)floorf(p), a1 = a0 + 1 < nc ? a0 + 1 : a0;
    double t = cc[a0].inicio + (cc[a1].inicio - cc[a0].inicio) * (p - (float)a0);
    frac = anim_mistura(frac, anim_clamp((float)(t / dur), 0.0f, 1.0f), capAnim);
  }
  // Capitulos do arquivo e cortes da abertura/creditos, em ordem.
  if (filme) nCaps = partes_barra_limites(duracaoSeg, caps, 7);
  { IntroTrecho it[8]; int nt = intro_trechos(it, 8);
    for (i = 0; i < nt && nCaps < 15; i++) {
      caps[nCaps++] = (float)((off + it[i].inicio) / dur);
      if (it[i].fim > 0.0 && nCaps < 16) caps[nCaps++] = (float)((off + it[i].fim) / dur);
    } }
  for (i = 0; i < nc; i++) if (cc[i].inicio > 0.5) ticks[nT++] = (float)(cc[i].inicio / dur);
  for (i = 0; i < nCaps; i++) ticks[nT++] = caps[i];
  for (i = 1; i < nT; i++) { float v = ticks[i]; int j = i; while (j > 0 && ticks[j - 1] > v) { ticks[j] = ticks[j - 1]; j--; } ticks[j] = v; }
  if (ajustes_marcar_cena()) nM = cenasMarcasBarra(marcas, 16, 0.0, dur, NULL, NULL);
  // Os dois tempos moram na linha da barra: o decorrido e o que falta.
  val = frac * dur;
  plrui_tempo(t1, sizeof t1, val);
  plrui_tempo(t2, sizeof t2, vel_tempo_real(dur - val, velMed.efetiva));
  float passo = (float)txt_largura(TXT_PA_CAP, "0");
  x0 = OSDN_MARGEM + osdnTempoReserva(dur, passo);
  x1 = NV_VTELA_W - OSDN_MARGEM - osdnTempoReserva(vel_tempo_real(dur, velMed.efetiva), passo) - 12;
  osdnTempo(t1, 0, passo, a * 0.94f);
  osdnTempo(t2, 1, passo, a * 0.94f);
  { float alvo = barraFoco || scrubbing || capFoco ? 1.0f : 0.0f;
    if (red) osdn.cab.x = alvo; else osdnMola(&osdn.cab.x, &osdn.cab.v, alvo, dt, 22.0f, 0.72f); }
  barraPtrX = x0; barraPtrW = x1 - x0;
  osdn.ini = OSDN_MARGEM; osdn.fim = NV_VTELA_W - OSDN_MARGEM;
  if (visivel && ponteiroNoTransporte() && a > 0.3f) {
    ponteiro_alvo(x0, OSDN_TRILHO_CY - 32.0f, x1 - x0, 64.0f, ponteiroBarra, ponteiroBuscar, 0, 0);
    ponteiro_alvo_arrastavel();
  }
  osdnBarra(x0, x1 - x0, frac, buf, atual, scrubbing || capAnim > 0.01f, ticks, nT, marcas, nM, a);
  desenharCapitulos(agora, x0, x1 - x0, OSDN_BARRA_Y, a, -1.0f);   // so a mola e os limites da fileira
  G->nc = nc; G->filme = filme; G->x0 = x0; G->x1 = x1; G->frac = frac; G->off = off; G->tot = tot;
}
static float osdnDt(Uint32 agora) {
  return anim_passo_peca(&osdn.t, agora, 200, 0.016f, 0.05f);
}
static void osdnTrilhoPausa(Uint32 agora, float a) {
  static OsdnGeo g;
  static AnimRelogio tp;   // relogio proprio: no mesmo quadro do OSD osdn.t devolveria 0
  if (a <= 0.004f || !osdNovo()) return;
  ESCALA_INI(); osdnTrilho(agora, anim_passo_peca(&tp, agora, 200, 0.016f, 0.05f), a, &g);
  ESCALA_FIM();
}

// Logo e identificação dividem a faixa acima do trilho com o capítulo
// ou com o valor do botão. Nunca desenhar atrás das prévias de busca.
static void osdnTitulo(const CatItem *c, float a) {
  const char *marca = c ? artehero_logo_sessao(c) : NULL;
  GLuint logo = marca ? tex_obter_larg_qualquer(marca, 480) : 0;
  char ep[384] = "";
  float dy = ajustes_plr_formato_pos() == PLR_POS_ABAIXO && ajustes_plr_formato() != PLR_FMT_OFF ? -64 : 0;
  float max = NV_VTELA_W - 2 * OSDN_MARGEM - osdnLargInfo() - OSDN_INFO_INTERVALO;
  rotuloEpisodioTV(ep, sizeof ep);
  float base = OSDN_EP_CY + dy + (ep[0] ? -28.0f : 16.0f);
  if (logo) {
    float ar = tex_aspecto(marca);
    float h = ar > 0 && ar < 2 ? 78 : 55;
    float w = ar > 0 ? h * ar : 330;
    if (w > 330) { w = 330; h = w / ar; }
    gfx_rect((GfxRect){OSDN_MARGEM, base - h, w, h}, logo, tex_marca_escura(marca) ? GFX_MARCA : GFX_TEXTO,
             0, 0, 0, 0, GFX_TOK_RGB(NV_C_GLASS_FG), a);
  } else if (c) osdnTexto(TXT_G52B, c->titulo, OSDN_MARGEM, base - 27, max, 0, a);
  osdnTexto(TXT_V2_LN, ep, OSDN_MARGEM, OSDN_EP_CY + dy, max, 0, a);
}

static void osdnCapitulo(const OsdnGeo *g, float a) {
  if (g->nc < 2 || a <= 0.005f) return;
  int k = capituloEm(g->cc, g->nc, posSeg);
  if (k < 0) return;
  char num[48], nome[48];
  float x = NV_VTELA_W - OSDN_MARGEM, max = osdnLargInfo();
  snprintf(num, sizeof num, i18n("Capítulo %d"), k + 1);
  const char *valor = g->cc[k].nome[0] ? capituloNome(g->cc, k, nome, sizeof nome) : num;
  if (valor != num) osdnTexto(TXT_V2_LN, num, x, OSDN_EP_CY - 38, max, 1, plrui_apoio(0.9f) * a);
  osdnTexto(TXT_G30B, valor, x, OSDN_EP_CY, max, 1, a);
  if (visivel && ponteiroNoTransporte() && a > 0.3f && !capFoco) {
    float w = fminf(max, fmaxf((float)txt_largura(TXT_G30B, valor), (float)txt_largura(TXT_V2_LN, num)));
    ponteiro_alvo(x - w, OSDN_EP_CY - 64, w, 86, NULL, ponteiroAbrirCapitulos, 0, 0);
  }
}

static void osdNovoDesenhar(Uint32 agora, float a, float ac, const CatItem *c) {
  static OsdnGeo g;
  float dt = osdnDt(agora), abre = fmaxf(seekAnim, capAnim), solto = ac * (1.0f - abre);
  osdnTrilho(agora, dt, a, &g);
  if (solto > 0.005f) {
    osdnTitulo(c, solto);
    osdnSelos(agora, solto);
    if (osdnVar == 0) osdnRevelar(agora, dt, solto);
    else {
      osdnBotoes(agora, dt, solto);
      if (!barraFoco && !skipFoco && botao != PLR_PLAY && !OSDN_VAR[osdnVar].nome)
        osdnInformacao(botao, 0, 0, 0, solto);
    }
    if (barraFoco && !skipFoco) {
      float cap = osdnVar == 0 && ajustes_player_info_acima() ? fmaxf(0, 1 - 2 * osdn.saida) : 1;
      if (cap > 0) osdnCapitulo(&g, solto * cap);
    }
  }
  seekrMiniatura(g.x0, g.x1 - g.x0, g.frac, OSDN_BARRA_Y, a);
  desenharFileiraCap(agora, g.x0, g.x1 - g.x0, g.frac, OSDN_BARRA_Y, a);
  plrilha_relogio(a * fmaxf(cheio, abre),
                  vel_tempo_real((g.filme ? g.tot - g.off : (double)duracaoSeg) - (scrubbing ? scrubInicio : (double)posSeg), velMed.efetiva));
}
