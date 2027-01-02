// Fluxo 07 · A JORNADA (prancha TxX0j). Incluido por src/conquistas.c, como
// cristal.inc, para compilar nas 7 plataformas sem tocar em projeto nenhum.
//
// A jornada aparece SEMPRE INTEIRA: a escala muda com o numero de filmes
// (f07_jornada.h) e nada rola. A esquerda os filmes, a direita o cristal, no pe
// as jornadas em andamento e as Opcoes.
// O cristal fica no mesmo pixel; os filmes ganham o que sobra ate ele, e o miolo
// se centra entre o nome (topo) e a fila do pe, ancorados nas bordas.
#define JOR_CX       CQ_ANC(1560.0f)
#define JOR_TOPO_DY  CQ_SOBRA(50.0f)
#define JOR_PE_DY    CQ_SOBRA(982.0f)
#define F07_JOR_X    CQ_X
#define F07_JOR_W    (JOR_CX - 334.0f - CQ_X)
#define F07_JOR_DY   ((JOR_TOPO_DY + JOR_PE_DY) * .5f)
#include "f07_jornada.h"
#include "motion_nuvio.h"
#include "notasfilmes.h"

#define JOR_PE_Y     (926.0f + JOR_PE_DY)
#define JOR_PE_H     56.0f
#define JOR_LINHA_H  84.0f
#define JOR_MURAL_ESC cqFator()   // um texel por pixel real
#define JOR_FOLHA ((GfxRect){(Q_W - 800) * .5f, 150 + (Q_H - 1080) * .5f, 800, 780})

// A LUZ DO CARTAZ: o filme aberto, reduzido a 48 x 27 e esticado, vira so cor.
// Troca depois de o foco assentar, e um cruza com o outro.
static struct { GfxMini mini[2][2]; char url[2][NV_ARTE_URL_MAX]; int vez, tem; float ms; NvMola troca; unsigned contexto; } jorLuz;

// Onde cada filme ESTA (centro e largura): a mola leva ao lugar do foco novo,
// de onde ele estiver. `luz` acende o filme quando ele e visto.
typedef struct { NvMola x, y, w, foco, luz, chega; float espera; int vivo; } JorPos;
static JorPos jorPos[CACA_FILMES_MAX];
static NvMola jorLimite, jorToque, jorNivel;
static char jorNivelChave[96];
static int jorToqueId;        // jorToqueMs > 0: OK apertado neste filme, contando
#define JOR_SEGURAR_MS 480.0f
static int jorAtual;          // o filme aberto, mesmo com o foco no pe
static int jorOpcoesFoco;
static NvMola jorNotasV;       // 0 jornada, 1 notas do filme aberto
static float jorOpcoesV;
// O mural vira UMA textura: 250 cartazes custam um desenho por quadro.
static struct {
  GfxMini m;
  unsigned contexto;
  int n;
  char chave[96];
  unsigned char pronto[CACA_FILMES_MAX];   // 0 falta, 1 apagado, 2 visto
} jorMural;

static int jor_filme(int m, CacaFilme *f) {
  return m >= 0 && m < jdetNMap && caca_filme(jorIdx, jdetMap[m], f);
}

static GfxRect r_filme_card(int m) {
  F07JorRect r = f07_jor_rect(jdetNMap, m, jorAtual);
  return (GfxRect){r.x, r.y, r.w, r.h};
}

static GfxRect jor_rect_vivo(int m) {
  const JorPos *p = &jorPos[m];
  float c = f07_c01(p->chega.x), k = NV_MV_ENTRA_ESC + (1 - NV_MV_ENTRA_ESC) * c;
  if (m == jorAtual) k *= jorToque.x;
  float w = p->w.x * k, h = w * 1.5f;
  return (GfxRect){p->x.x + jorLimite.x - w * .5f, p->y.x + NV_MV_ENTRA_Y * (1 - c) - NV_MV_FOCO_LIFT * p->foco.x - h * .5f, w, h};
}

static void jor_toque_agir(void);
static int notas_montar(Item *it);
static void notas_mover(int dx, int dy);
static void notas_abrir(void);
static GfxRect nt_cartaz(void);

