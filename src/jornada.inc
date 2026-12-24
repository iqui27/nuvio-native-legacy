// Fluxo 07 · A JORNADA (prancha TxX0j). Incluido por src/conquistas.c, como
// cristal.inc, para compilar nas 7 plataformas sem tocar em projeto nenhum.
//
// A jornada aparece SEMPRE INTEIRA: a escala muda com o numero de filmes
// (f07_jornada.h) e nada rola. A esquerda os filmes, a direita o cristal, no pe
// as jornadas em andamento e as Opcoes.
#include "f07_jornada.h"

#define JOR_PE_Y     922.0f
#define JOR_PE_H     64.0f
#define JOR_LINHA_H  84.0f
#define JOR_MURAL_ESC 1.0f
static const GfxRect jorFolha = {560, 150, 800, 780};

// Onde cada filme ESTA (centro e largura): a mola leva ao lugar do foco novo.
static struct { float x, y, w; } jorPos[CACA_FILMES_MAX];
static int jorAtual;          // o filme aberto, mesmo com o foco no pe
static int jorOpcoesFoco;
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
  float w = jorPos[m].w, h = w * 1.5f;
  return (GfxRect){jorPos[m].x - w * .5f, jorPos[m].y - h * .5f, w, h};
}

static void jor_passo(float dt, int imediato) {
  if (foco >= B_FILME0 && foco < B_FILME0 + jdetNMap) jorAtual = foco - B_FILME0;
  if (jorAtual >= jdetNMap) jorAtual = jdetNMap ? jdetNMap - 1 : 0;
  for (int i = 0; i < jdetNMap; i++) {
    GfxRect r = r_filme_card(i);
    float x = r.x + r.w * .5f, y = r.y + r.h * .5f;
    if (imediato || jorPos[i].w <= 0) {
      jorPos[i].x = x; jorPos[i].y = y; jorPos[i].w = r.w;
    } else {
      jorPos[i].x = anim_mola(jorPos[i].x, x, dt, NV_MOLA_FOCO);
      jorPos[i].y = anim_mola(jorPos[i].y, y, dt, NV_MOLA_FOCO);
      jorPos[i].w = anim_mola(jorPos[i].w, r.w, dt, NV_MOLA_FOCO);
    }
  }
  jorOpcoesV = imediato ? (float)jorOpcoes : anim_mola(jorOpcoesV, (float)jorOpcoes, dt, NV_MOLA_FOCO);
}

// O filme que abre a jornada: o proximo a ver, ou o ultimo quando acabou.
static void jor_centrar(void) {
  jorAtual = jdetProxMapIdx >= 0 ? jdetProxMapIdx : jdetSoFalta || !jdetNMap ? 0 : jdetNMap - 1;
  for (int i = 0; i < CACA_FILMES_MAX; i++) jorPos[i].w = 0;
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

// Com ate tres jornadas cabem os nomes; com mais, as outras recolhem ao cristal.
static float jor_pilula_w(int k, char *qtd, size_t tam) {
  CacaInfo ci = {0};
  caca_info(k, &ci);
  jor_vistos(&ci, qtd, tam);
  if (caca_n() > 3 && k != jorIdx) return JOR_PE_H;
  float nome = fminf(330, largura(PAPEL(BODY_L), i18n(ci.nome)));
  return 76 + nome + (qtd[0] ? 12 + largura(PAPEL(CAPTION), qtd) : 0) + 24;
}

static int jor_opcoes_ids(const CacaInfo *ci, int *ids) {
  int pessoa = caca_tipo_pessoa(ci->tipo) && !caca_tipo_selecao(ci->tipo), n = 0;
  ids[n++] = B_SW_HOME; ids[n++] = B_SW_COL; ids[n++] = B_SW_AMIGOS;
  if (pessoa) { ids[n++] = B_SW_DOC; ids[n++] = B_SW_CURTA; }
  ids[n++] = B_FIL_FALTA; ids[n++] = B_SW_PARAR;
  return n;
}

static int jor_montar(Item *it) {
  CacaInfo ci = {0};
  int n = 0, ids[8];
  caca_info(jorIdx, &ci);
  if (jorOpcoes) {
    int k = jor_opcoes_ids(&ci, ids);
    for (int i = 0; i < k; i++)
      poe(it, &n, ids[i], (GfxRect){jorFolha.x + 24, jorFolha.y + 160 + 86 * i, jorFolha.w - 48, JOR_LINHA_H});
    return n;
  }
  // O filme em foco cobre os vizinhos: entra por ultimo, e o ponteiro o acha.
  for (int i = 0; i < jdetNMap; i++) if (i != jorAtual) poe(it, &n, B_FILME0 + i, r_filme_card(i));
  if (jdetNMap) poe(it, &n, B_FILME0 + jorAtual, r_filme_card(jorAtual));
  float x = F07_JOR_X;
  char s[48];
  for (int k = 0; k < caca_n() && k < CACA_MAX; k++) {
    float w = jor_pilula_w(k, s, sizeof s);
    poe(it, &n, B_JPIL0 + k, (GfxRect){x, JOR_PE_Y, w, JOR_PE_H});
    x += w + 14;
  }
  float w = 74 + largura(PAPEL(BODY_L), i18n("Nova trilha"));
  poe(it, &n, B_JNOVA, (GfxRect){x, JOR_PE_Y, w, JOR_PE_H});
  poe(it, &n, B_JOPC, (GfxRect){x + w + 14, JOR_PE_Y, 74 + largura(PAPEL(BODY_L), i18n("Opções")), JOR_PE_H});
  return n;
}

// 1 = a jornada tratou a direcao.
static int jor_mover(int dx, int dy) {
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
    return 1;
  }
  if (dy < 0) { if (jdetNMap) foco = B_FILME0 + jorAtual; return 1; }
  if (!dx) return 1;
  int n = caca_n(), k = foco == B_JNOVA ? n : foco == B_JOPC ? n + 1 : foco - B_JPIL0;
  k += dx;
  if (k < 0 || k > n + 1) return 1;
  foco = k == n ? B_JNOVA : k == n + 1 ? B_JOPC : B_JPIL0 + k;
  // Passar por uma jornada ja a mostra; OK ou Cima entram nos filmes.
  if (k < n && k != jorIdx) { jorIdx = k; jdetSoFalta = 0; reconstruir_rail_jdet(1); invalidar_alvos(); }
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
  if (jorMural.contexto == gfx_ctx_geracao()) gfx_mini_liberar(&jorMural.m);
  memset(&jorMural, 0, sizeof jorMural);
}

static void jor_cor(int familia, float *r, float *g, float *b) {
  unsigned c = CR_FAM_HEX[familia >= 0 && familia < CQ_FAM_N ? familia : 0];
  *r = ((c >> 16) & 255) / 255.f; *g = ((c >> 8) & 255) / 255.f; *b = (c & 255) / 255.f;
}

// Nivel alcancado com `vistos`, pela regra das cacadas (conquista.c).
static int jor_nivel_com(int vistos, int total) {
  return conq_indice(conq_maior(conq_degraus(vistos, total, 0))) + 1;
}

// Quantos filmes faltam para o proximo nivel; 0 = nao ha proximo.
static int jor_falta(const CacaInfo *ci, int nivel, int *proximo) {
  for (int k = 1; ci->vistos + k <= ci->total; k++) {
    int v = jor_nivel_com(ci->vistos + k, ci->total);
    if (v > nivel) { *proximo = v; return k; }
  }
  return 0;
}

// O que este filme faz pela jornada, em palavras.
static void jor_premio(const CacaInfo *ci, int nivel, const CacaFilme *f, char *s, size_t tam) {
  int v = jor_nivel_com(ci->vistos + 1, ci->total);
  if (f->visto) snprintf(s, tam, "%s", i18n("Visto"));
  else if (ci->vistos + 1 >= ci->total) snprintf(s, tam, "%s", i18n("Conclui a jornada"));
  else if (v > nivel) snprintf(s, tam, i18n("Libera %s"), i18n(PASSOS_REGUA[v - 1]));
  else s[0] = 0;
}