static void jor_passo(float dt, int imediato) {
  int modo = f07_jor_modo(jdetNMap), red = imediato || ajustes_animacoes_reduzidas();
  dt = f07_dt(dt);
  if (foco >= B_FILME0 && foco < B_FILME0 + jdetNMap) jorAtual = foco - B_FILME0;
  if (jorAtual >= jdetNMap) jorAtual = jdetNMap ? jdetNMap - 1 : 0;
  if (!jorToque.w) jorToque = nv_mola(1, NV_MV_TOQUE);
  for (int i = 0; i < jdetNMap; i++) {
    JorPos *p = &jorPos[i];
    GfxRect r = jorNotas && i == jorAtual ? nt_cartaz() : r_filme_card(i);
    CacaFilme f;
    int aqui = i == jorAtual, focado = aqui && foco == B_FILME0 + i;
    float visto = caca_filme(jorIdx, jdetMap[i], &f) && f.visto;
    // No mural so o aberto e o anterior se mexem; o resto e a imagem unica.
    NvCurva c = aqui && jorNotasV.x > .02f && jorNotasV.x < .98f ? NV_MV_VOO : focado ? NV_MV_FOCO : p->foco.x > .01f ? NV_MV_DESFOCO : NV_MV_VIZINHO;
    if (!p->vivo) {
      // Cascata a partir do filme aberto: o que importa chega primeiro.
      int d = i > jorAtual ? i - jorAtual : jorAtual - i;
      p->vivo = 1;
      p->x = nv_mola(r.x + r.w * .5f, c); p->y = nv_mola(r.y + r.h * .5f, c); p->w = nv_mola(r.w, c);
      p->foco = nv_mola(0, NV_MV_FOCO); p->luz = nv_mola(visto, NV_MV_CHEGAR);
      p->chega = nv_mola(0, NV_MV_CHEGAR);
      p->espera = modo == F07_JOR_MURAL ? 0 : (float)nv_cascata_ms(d);
    }
    nv_mola_vai(&p->x, r.x + r.w * .5f, c); nv_mola_vai(&p->y, r.y + r.h * .5f, c); nv_mola_vai(&p->w, r.w, c);
    nv_mola_vai(&p->foco, focado, focado ? NV_MV_FOCO : NV_MV_DESFOCO);
    // Acabou de ver: o cartaz acende devagar, para a pessoa notar.
    nv_mola_vai(&p->luz, visto, (NvCurva){4.5f, 1});
    if ((p->espera -= dt * 1000) <= 0 || red) nv_mola_vai(&p->chega, 1, NV_MV_CHEGAR);
    nv_mola_anda(&p->x, dt, red); nv_mola_anda(&p->y, dt, red); nv_mola_anda(&p->w, dt, red);
    nv_mola_anda(&p->foco, dt, red); nv_mola_anda(&p->luz, dt, red); nv_mola_anda(&p->chega, dt, red);
  }
  nv_mola_anda(&jorLimite, dt, red);
  nv_mola_vai(&jorNotasV, (float)jorNotas, jorNotas ? (NvCurva){10, 1} : (NvCurva){20, 1});
  nv_mola_anda(&jorNotasV, dt, red);
  nv_mola_anda(&jorLuz.troca, dt, red);
  nv_mola_anda(&jorToque, dt, red);
  jorOpcoesV = red ? (float)jorOpcoes : anim_mola(jorOpcoesV, (float)jorOpcoes, dt, jorOpcoes ? 15 : 30);
  // O cristal enche ate o nivel dela; ao subir de nivel com a tela aberta, idem.
  { CacaInfo ci = {0};
    caca_info(jorIdx, &ci);
    if (strcmp(jorNivelChave, chaveJornada)) {
      snprintf(jorNivelChave, sizeof jorNivelChave, "%s", chaveJornada);
      jorNivel = nv_mola(0, (NvCurva){5, 1});
    }
    nv_mola_vai(&jorNivel, (float)nivel_caca(&ci), (NvCurva){5, 1});
    nv_mola_anda(&jorNivel, dt, red); }
  if (jorToqueMs > 0) {
    jorToqueMs += dt * 1000;
    if (foco != jorToqueId) jorToqueMs = 0;
    else if (jorToqueSolto && jorToqueMs >= NV_MV_TOQUE_MS) jor_toque_agir();
    else if (!jorToqueSolto && jorToqueMs >= JOR_SEGURAR_MS) { jorToqueMs = 0; jor_opcoes_abrir(); }
  }
}

// OK num filme: o cartaz afunda e, ao soltar, abre. Segurar abre as Opcoes.
static void jor_toque_iniciar(void) {
  if (jorToqueMs > 0) return;
  jorToqueMs = .001f;
  jorToqueSolto = 0;
  jorToqueId = foco;
  jorToque = nv_mola(NV_MV_TOQUE_ESC, NV_MV_TOQUE);
  nv_mola_vai(&jorToque, 1, NV_MV_TOQUE);
}

static void jor_toque_agir(void) {
  CacaFilme f;
  jorToqueMs = 0;
  if (jor_filme(jorAtual, &f) && nota_filme_tem(f.imdb)) notas_abrir();
  else ok();
}

// Seta alem do ultimo: a fileira cede um pouco e volta.
static void jor_no_limite(int dx) {
  if (!jorLimite.w) jorLimite = nv_mola(0, NV_MV_LIMITE);
  nv_mola_impulso(&jorLimite, -(float)dx * NV_MV_LIMITE_V);
}

// O filme que abre a jornada: o proximo a ver, ou o ultimo quando acabou.
static void jor_centrar(void) {
  jorAtual = jdetProxMapIdx >= 0 ? jdetProxMapIdx : jdetSoFalta || !jdetNMap ? 0 : jdetNMap - 1;
  for (int i = 0; i < CACA_FILMES_MAX; i++) jorPos[i].vivo = 0;
}

static void reconstruir_rail_jdet(int snap) {
  int n = caca_n_filmes(jorIdx), rawProx;
  int antes = jorAtual < jdetNMap ? jdetMap[jorAtual] : -1;
  jdetNMap = 0;
  jdetProxMapIdx = -1;
  if (jorIdx < 0 || jorIdx >= caca_n() || n <= 0) { jor_centrar(); return; }
  rawProx = caca_proximo_filme(jorIdx, NULL);
  for (int j = 0; j < n && jdetNMap < CACA_FILMES_MAX; j++) {
    CacaFilme f;
    if (!caca_filme(jorIdx, j, &f) || (jdetSoFalta && f.visto)) continue;
    if (j == rawProx) jdetProxMapIdx = jdetNMap;
    jdetMap[jdetNMap++] = j;
  }
  if (snap || antes < 0) { jor_centrar(); return; }
  // Os dados chegaram com a tela aberta: o filme aberto continua o mesmo.
  jorAtual = 0;
  for (int i = 0; i < jdetNMap; i++) if (jdetMap[i] <= antes) jorAtual = i;
}

// ------------------------------------------------------------------- alvos
static const char *jor_vistos(const CacaInfo *ci, char *s, size_t tam) {
  if (ci->total) snprintf(s, tam, i18n("%d de %d"), ci->vistos, ci->total);
  else s[0] = 0;
  return s;
}

// Cada jornada e o cristal dela; o nome abre com o foco (o da aberta ja esta no alto).
static float jor_pilula_w(int k, char *qtd, size_t tam) {
  CacaInfo ci = {0};
  caca_info(k, &ci);
  jor_vistos(&ci, qtd, tam);
  float nome = fminf(420, largura(TXT_CB_22B, i18n(ci.nome)));
  return JOR_PE_H + (60 + nome + (qtd[0] ? 12 + largura(TXT_CB_19M, qtd) : 0) + 26 - JOR_PE_H) * f07_c01(qf(B_JPIL0 + k));
}