static void jor_filmes(float a, int so) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  float cr, cg, cb;
  char s[192];
  int modo = f07_jor_modo(jdetNMap);
  dados_jornada(&ci, &e);
  jor_cor(e.familia, &cr, &cg, &cb);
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
    float fo = qf(B_FILME0 + i), alfa = alfa_alvo(B_FILME0 + i, a), raio = fmaxf(5, r.w * .06f);
    int aberto_ = i == jorAtual;
    jor_sombra(r, raio, aberto_ ? .35f + .65f * fo : .25f, alfa);
    jor_foto(r, &f, raio, f.visto ? 1 : .34f + .66f * (aberto_ ? fmaxf(fo, modo == F07_JOR_PALCO ? 0 : .7f) : fo), alfa);
    if (modo == F07_JOR_FILEIRA) {
      GfxRect risco = {r.x, F07_JOR_BASE + 22, r.w, 5};
      if (f.visto) gfx_cor(risco, .5f, cr, cg, cb, a);
      else cor(risco, 2.5f, aberto_ ? SEC : NV_C_GLASS_SEG_ON, a);
    } else if (modo == F07_JOR_PALCO) {
      float cx = jorPos[i].x, passo = jdetNMap > 1 ? fabsf(jorPos[i ? i - 1 : 1].x - cx) : 380, w = fminf(330, passo - 16);
      if (i + 1 < jdetNMap) {
        GfxRect trilho = {cx + 20, 735, jorPos[i + 1].x - cx - 40, 4};
        CacaFilme prox;
        if (f.visto && jor_filme(i + 1, &prox) && prox.visto) gfx_cor(trilho, .5f, cr, cg, cb, a);
        else cor(trilho, 2, NV_C_GLASS_SEG_ON, a);
      }
      GfxRect ponto = {cx - 13, 724, 26, 26};
      if (f.visto) {
        gfx_cor(ponto, .5f, cr, cg, cb, a);
        gfx_icone((GfxRect){cx - 8, 729, 16, 16}, "aj_check", GFX_TOK_RGB(NV_C_GLASS_TINTA), a);
      } else cor(ponto, 13, NV_C_GLASS_SEG_ON, a);
      centro(PAPEL(BODY_L_STRONG), f.titulo, (GfxRect){cx - w * .5f, 762, w, 36}, PRI, alfa);
      jor_premio(&ci, e.nivel, &f, s, sizeof s);
      if (!s[0] && f.data > 10000000) snprintf(s, sizeof s, "%ld", f.data / 10000);
      centro(PAPEL(LABEL_S), s, (GfxRect){cx - w * .5f, 796, w, 32}, SEC, alfa);
    }
  }
  CacaFilme f;
  if (so < 0 && modo != F07_JOR_PALCO && jor_filme(jorAtual, &f)) {
    char premio[96], onde[64];
    texto(PAPEL(DISPLAY), f.titulo, F07_JOR_X, 708, F07_JOR_W, PRI, a);
    jor_premio(&ci, e.nivel, &f, premio, sizeof premio);
    snprintf(onde, sizeof onde, i18n("Filme %d de %d"), jdetMap[jorAtual] + 1, caca_n_filmes(jorIdx));
    if (f.data > 10000000) snprintf(s, sizeof s, "%ld · %s%s%s", f.data / 10000, onde, premio[0] ? " · " : "", premio);
    else snprintf(s, sizeof s, "%s%s%s", onde, premio[0] ? " · " : "", premio);
    texto(PAPEL(SECTION), s, F07_JOR_X, 764, F07_JOR_W, SEC, a);
  }
}

static void jor_cristal(float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  float cr, cg, cb;
  char s[160];
  int prox = 0, falta;
  dados_jornada(&ci, &e);
  jor_cor(e.familia, &cr, &cg, &cb);
  if (!t3.viajando) emblema(cristalCabecalho.x, cristalCabecalho.y, cristalCabecalho.w, &e, a);
  if (ci.estado == CACA_CARREGANDO && !ci.total) {
    centro(PAPEL(TITLE), i18n("Carregando filmografia…"), (GfxRect){1320, 672, 480, 48}, PRI, a);
    return;
  }
  centro(PAPEL(TITLE), i18n(e.nivel ? PASSOS_REGUA[e.nivel - 1] : "Não começado"), (GfxRect){1320, 672, 480, 48}, PRI, a);
  falta = jor_falta(&ci, e.nivel, &prox);
  if (falta == 1) snprintf(s, sizeof s, i18n("Falta 1 filme para %s"), i18n(PASSOS_REGUA[prox - 1]));
  else if (falta) snprintf(s, sizeof s, i18n("Faltam %d filmes para %s"), falta, i18n(PASSOS_REGUA[prox - 1]));
  else snprintf(s, sizeof s, "%s", ci.total ? i18n("Todos os títulos vistos") : "");
  centro(PAPEL(BODY_L), s, (GfxRect){1300, 722, 520, 40}, SEC, a);
  int n = e.nivel == 5 || !strncmp(e.chave, "saga:", 5) || strstr(e.chave, "oscar-melhor-filme") ? 5 : 4;
  for (int i = 0; i < n; i++) {
    GfxRect r = {1560 - (n * 90 - 10) * .5f + 90 * i, 824, 80, 6};
    if (i < e.nivel) gfx_cor(r, .5f, cr, cg, cb, a);
    else cor(r, 3, NV_C_GLASS_SEG_ON, a);
  }
}

// Pilula do pe: a placa clara do foco e tinta escura, como os botoes do app.
static void jor_item(Item it, float a) {
  GfxRect r = it.r;
  int k = it.id - B_JPIL0, sel = it.id == B_JPIL0 + jorIdx;
  CacaInfo ci = {0};
  a = alfa_alvo(it.id, a);
  Tinta t = capsula(r, it.id, sel, a);
  if (it.id == B_JNOVA || it.id == B_JOPC) {
    gfx_icone((GfxRect){r.x + 22, r.y + 20, 24, 24}, it.id == B_JNOVA ? "aj_plus" : "aj_sliders-horizontal", GFX_TOK_RGB(t), a);
    texto(PAPEL(BODY_L), i18n(it.id == B_JNOVA ? "Nova trilha" : "Opções"), r.x + 54, r.y + 18, r.w - 66, t, a);
    return;
  }
  if (!caca_info(k, &ci)) return;
  CqEntrada e = {.nivel = nivel_caca(&ci)};
  char qtd[48];
  caca_chave(ci.tipo, ci.alvo, ci.lista, e.chave, sizeof e.chave);
  e.familia = fam_caca(ci.tipo, e.chave);
  jor_vistos(&ci, qtd, sizeof qtd);
  int so = r.w <= JOR_PE_H + 1;
  emblema(r.x + (so ? 11 : 20), r.y + 11, 42, &e, a);
  if (so) return;
  float w = largura(PAPEL(CAPTION), qtd);
  texto(PAPEL(BODY_L), i18n(ci.nome), r.x + 76, r.y + 18, r.w - 100 - (qtd[0] ? w + 12 : 0), t, a);
  texto(PAPEL(CAPTION), qtd, r.x + r.w - 24 - w, r.y + 23, w + 2, tinta_entre(SEC, tinta_foco(), qf(it.id)), a);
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
  if (f > 0) {
    float rr, gg, bb;
    ajustes_acento_tinta(&rr, &gg, &bb);
    gfx_cor(r, 22 / r.h, rr, gg, bb, f * a);
  }
  Tinta t = tinta_entre(it.id == B_SW_PARAR ? NV_C_STATUS_RED : PRI, tinta_foco(), f);
  gfx_icone((GfxRect){r.x + 26, r.y + 29, 26, 26}, icone, GFX_TOK_RGB(t), a);
  if (it.id == B_SW_PARAR) { texto(PAPEL(BODY_L_STRONG), i18n("Parar"), r.x + 76, r.y + 28, 520, t, a); return; }
  // O nome diz a opcao; a chave ao lado diz se ela esta ligada.
  const char *nome = it.id == B_SW_COL ? i18n("Criar coleção") : it.id == B_SW_AMIGOS ? i18n("Amigos veem") : rotulo(it.id, ci);
  texto(PAPEL(BODY_L_STRONG), nome, r.x + 76, r.y + 14, 540, t, a);
  texto(PAPEL(LABEL_S), jor_opcao_ajuda(it.id), r.x + 76, r.y + 45, 560, tinta_entre(SEC, tinta_foco(), f), a);
  GfxRect trilho = {r.x + r.w - 78, r.y + 26, 54, 32};
  if (ligado) {
    // O botao dentro da chave e da cor do fundo dela: escuro em repouso, a do foco sob o foco.
    float rr, gg, bb;
    ajustes_acento_tinta(&rr, &gg, &bb);
    cor(trilho, 16, t, a);
    cor((GfxRect){trilho.x + 26, trilho.y + 4, 24, 24}, 12, NV_C_GLASS_TINTA, a * (1 - f));
    gfx_cor((GfxRect){trilho.x + 26, trilho.y + 4, 24, 24}, .5f, rr, gg, bb, a * f);
    return;
  }
  if (f > .5f) cor(trilho, 16, (t & ~255u) | 0x40, a);
  else cor(trilho, 16, NV_C_GLASS_SEG_ON, a);
  cor((GfxRect){trilho.x + 4, trilho.y + 4, 24, 24}, 12, PRI, a);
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
  GfxRect folha = jorFolha;
  folha.h = 160 + 86 * n + 22;
  t21_ilha_folha(folha, T21_R_MODAL, a);
  emblema(folha.x + 40, folha.y + 28, 104, &e, a);
  texto(PAPEL(TITLE), i18n(ci.nome), folha.x + 172, folha.y + 44, 580, PRI, a);
  if (ci.total) {
    snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
    texto(PAPEL(BODY_L), s, folha.x + 172, folha.y + 88, 580, SEC, a);
  }
  for (int i = 0; i < n; i++) jor_opcao(it[i], &ci, a);
}