static int jor_opcoes_ids(const CacaInfo *ci, int *ids) {
  int pessoa = caca_tipo_pessoa(ci->tipo) && !caca_tipo_selecao(ci->tipo), n = 0;
  ids[n++] = B_SW_HOME; ids[n++] = B_SW_COL; ids[n++] = B_SW_AMIGOS;
  if (pessoa) { ids[n++] = B_SW_DOC; ids[n++] = B_SW_CURTA; }
  ids[n++] = B_FIL_FALTA; ids[n++] = B_SW_PARAR;
  return n;
}

static int jor_sem_filmes(const CacaInfo *ci) { return ci->estado == CACA_ERRO && !jdetNMap; }

// Terminou: a tela ja oferece a proxima, tirada do que a pessoa viu.
static int jor_proxima(const CacaInfo *ci, char *s, size_t tam) {
  if (!ci->total || ci->vistos < ci->total || !nSug || caca_n() >= CACA_MAX) return 0;
  if (s) snprintf(s, tam, i18n("A seguir: %s"), i18n(sugs[0].nome));
  return 1;
}

static int jor_montar(Item *it) {
  CacaInfo ci = {0};
  int n = 0, ids[8];
  caca_info(jorIdx, &ci);
  if (jorNotas) return notas_montar(it);
  if (jorOpcoes) {
    int k = jor_opcoes_ids(&ci, ids);
    for (int i = 0; i < k; i++)
      poe(it, &n, ids[i], (GfxRect){JOR_FOLHA.x + 24, JOR_FOLHA.y + 160 + 86 * i, JOR_FOLHA.w - 48, JOR_LINHA_H});
    return n;
  }
  // O filme em foco cobre os vizinhos: entra por ultimo, e o ponteiro o acha.
  for (int i = 0; i < jdetNMap; i++) if (i != jorAtual) poe(it, &n, B_FILME0 + i, r_filme_card(i));
  if (jdetNMap) poe(it, &n, B_FILME0 + jorAtual, r_filme_card(jorAtual));
  float x = F07_JOR_X;
  char s[160];
  if (jor_sem_filmes(&ci)) {
    float w = pn_botao_w(i18n("Tentar de novo"), "");
    poe(it, &n, B_JTENTAR, (GfxRect){x, JOR_PE_Y, w, JOR_PE_H});
    x += w + 14;
  }
  for (int k = 0; k < caca_n() && k < CACA_MAX; k++) {
    float w = jor_pilula_w(k, s, sizeof s);
    poe(it, &n, B_JPIL0 + k, (GfxRect){x, JOR_PE_Y, w, JOR_PE_H});
    x += w + 14;
  }
  float w;
  if (jor_proxima(&ci, s, sizeof s)) {
    w = fminf(520, pn_botao_w(s, ""));
    poe(it, &n, B_JPROX, (GfxRect){x, JOR_PE_Y, w, JOR_PE_H});
    x += w + 14;
  }
  w = pn_abre_w(i18n("Nova trilha"), "aj_plus", JOR_PE_H, qf(B_JNOVA));
  poe(it, &n, B_JNOVA, (GfxRect){x, JOR_PE_Y, w, JOR_PE_H});
  poe(it, &n, B_JOPC, (GfxRect){x + w + 14, JOR_PE_Y, pn_abre_w(i18n("Opções"), "aj_sliders-horizontal", JOR_PE_H, qf(B_JOPC)), JOR_PE_H});
  return n;
}

// 1 = a jornada tratou a direcao.
static int jor_mover(int dx, int dy) {
  if (jorNotas) { notas_mover(dx, dy); return 1; }
  if (jorOpcoes) {
    CacaInfo ci = {0};
    int ids[8], n;
    caca_info(jorIdx, &ci);
    n = jor_opcoes_ids(&ci, ids);
    for (int i = 0; dy && i < n; i++)
      if (ids[i] == foco) { if (i + dy >= 0 && i + dy < n) foco = ids[i + dy]; return 1; }
    if (dy) foco = ids[0];
    return 1;
  }
  if (foco >= B_FILME0) {
    int novo = f07_jor_mover(jdetNMap, foco - B_FILME0, dx, dy);
    if (novo >= 0) { foco = B_FILME0 + novo; jorAtual = novo; }
    else if (dy > 0) foco = B_JPIL0 + jorIdx;
    else jor_no_limite(dx);
    return 1;
  }
  if (dy < 0) { if (jdetNMap) foco = B_FILME0 + jorAtual; return 1; }
  if (!dx) return 1;
  Item it[MAX_ITENS];
  int n = jor_montar(it), pe[CACA_MAX + 8], np = 0, k = 0;
  for (int i = 0; i < n; i++) if (it[i].id < B_FILME0 && np < CACA_MAX + 8) pe[np++] = it[i].id;
  while (k < np && pe[k] != foco) k++;
  k += dx;
  if (k < 0 || k >= np) { jor_no_limite(dx); return 1; }
  foco = pe[k];
  // Passar por uma jornada ja a mostra; OK ou Cima entram nos filmes.
  k = foco - B_JPIL0;
  if (k >= 0 && k < CACA_MAX && k != jorIdx) { jorIdx = k; jdetSoFalta = 0; reconstruir_rail_jdet(1); invalidar_alvos(); }
  return 1;
}

static void jor_opcoes_abrir(void) {
  jorOpcoesFoco = foco;
  jorOpcoes = 1;
  foco = B_SW_HOME;
}

static void jor_opcoes_fechar(void) {
  jorOpcoes = 0;
  foco = jorOpcoesFoco >= B_FILME0 && jdetNMap ? B_FILME0 + jorAtual : jorOpcoesFoco ? jorOpcoesFoco : B_JOPC;
}

// ------------------------------------------------------------------ desenho
static void jor_foto(GfxRect r, const CacaFilme *f, float raio, float luz, float a) {
  CatItem arte;
  const char *url = f->poster;
  if (!url[0]) { arte_filme(f, &arte); url = arte.poster; }
  if (luz < 1) cor(r, raio, ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL, a);
  foto(r, url, raio, a * luz);
}