static void detalhe_jornada(float a) {
  CacaInfo ci = {0};
  CqEntrada e = {0};
  char s[96];
  float cr, cg, cb;
  dados_jornada(&ci, &e);
  if (ajustes_vidro()) {
    jor_cor(e.familia, &cr, &cg, &cb);
    gfx_luz_canto((GfxRect){0, 0, Q_W, Q_H}, 0, 1560, 440, 760, cr, cg, cb, (.05f + .025f * e.nivel) * a);
  }
  TxtEstilo nome = PAPEL(HERO);
  texto(PAPEL(DISPLAY), i18n("Jornadas"), F07_JOR_X, 58, 700, SEC, a);
  float w = fminf(1130, largura(nome, i18n(ci.nome)));
  texto(nome, i18n(ci.nome), F07_JOR_X, 114, 1130, PRI, a);
  if (ci.total) {
    snprintf(s, sizeof s, i18n("%d de %d vistos"), ci.vistos, ci.total);
    texto(PAPEL(TITLE), s, F07_JOR_X + w + 26, 136, 420, SEC, a);
  }
  jor_cristal(a);
  if (jdetNMap) jor_filmes(a, -1);
  else if (ci.estado == CACA_CARREGANDO)
    for (int i = 0; i < 8; i++) {    // os lugares ja estao la; os filmes acendem neles
      F07JorRect r = f07_jor_rect(8, i, 0);
      cor((GfxRect){r.x, r.y, r.w, r.h}, fmaxf(5, r.w * .06f), ajustes_vidro() ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, a);
    }
  else corpo(jdetSoFalta && ci.total ? i18n("Todos os títulos vistos") : estado_lista(ci.estado), F07_JOR_X, 420, F07_JOR_W, a);

  Item it[MAX_ITENS];
  int antes = jorOpcoes, n;
  jorOpcoes = 0;
  n = jor_montar(it);
  jorOpcoes = antes;
  for (int i = 0; i < n; i++)
    if (it[i].id < B_FILME0 && !adiar_foco_trava(it[i])) jor_item(it[i], a);
  jor_folha(jorOpcoesV * a);
}