static void jor_sombra(GfxRect r, float raio, float f, float a) {
  unsigned alfa = (unsigned)((NV_C_FLOW00_SHADOW & 255u) * 1.6f * f * a);
  if (alfa > 2) gfx_sombra_caixa_sob(r, raio, 0, 14, 30, (NV_C_FLOW00_SHADOW & ~255u) | (alfa > 255 ? 255 : alfa), a);
}

// Desenha na imagem do mural so o que chegou desde o ultimo quadro.
static int jor_mural_preparar(void) {
  int novos = 0, pedidos = 0;
  if (gfx_mini_ativo() || gfx_snap_ativo()) return jorMural.m.tex != 0;
  if (jorMural.contexto != gfx_ctx_geracao()) {
    memset(&jorMural, 0, sizeof jorMural);     // o contexto GL caiu com a textura
    jorMural.contexto = gfx_ctx_geracao();
  }
  if (!gfx_mini_alvo(&jorMural.m, (int)(F07_JOR_W * JOR_MURAL_ESC),
                     (int)((F07_JOR_PE - F07_JOR_TOPO + 60) * JOR_MURAL_ESC))) return 0;
  if (jorMural.n != jdetNMap || strcmp(jorMural.chave, chaveJornada)) {
    memset(jorMural.pronto, 0, sizeof jorMural.pronto);
    jorMural.n = jdetNMap;
    snprintf(jorMural.chave, sizeof jorMural.chave, "%s", chaveJornada);
    gfx_mini_comecar(&jorMural.m, F07_JOR_X, F07_JOR_TOPO - 20, JOR_MURAL_ESC);
    gfx_mini_terminar();
  }
  for (int i = 0; i < jdetNMap; i++) {
    CacaFilme f;
    CatItem arte;
    // Dezesseis por quadro: o cache de texturas nao guarda 250 de uma vez.
    if (pedidos >= 16) break;
    if (!jor_filme(i, &f) || jorMural.pronto[i] == (f.visto ? 2 : 1)) continue;
    F07JorRect g = f07_jor_rect(jdetNMap, i, i ? 0 : 1);   // o lugar sem foco
    GfxRect r = {g.x, g.y, g.w, g.h};
    const char *url = f.poster;
    if (!url[0]) { arte_filme(&f, &arte); url = arte.poster; }
    pedidos++;
    GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
    if (url[0] && !t && !tex_falhou(url)) continue;
    if (!novos++) gfx_mini_retomar(&jorMural.m, F07_JOR_X, F07_JOR_TOPO - 20, JOR_MURAL_ESC);
    cor(r, 6, NV_C_SOLID_INFO, 1);
    if (t) {
      gfx_tex_aspect_atual = tex_aspecto(url);
      gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, 6 / r.h, 1, 1, 1, f.visto ? 1 : .34f);
      gfx_tex_aspect_atual = 0;
    }
    jorMural.pronto[i] = f.visto ? 2 : 1;
  }
  if (novos) gfx_mini_terminar();
  return 1;
}

static void jor_mural_liberar(void) {
  if (jorLuz.contexto == gfx_ctx_geracao())
    for (int i = 0; i < 4; i++) gfx_mini_liberar(&jorLuz.mini[i / 2][i % 2]);
  memset(&jorLuz, 0, sizeof jorLuz);
  if (jorMural.contexto == gfx_ctx_geracao()) gfx_mini_liberar(&jorMural.m);
  memset(&jorMural, 0, sizeof jorMural);
}

static void jor_cor(int familia, float *r, float *g, float *b) {
  unsigned c = CR_FAM_HEX[familia >= 0 && familia < CQ_FAM_N ? familia : 0];
  *r = ((c >> 16) & 255) / 255.f; *g = ((c >> 8) & 255) / 255.f; *b = (c & 255) / 255.f;
}

// Musica e fotografia tem pedra e simbolo proprios, mesmo guardadas na
// familia dos diretores.
static int jor_familia(const CacaInfo *ci, int familia) {
  return ci->tipo == CACA_MUSICA ? CQ_FAM_COMUNIDADE : ci->tipo == CACA_FOTOGRAFIA ? CQ_FAM_EXPLORADOR : familia;
}
static void jor_pedra(const CacaInfo *ci, int familia, float x, float y, float lado, float nivel, int cheio, float a) {
  int f = jor_familia(ci, familia);
  if (!cristal_vidro(x, y, lado, f, nivel, a)) { cristal_desenhar(x, y, lado, f, cheio, CR_METAL_NIVEL, a); return; }
  cristal_simbolo(x, y, lado, ci->tipo == CACA_MUSICA ? "aj_music" : ci->tipo == CACA_FOTOGRAFIA ? "aj_eye" : CR_FAM_ICO[f], nivel, a);
}

// Quantos filmes faltam para passar do nivel que ela ja tem; 0 = nada a subir.
static int jor_falta(const CacaInfo *ci, int nivel, int *proximo) {
  for (int k = 1; ci->vistos + k <= ci->total; k++) {
    int v = f07_jor_nivel(ci->vistos + k, ci->total);
    if (v > nivel) { *proximo = v; return k; }
  }
  return 0;
}

// O que este filme faz pela jornada, em palavras.
static void jor_premio(const CacaInfo *ci, int nivel, const CacaFilme *f, char *s, size_t tam) {
  int v = f07_jor_nivel(ci->vistos + 1, ci->total);
  if (f->visto) snprintf(s, tam, "%s", i18n("Visto"));
  else if (ci->vistos + 1 >= ci->total) snprintf(s, tam, "%s", i18n("Conclui a jornada"));
  else if (v > nivel) snprintf(s, tam, i18n("Libera %s"), i18n(PASSOS_REGUA[v - 1]));
  else s[0] = 0;
}

// "12 dez", no idioma e no fuso da TV. Sem data conhecida, "Visto".
static void jor_data(long long quando, char *s, size_t tam) {
  time_t t = (time_t)quando;
  struct tm d;
  if (quando <= 0) { snprintf(s, tam, "%s", i18n("Visto")); return; }
#ifdef _WIN32
  localtime_s(&d, &t);
#else
  localtime_r(&t, &d);
#endif
  int idioma = ajustes_idioma();
  idioma_data_curta(idioma, d.tm_mday, idioma_mes_curto(idioma, d.tm_mon), 0, s, tam);
}

// O que vale saber deste filme NESTA jornada: numa de compositor, o que ouvir;
// numa de fotografia, o que olhar. Vem das notas aprovadas (notasfilmes.h).
static const char *jor_nota(const CacaInfo *ci, const CacaFilme *f) {
  int primeiro = ci->tipo == CACA_MUSICA ? NOTA_OUCA : ci->tipo == CACA_FOTOGRAFIA ? NOTA_OLHE : NOTA_ANTES;
  const char *n = nota_filme(f->imdb, primeiro);
  if (!n) n = nota_filme(f->imdb, NOTA_ANTES);
  return n ? n : nota_filme(f->imdb, NOTA_CURIOSIDADE);
}

// O cartaz aberto sozinho, a caminho das Notas ou de volta.
static void jor_cartaz(float a) {
  CacaFilme f;
  GfxRect r = jor_rect_vivo(jorAtual);
  if (!jor_filme(jorAtual, &f)) return;
  float raio = fminf(28, fmaxf(5, r.w * .06f));
  jor_sombra(r, raio, 1, a);
  jor_foto(r, &f, raio, 1, a);
}

static void jor_razao(const char *nome, const char *s, float x, float y, float w, float a) {
  float c[3];
  ajustes_acento(&c[0], &c[1], &c[2]);
  for (int i = 0; i < 3; i++) c[i] += (1 - c[i]) * .42f;
  texto(PAPEL(BODY_L_STRONG), nome, x, y, w, pn_rgb(c, 255), a);
  txt_bloco_corta_bruto(PAPEL(BODY_L), s, GFX_TOK_BYTES(NV_C_GLASS_FG), x, y + 32, w, 29, .88f * a, 3);
}

static void jor_filmes(float a, int so) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  float cr, cg, cb;
  char s[192];
  int modo = f07_jor_modo(jdetNMap);
  dados_jornada(&ci, &e);
  jor_cor(jor_familia(&ci, e.familia), &cr, &cg, &cb);
  if (modo == F07_JOR_MURAL && so < 0) {
    if (jor_mural_preparar())
      gfx_mini_desenhar(&jorMural.m, (GfxRect){F07_JOR_X, F07_JOR_TOPO - 20, F07_JOR_W, F07_JOR_PE - F07_JOR_TOPO + 60}, 0, a);
  }
  // O aberto por ultimo, por cima dos vizinhos.
  for (int k = 0; k < jdetNMap; k++) {
    int i = k == jdetNMap - 1 ? jorAtual : k < jorAtual ? k : k + 1;
    CacaFilme f;
    if ((so >= 0 && i != so) || (modo == F07_JOR_MURAL && i != jorAtual) || !jor_filme(i, &f)) continue;
    if (so < 0 && adiar_foco_trava((Item){B_FILME0 + i, r_filme_card(i)})) continue;
    GfxRect r = jor_rect_vivo(i);
    float fo = f07_c01(jorPos[i].foco.x), luz = f07_c01(jorPos[i].luz.x), chega = f07_c01(jorPos[i].chega.x);
    float alfa = a * chega, raio = fmaxf(5, r.w * .06f);
    int aberto_ = i == jorAtual;
    float olho = aberto_ ? fmaxf(fo, modo == F07_JOR_PALCO ? 0 : .7f) : fo;
    jor_sombra(r, raio, aberto_ ? .35f + .65f * fo : .25f, alfa);
    jor_foto(r, &f, raio, .34f + .66f * fmaxf(luz, olho), alfa);
    if (modo == F07_JOR_FILEIRA) {
      GfxRect risco = {r.x, F07_JOR_BASE + 22, r.w, 5};
      cor(risco, 2.5f, aberto_ ? SEC : NV_C_GLASS_SEG_ON, alfa);
      if (luz > .01f) gfx_cor((GfxRect){risco.x, risco.y, risco.w * luz, risco.h}, .5f, cr, cg, cb, alfa);
    } else if (modo == F07_JOR_PALCO) {
      float cx = jorPos[i].x.x, passo = jdetNMap > 1 ? fabsf(jorPos[i ? i - 1 : 1].x.x - cx) : 380, w = fminf(330, passo - 16);
      if (i + 1 < jdetNMap) {
        GfxRect trilho = {cx + 20, 735 + F07_JOR_DY, jorPos[i + 1].x.x - cx - 40, 4};
        CacaFilme prox;
        cor(trilho, 2, NV_C_GLASS_SEG_ON, a * chega);
        // O trilho corre ate o filme seguinte junto com a luz dele.
        if (f.visto && jor_filme(i + 1, &prox) && prox.visto)
          gfx_cor((GfxRect){trilho.x, trilho.y, trilho.w * f07_c01(jorPos[i + 1].luz.x), trilho.h}, .5f, cr, cg, cb, a * chega);
      }
      GfxRect ponto = {cx - 13, 724 + F07_JOR_DY, 26, 26};
      if (f.visto) {
        gfx_cor(ponto, .5f, cr, cg, cb, a);
        gfx_icone((GfxRect){cx - 8, 729 + F07_JOR_DY, 16, 16}, "aj_check", GFX_TOK_RGB(NV_C_GLASS_TINTA), a);
      } else cor(ponto, 13, NV_C_GLASS_SEG_ON, a);
      centro(PAPEL(BODY_L_STRONG), f.titulo, (GfxRect){cx - w * .5f, 762 + F07_JOR_DY, w, 36}, PRI, alfa);
      jor_premio(&ci, e.nivel, &f, s, sizeof s);
      if (f.visto) jor_data(f.quando, s, sizeof s);
      if (!s[0] && f.data > 10000000) snprintf(s, sizeof s, "%ld", f.data / 10000);
      centro(PAPEL(LABEL_S), s, (GfxRect){cx - w * .5f, 796 + F07_JOR_DY, w, 32}, SEC, alfa);
    }
  }
  CacaFilme f;
  if (so < 0 && !jorNotas && modo != F07_JOR_PALCO && jor_filme(jorAtual, &f)) {
    char premio[96], onde[64];
    texto(PAPEL(DISPLAY), f.titulo, F07_JOR_X, 702 + F07_JOR_DY, F07_JOR_W, PRI, a);
    jor_premio(&ci, e.nivel, &f, premio, sizeof premio);
    snprintf(onde, sizeof onde, i18n("Filme %d de %d"), jdetMap[jorAtual] + 1, caca_n_filmes(jorIdx));
    if (f.data > 10000000) snprintf(s, sizeof s, "%ld · %s%s%s", f.data / 10000, onde, premio[0] ? " · " : "", premio);
    else snprintf(s, sizeof s, "%s%s%s", onde, premio[0] ? " · " : "", premio);
    texto(PAPEL(SECTION), s, F07_JOR_X, 752 + F07_JOR_DY, F07_JOR_W, SEC, a);
    // Duas razoes para ver: a da lista e a da pessoa. A que nao existe some.
    const char *por = jortxt_porque(ci.lista, f.imdb), *voce = jortxt_para_voce(f.imdb);
    const char *nota = por ? por : jor_nota(&ci, &f);
    float w = voce ? 540 : 900, x = F07_JOR_X;
    if (nota) { jor_razao(i18n(por ? "Por que está aqui" : ci.tipo == CACA_MUSICA ? "Ouça" : ci.tipo == CACA_FOTOGRAFIA ? "Repare em" : "Bom saber"), nota, x, 793 + F07_JOR_DY, w, a); x += 590; }
    if (voce) jor_razao(i18n("Para você"), voce, x, 793 + F07_JOR_DY, 540, a);
  }
}

static void jor_cristal(float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  float cr, cg, cb;
  char s[160];
  int prox = 0, falta;
  dados_jornada(&ci, &e);
  jor_cor(jor_familia(&ci, e.familia), &cr, &cg, &cb);
  jor_pedra(&ci, e.familia, JOR_CX - 145, 293 + F07_JOR_DY, 290, jorNivel.x, e.nivel, a);
  if (ci.estado == CACA_CARREGANDO && !ci.total) {
    centro(PAPEL(TITLE), i18n("Carregando filmografia…"), (GfxRect){JOR_CX - 240, 672 + F07_JOR_DY, 480, 48}, PRI, a);
    return;
  }
  centro(PAPEL(TITLE), i18n(e.nivel ? PASSOS_REGUA[e.nivel - 1] : "Não começado"), (GfxRect){JOR_CX - 240, 672 + F07_JOR_DY, 480, 48}, PRI, a);
  falta = jor_falta(&ci, e.nivel, &prox);
  if (falta == 1) snprintf(s, sizeof s, i18n("Falta 1 filme para %s"), i18n(PASSOS_REGUA[prox - 1]));
  else if (falta) snprintf(s, sizeof s, i18n("Faltam %d filmes para %s"), falta, i18n(PASSOS_REGUA[prox - 1]));
  else snprintf(s, sizeof s, "%s", ci.total ? i18n("Todos os títulos vistos") : "");
  centro(PAPEL(BODY_L), s, (GfxRect){JOR_CX - 260, 722 + F07_JOR_DY, 520, 40}, SEC, a);
  int n = e.nivel == 5 || !strncmp(e.chave, "saga:", 5) || strstr(e.chave, "oscar-melhor-filme") ? 5 : 4;
  for (int i = 0; i < n; i++) {
    GfxRect r = {JOR_CX - (n * 90 - 10) * .5f + 90 * i, 824 + F07_JOR_DY, 80, 6};
    float cheio = f07_c01(jorNivel.x - i);
    cor(r, 3, NV_C_GLASS_SEG_ON, a);
    if (cheio > .02f) gfx_cor((GfxRect){r.x, r.y, r.w * cheio, r.h}, .5f, cr, cg, cb, a);
  }
}

// Pilula do pe: a placa clara do foco e tinta escura, como os botoes do app.
static void jor_item(Item it, float a) {
  GfxRect r = it.r;
  int k = it.id - B_JPIL0, sel = it.id == B_JPIL0 + jorIdx;
  CacaInfo ci = {0};
  if (it.id >= B_JNOVA && it.id <= B_JTENTAR) {
    static const char *const ICONE[] = {"aj_plus", "aj_sliders-horizontal", "aj_play", "aj_rotate-ccw"};
    static const char *const NOME[] = {"Nova trilha", "Opções", "", "Tentar de novo"};
    char s[160];
    snprintf(s, sizeof s, "%s", i18n(NOME[it.id - B_JNOVA]));
    if (it.id == B_JPROX) { caca_info(jorIdx, &ci); jor_proxima(&ci, s, sizeof s); }
    if (it.id == B_JNOVA || it.id == B_JOPC) pn_abre(r, s, ICONE[it.id - B_JNOVA], qf(it.id), a);
    else pn_botao(r, s, ICONE[it.id - B_JNOVA], qf(it.id), a);
    return;
  }
  if (!caca_info(k, &ci)) return;
  int pose = qf(it.id) > .002f && !gfx_transformado();
  if (pose) pn_pose(r, 0, qf(it.id));
  Tinta t = capsula(r, it.id, sel, a);
  CqEntrada e = {.nivel = nivel_caca(&ci)};
  char qtd[48];
  caca_chave(ci.tipo, ci.alvo, ci.lista, e.chave, sizeof e.chave);
  e.familia = fam_caca(ci.tipo, e.chave);
  jor_vistos(&ci, qtd, sizeof qtd);
  float abre = f07_c01((qf(it.id) - .45f) / .5f);
  jor_pedra(&ci, e.familia, r.x + 8, r.y + 8, 40, (float)e.nivel, e.nivel, a);
  if (abre <= .004f) { if (pose) gfx_sem_transformar(); return; }
  float w = largura(TXT_CB_19M, qtd);
  GfxRecorteAnt rec = gfx_recorte_dentro(r.x, r.y - 8, r.w - 6, r.h + 16);
  float nw = fminf(420, largura(TXT_CB_22B, i18n(ci.nome)));
  texto(TXT_CB_22B, i18n(ci.nome), r.x + 60, r.y + 14, 421, t, a * abre);
  texto(TXT_CB_19M, qtd, r.x + 72 + nw, r.y + 17, w + 2, t, a * .62f * abre);
  gfx_recorte_voltar(rec);
  if (pose) gfx_sem_transformar();
}

static const char *jor_opcao_ajuda(int id) {
  switch (id) {
    case B_SW_HOME: return i18n("Mostra o próximo filme na Home");
    case B_SW_COL: return i18n("Reúne estes filmes nas suas coleções");
    case B_SW_AMIGOS: return i18n("Seus amigos veem o seu progresso aqui");
    case B_SW_DOC: return i18n("Conta os documentários na jornada");
    case B_SW_CURTA: return i18n("Conta os curtas na jornada");
    case B_FIL_FALTA: return i18n("Esconde o que você já viu");
    default: return "";
  }
}

static void jor_opcao(Item it, const CacaInfo *ci, float a) {
  GfxRect r = it.r;
  float f = qf(it.id);
  int ligado = (it.id == B_SW_HOME && (ci->flags & CACA_F_FILEIRA)) || (it.id == B_SW_COL && (ci->flags & CACA_F_COLECAO)) ||
               (it.id == B_SW_AMIGOS && !(ci->flags & CACA_F_PRIVADA)) || (it.id == B_SW_DOC && (ci->escopo & CACA_ESC_DOC)) ||
               (it.id == B_SW_CURTA && (ci->escopo & CACA_ESC_CURTA)) || (it.id == B_FIL_FALTA && jdetSoFalta);
  const char *icone = it.id == B_SW_HOME ? "aj_pin" : it.id == B_SW_COL ? "aj_library" : it.id == B_SW_AMIGOS ? "aj_users"
                      : it.id == B_SW_DOC ? "aj_film" : it.id == B_SW_CURTA ? "aj_clapperboard"
                      : it.id == B_FIL_FALTA ? "aj_eye-off" : "aj_square";
  pn_foco(r, PN_CARTAO_R, pn_luz(f) * a);
  Tinta t = pn_tinta(it.id == B_SW_PARAR ? NV_C_PRESSURE_CRIT : PRI, f);
  gfx_icone((GfxRect){r.x + 24, r.y + 28, 28, 28}, icone, GFX_TOK_RGB(t), a);
  if (it.id == B_SW_PARAR) { texto(PN_NOME, i18n("Parar"), r.x + 76, r.y + 25, 520, t, a); return; }
  // O nome diz a opcao; a palavra e a chave dizem se ela esta ligada.
  const char *nome = it.id == B_SW_COL ? i18n("Criar coleção") : it.id == B_SW_AMIGOS ? i18n("Amigos veem") : i18n(it.id == B_SW_HOME ? "Fixar na Home" : it.id == B_SW_DOC ? "+ Documentários"
                                 : it.id == B_SW_CURTA ? "+ Curtas" : "Só o que falta");
  const char *estado = i18n(ligado ? "Ligado" : "Desligado");
  float ew = largura(PN_VALOR, estado), ex = r.x + r.w - 24 - PN_CHAVE_W - 16 - ew;
  texto(PN_NOME, nome, r.x + 76, r.y + 11, ex - r.x - 96, t, a);
  texto(PN_APOIO, jor_opcao_ajuda(it.id), r.x + 76, r.y + 47, ex - r.x - 96, pn_tinta2(SEC, f), a);
  texto(PN_VALOR, estado, ex, r.y + 28, ew + 4, pn_tinta2(SEC, f), a);
  static const char dono;
  pn_chave(r.x + r.w - 24 - PN_CHAVE_W, r.y + (r.h - PN_CHAVE_H) / 2, foco_vivo(&dono, it.id, ligado), f, a);
}

static void jor_folha(float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  Item it[MAX_ITENS];
  char s[96];
  int n, antes = jorOpcoes;
  if (a < .01f) return;
  dados_jornada(&ci, &e);
  cor((GfxRect){0, 0, Q_W, Q_H}, 0, ajustes_vidro() ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a);
  jorOpcoes = 1;                     // na saida a folha some com as mesmas linhas
  n = jor_montar(it);
  jorOpcoes = antes;
  GfxRect folha = JOR_FOLHA;
  folha.h = 160 + 86 * n + 22;
  t21_ilha_folha(folha, T21_R_MODAL, a);
  jor_pedra(&ci, e.familia, folha.x + 44, folha.y + 32, 96, (float)e.nivel, e.nivel, a);
  texto(PAPEL(TITLE), i18n(ci.nome), folha.x + 172, folha.y + 44, 580, PRI, a);
  if (ci.total) {
    snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
    texto(PAPEL(BODY_L), s, folha.x + 172, folha.y + 88, 580, SEC, a);
  }
  for (int i = 0; i < n; i++) jor_opcao(it[i], &ci, a);
}

static void jor_luz_pintar(const char *url, GLuint t) {
  int v = !jorLuz.vez;
  if (gfx_mini_ativo() || gfx_snap_ativo() || !gfx_mini_alvo(&jorLuz.mini[v][0], 48, 27) ||
      !gfx_mini_alvo(&jorLuz.mini[v][1], 160, 90)) return;
  gfx_mini_comecar(&jorLuz.mini[v][0], 0, 0, 1);
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect((GfxRect){0, 0, 48, 27}, t, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, 1);
  gfx_tex_aspect_atual = 0;
  gfx_mini_terminar();
  gfx_mini_comecar(&jorLuz.mini[v][1], 0, 0, 1);   // duas ampliacoes somem com os quadrados
  gfx_mini_desenhar(&jorLuz.mini[v][0], (GfxRect){0, 0, 160, 90}, 0, 1);
  gfx_mini_terminar();
  snprintf(jorLuz.url[v], sizeof jorLuz.url[v], "%s", url);
  jorLuz.vez = v;
  jorLuz.tem = 1;
  jorLuz.troca = nv_mola(0, NV_MV_CHEGAR);
  nv_mola_vai(&jorLuz.troca, 1, (NvCurva){5, 1});
}

static void jor_luz(float a) {
  static const float P[] = {0, .5f, 1}, Q[] = {0, .6f, 1};
  static const int LADO[] = {230, 150, 90}, PE[] = {0, 217, 255};
  CacaFilme f;
  CatItem arte;
  const char *url = "";
  if (!ajustes_vidro() || gfx_efeitos_minimos()) return;     // no Solido o fundo e liso
  if (jorLuz.contexto != gfx_ctx_geracao()) { memset(&jorLuz, 0, sizeof jorLuz); jorLuz.contexto = gfx_ctx_geracao(); }
  if (jor_filme(jorAtual, &f)) { url = f.poster; if (!url[0]) { arte_filme(&f, &arte); url = arte.poster; } }
  corviva_definir(url, CORVIVA_DETALHE);   // o botao em foco leva a cor do filme
  if (url[0] && strcmp(url, jorLuz.url[jorLuz.vez]) && fabsf(jorPos[jorAtual].w.v) < 8) {
    GLuint t = tex_obter_larg(url, 176);
    if (t) jor_luz_pintar(url, t);
  }
  if (!jorLuz.tem) return;
  float k = f07_c01(jorLuz.troca.x);
  GfxRect tela = {0, 0, Q_W, Q_H};
  if (k < 1 && jorLuz.mini[!jorLuz.vez][1].tex) gfx_mini_desenhar(&jorLuz.mini[!jorLuz.vez][1], tela, 0, .62f * a);
  gfx_mini_desenhar(&jorLuz.mini[jorLuz.vez][1], tela, 0, .62f * k * a);
  unsigned base = NV_C_BG & ~255u, lado[3], pe[3];
  for (int i = 0; i < 3; i++) { lado[i] = base | (unsigned)(LADO[i] * a); pe[i] = base | (unsigned)(PE[i] * a); }
  gfx_degrade(tela, 0, 1, 3, P, lado);
  gfx_degrade((GfxRect){0, CQ_ANC(380), Q_W, Q_H - CQ_ANC(380)}, 0, 0, 3, Q, pe);
}

#include "jornotas.inc"

static void detalhe_jornada(float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  char s[96];
  float cr, cg, cb;
  dados_jornada(&ci, &e);
  float v = f07_c01(jorNotasV.x), inteiro = a;
  if (v > .01f) jor_luz(a * v);
  else {
    CacaFilme ff; CatItem fa; const char *u = "";
    if (jor_filme(jorAtual, &ff)) { u = ff.poster; if (!u[0]) { arte_filme(&ff, &fa); u = fa.poster; } }
    corviva_definir(u, CORVIVA_DETALHE);
  }
  a *= 1 - f07_c01(v * 1.6f);       // o cartaz segue; o resto da jornada sai antes
  if (ajustes_vidro()) {
    jor_cor(jor_familia(&ci, e.familia), &cr, &cg, &cb);
    gfx_luz_canto((GfxRect){0, 0, Q_W, Q_H}, 0, JOR_CX, 440 + F07_JOR_DY, 760, cr, cg, cb, (.05f + .025f * e.nivel) * a);
  }
  TxtEstilo nome = PAPEL(HERO);
  float w = fminf(1130, largura(nome, i18n(ci.nome)));
  texto(nome, i18n(ci.nome), F07_JOR_X, 50 + JOR_TOPO_DY, 1130, PRI, a);
  texto(PAPEL(SECTION), jortxt_jornada(ci.tipo, ci.alvo, ci.lista), F07_JOR_X, 124 + JOR_TOPO_DY, 1400, NV_C_GLASS_FG_88, a);
  if (ci.total) {
    snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
    texto(PAPEL(TITLE), s, F07_JOR_X + w + 26, 72 + JOR_TOPO_DY, 420, SEC, a);
  }
  jor_cristal(a);
  if (jdetNMap) { jor_filmes(a, -1); if (v > 0) jor_cartaz(inteiro); }
  else if (ci.estado == CACA_CARREGANDO)
    for (int i = 0; i < 8; i++) {    // os lugares ja estao la; os filmes acendem neles
      F07JorRect r = f07_jor_rect(8, i, 0);
      cor((GfxRect){r.x, r.y, r.w, r.h}, fmaxf(5, r.w * .06f), ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, a);
    }
  else if (jor_sem_filmes(&ci)) {
    gfx_icone((GfxRect){F07_JOR_X, 380 + F07_JOR_DY, 44, 44}, "aj_cloud-off", GFX_TOK_RGB(SEC), a);
    texto(PAPEL(DISPLAY), i18n("Sem conexão"), F07_JOR_X, 446 + F07_JOR_DY, F07_JOR_W, PRI, a);
    texto(PAPEL(SECTION), i18n("Os filmes desta jornada aparecem quando a internet voltar."), F07_JOR_X, 504 + F07_JOR_DY, F07_JOR_W, SEC, a);
  } else corpo(jdetSoFalta && ci.total ? i18n("Todos os títulos vistos") : estado_lista(ci.estado), F07_JOR_X, 420 + F07_JOR_DY, F07_JOR_W, a);

  Item it[MAX_ITENS];
  int antes = jorOpcoes, n;
  jorOpcoes = 0;
  n = jor_montar(it);
  jorOpcoes = antes;
  // O pe e uma linha so: os botoes abrem espaco para o que tem o foco.
  float ax[MAX_ITENS];
  int pe = 0, em = -1;
  for (int i = 0; i < n; i++) if (it[i].id < B_FILME0) { it[pe] = it[i]; ax[pe] = qf(it[i].id); if (!pn_fora && foco == it[i].id) em = pe; pe++; }
  for (int i = 0; i < pe; i++) {
    it[i].r.x += pn_vizinhos(ax, pe, i, em);
    if (!adiar_foco_trava(it[i])) jor_item(it[i], a);
  }
  jor_folha(jorOpcoesV * a);
  notas_desenhar(v, inteiro);
}
