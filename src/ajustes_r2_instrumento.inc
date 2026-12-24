// AJUSTES · RODADA 2: O INSTRUMENTO DAS MEDIDAS. Quando a escolha e uma medida (tempo,
// tamanho, opacidade, brilho, escala, posicao, conexoes, quantidade), a lista aberta leva
// a esquerda um desenho vivo que acompanha o valor em foco: o relogio anda, o tanque enche,
// a letra cresce. O que nao e numero (Automatico, Sem limite) mostra o seu simbolo.
enum { INS_NADA = 0, INS_TEMPO, INS_TAM, INS_OPAC, INS_LUZ, INS_ESCALA, INS_POS, INS_VIAS, INS_CARTAZES, INS_VAO, INS_LADO, INS_LARG, INS_CANTO, INS_PROG, INS_NIVEL, INS_ICONE };
#define INS_W 184.0f
static NvMola insK, insTroca;            // o ponteiro (0..1 ou o fator) e a virada do texto
static int insOp = -1, insVal;
static char insDe[96], insAte[96];
static int insTipo(int op) {
  switch (op) {
    case AJ_FONTE_PRAZO: case AJ_LINK_PRAZO: case AJ_MANTER_PRAZO: case AJ_P2P_PRAZO_META: case AJ_LIVETV_ESPERA: case AJ_ESMAECER: case AJ_EXT_AUDIO_PASSO: return INS_TEMPO;
    case AJ_TAM_MAX: case AJ_TAM_MIN: case AJ_CACHE_SEEK: case AJ_BUFFER: case AJ_TEX_MB: case AJ_P2P_LIMITE: return INS_TAM;
    case AJ_LEG1_OPACIDADE: case AJ_LEG2_OPACIDADE: case AJ_VIDRO_OPAC: return INS_OPAC;
    case AJ_BRILHO_PLAYER: return INS_LUZ;
    case AJ_TAMANHO_UI: case AJ_ESCALA_TEXTO: case AJ_LEG2_TAMANHO: case AJ_TAMANHO_AJUSTES: return INS_ESCALA;
    case AJ_LEG1_POSICAO: case AJ_LEG2_POSICAO: return INS_POS;
    case AJ_BUFFER_NATIVE_CONNECTIONS: case AJ_BUFFER_CONVERSION_CONNECTIONS: return INS_VIAS;
    case AJ_HERO_LISTA: case AJ_ITENS_FILEIRA: return INS_CARTAZES;
    case AJ_PROXIMO_CONTAGEM: case AJ_EXPANDIR_ATRASO: case AJ_HERO_TRAILER_ESPERA: case AJ_AUDIO_OFFSET: case AJ_LEG1_ATRASO: case AJ_LEG2_ATRASO: case AJ_SEEKR_AJUSTE: return INS_TEMPO;
    case AJ_LEG1_TAMANHO: return INS_ESCALA;
    case AJ_LEG1_FUNDO_OPAC: case AJ_DET_VEU: return INS_OPAC;
    case AJ_PROF_BRILHO: return INS_LUZ;
    case AJ_ESPACO_FILEIRAS: case AJ_LEG1_ESPACO: return INS_VAO;
    case AJ_ESPACO_TITULOS: return INS_LADO;
    case AJ_LARGURA_DP: return INS_LARG;
    case AJ_RAIO_DP: return INS_CANTO;
    case AJ_CW_CONCLUIDO: case AJ_CW_MINIMO: return INS_PROG;
    case AJ_AMPLIACAO_NITIDEZ: case AJ_MINIATURA_RES: return INS_NIVEL;
  }
  return OPCOES[op].tipo == OP_NUMERO ? INS_ICONE : INS_NADA;
}
// O texto em portugues do valor: a chave dos desenhos e das unidades.
// Os nomes de idioma ja chegam traduzidos (linguas.c): vale o codigo.
static const char *rpIdioma(int op, int v) {
  static const char *const N[][2] = { { "pt", "Português" }, { "en", "Inglês" }, { "es", "Espanhol" }, { "de", "Alemão" }, { "ar", "Árabe" }, { "zh", "Chinês" }, { "da", "Dinamarquês" }, { "ko", "Coreano" },
    { "fr", "Francês" }, { "el", "Grego" }, { "he", "Hebraico" }, { "nl", "Holandês" }, { "hi", "Hindi" }, { "hu", "Húngaro" }, { "id", "Indonésio" }, { "it", "Italiano" }, { "ja", "Japonês" }, { "no", "Norueguês" },
    { "pl", "Polonês" }, { "ro", "Romeno" }, { "ru", "Russo" }, { "sv", "Sueco" }, { "th", "Tailandês" }, { "cs", "Tcheco" }, { "tr", "Turco" }, { "uk", "Ucraniano" }, { "vi", "Vietnamita" }, { "fi", "Finlandês" },
    { "hr", "Croata" }, { "sr", "Sérvio" }, { "bs", "Bósnio" }, { "es-419", "Espanhol (Latinoamérica)" }, { "pt-pt", "Português (Portugal)" }, { "es-es", "Espanhol (Espanha)" } };
  const char *c = NULL;
  int i;
  if (v < 0) return NULL;
  if (op == AJ_TRAILER_AUDIO) c = v < nTrAud ? TRAUD_COD[v] : NULL;
  else if (op == AJ_AUD_LINGUA || op == AJ_AUD_LINGUA2 || op == AJ_LEG_LINGUA || op == AJ_LEG_LINGUA2) c = v < nLingua ? ling_opcao_codigo(v) : NULL;
  if (c && (!c[0] || c[0] == '*' || c[0] == '~')) return op == AJ_TRAILER_AUDIO ? c[0] ? "Original" : "Automático" : !c[0] ? "Da conta" : c[0] == '*' ? "Todas" : "Original do título";
  for (i = 0; c && i < (int)(sizeof N / sizeof *N); i++) if (!strcasecmp(N[i][0], c)) return N[i][1];
  return NULL;
}
static const char *rpCru(int op, int v, char *b, size_t n) {
  const char *id = rpIdioma(op, v);
  if (id) return id;
  if (OPCOES[op].valores && v >= 0 && v < OPCOES[op].n && OPCOES[op].valores[v]) return OPCOES[op].valores[v];
  uxValorTexto(op, v, b, n);
  return b;
}
static double insMedida(const char *s) {   // em segundos, MB ou o proprio numero; -1 = nao e numero
  char *f;
  double q;
  if (!s || !isdigit((unsigned char)*s)) return -1;
  q = strtod(s, &f);
  while (*f == ' ') f++;
  if (!strncmp(f, "ms", 2)) return q / 1000;
  if (!strncmp(f, "min", 3)) return q * 60;
  if (!strncmp(f, "dia", 3)) return q * 86400;
  if (*f == 'h') return q * 3600;
  if (!strncmp(f, "GB", 2)) return q * 1024;
  return q;
}
static float insAlvo(int op, int v) {   // para onde o instrumento vai
  int i, n = rpN(op), t = insTipo(op), antes = 0, tot = 0;
  char b[160];
  double q;
  if (OPCOES[op].tipo == OP_NUMERO) {
    const Opcao *o = &OPCOES[op];
    if (t == INS_ESCALA) return (float)v / 100.0f;
    if (t == INS_TEMPO) return o->min < 0 ? 0.48f * (float)v / (float)o->max : fminf(1, (float)(v - o->min) / (float)(o->max - o->min) * 0.95f + 0.03f);   // com sinal: para os dois lados do zero
    if (t == INS_PROG || t == INS_OPAC || t == INS_LUZ) return (float)v / 100.0f;
    if (t == INS_NIVEL) return (float)(v - o->min + 1);
    return (float)(v - o->min) / (float)(o->max - o->min);
  }
  if (t == INS_TEMPO) {   // as mesmas fracoes do relogio da previa (9-cenas-1.js)
    static const float FP[] = { 0, .12f, .2f, .32f, .5f, .75f, 1 }, LP[] = { .04f, .08f, .12f, .25f, .5f, 1, 1, 1, 1 }, MP[] = { .04f, .1f, .18f, .5f, 1 }, PP[] = { .25f, .5f, .75f, 1 }, ES[] = { 0, .08f, .16f, .3f, .6f, 1 }, LT[] = { 0, .42f, .75f };
    #define INS_F(o, x) if (op == o && v >= 0 && v < (int)(sizeof x / sizeof *x)) return x[v]
    INS_F(AJ_FONTE_PRAZO, FP); INS_F(AJ_LINK_PRAZO, LP); INS_F(AJ_MANTER_PRAZO, MP); INS_F(AJ_P2P_PRAZO_META, PP); INS_F(AJ_ESMAECER, ES); INS_F(AJ_LIVETV_ESPERA, LT);
    #undef INS_F
  }
  q = insMedida(rpCru(op, v, b, sizeof b));
  if (t == INS_ESCALA) return q < 0 ? 1.0f : (float)q / 100.0f;
  if (t == INS_OPAC || t == INS_LUZ) return q < 0 ? 1.0f : (float)q / 100.0f;
  if (t == INS_VIAS || t == INS_CARTAZES) return q < 0 ? 0.0f : (float)q;
  if (q < 0) { const char *s = rpCru(op, v, b, sizeof b); return !strcmp(s, "Sem limite") || !strcmp(s, "Todos os add-ons") ? 1.0f : 0.0f; }
  for (i = 0; i < n; i++) { char c[160]; double w = insMedida(rpCru(op, rpValor(op, i), c, sizeof c)); if (w < 0) continue; tot++; if (w <= q) antes++; }
  return t == INS_POS ? (tot > 1 ? (float)(antes - 1) / (float)(tot - 1) : 0) : (float)antes / ((float)tot + 0.35f);
}
static void insAtualizar(int op, int v, float dt, int red) {
  char b[160];
  if (op != insOp) {   // nasce do zero e corre ate o valor de agora
    insOp = op; insVal = v;
    insK = nv_mola(insTipo(op) == INS_ESCALA ? 1.0f : 0.0f, NV_MV_ILHA_L); insTroca = nv_mola(1, NV_MV_TEXTO);
    uxValorTexto(op, v, insAte, sizeof insAte); insDe[0] = 0;
  } else if (v != insVal) {
    insVal = v; memcpy(insDe, insAte, sizeof insDe);
    uxValorTexto(op, v, b, sizeof b); snprintf(insAte, sizeof insAte, "%s", b);
    insTroca.x = insTroca.v = 0;
  }
  insK.alvo = insAlvo(op, v); insTroca.alvo = 1;
  nv_mola_anda(&insK, dt, red); nv_mola_anda(&insTroca, dt, red);
}
static const char *insSimbolo(int op, int v) {   // o icone de um valor que nao e numero
  char b[160];
  const char *s = rpCru(op, v, b, sizeof b);
  if (OPCOES[op].tipo == OP_NUMERO || insMedida(s) >= 0) return NULL;
  if (!strncmp(s, "Autom", 5)) return "aj_wand-sparkles";
  if (!strcmp(s, "Todos os add-ons")) return "aj_puzzle";
  if (!strcmp(s, "Desligado")) return insTipo(op) == INS_TEMPO ? "aj_timer-off" : "aj_ban";
  if (!strncmp(s, "Instant", 7)) return "aj_zap";
  if (!strncmp(s, "Igual", 5)) return "aj_equal";
  return "";   // sem limite: o sinal de infinito
}
static void insTexto(TxtEstilo e, const char *s, float cx, float cy, float w, float a) {
  TxtLinha l;
  if (a <= 0.004f || !s[0]) return;
  if ((float)txt_largura(AJ_TEXTO(e), s) > w) e = TXT_G23B;
  if ((float)txt_largura(AJ_TEXTO(e), s) > w) e = TXT_AJ_16B;
  l = txt_linha_corta_bruta(AJ_TEXTO(e), s, AJ_TX, w);
  txt_desenhar_alpha(l, cx - l.w * 0.5f, cy - l.h * 0.5f, a);
}
static void insValor(TxtEstilo e, float cx, float cy, float w, float a) {   // rola: o novo sobe, o antigo sai na frente
  float n = triClamp(insTroca.x, 0, 1);
  insTexto(e, insAte, cx, cy + 12.0f * (1 - n), w, a * n);
  if (insDe[0] && n < 0.98f) insTexto(e, insDe, cx, cy - 12.0f * n, w, a * triClamp(1 - n * 1.6f, 0, 1));
}
static void insCor(float x, float y, float w, float h, float raio, unsigned c, float a) { if (w > 0.2f && h > 0.2f) gfx_cor((GfxRect){ x, y, w, h }, fminf(raio, fminf(w, h) * 0.5f) / h, GFX_TOK_RGB(c), a); }
// O relogio: `f` de 0 a 1 enche a volta; negativo anda para tras, a partir do alto.
static void insMostrador(float cx, float cy, float f, float a) {
  float d = 152, x = cx - d * 0.5f, y = cy - d * 0.5f, ang = f * 6.2831853f, m = fminf(fabsf(f), 0.9995f), px, py;
  int i;
  gfx_cor((GfxRect){ x, y, d, d }, 0.5f, 0, 0, 0, 0.34f * a);
  for (i = 0; i < 12; i++) {   // as horas: acendem quando o ponteiro passa
    float t0 = (float)i / 12.0f, an = t0 * 6.2831853f, on, s = i % 3 ? 4.0f : 7.0f;
    on = triClamp((m - (f < 0 && i ? 1 - t0 : t0)) * 24.0f + 1.0f, 0, 1);
    insCor(cx + 56.0f * sinf(an) - s * 0.5f, cy - 56.0f * cosf(an) - s * 0.5f, s, s, s, NV_C_GLASS_FG, (0.22f + 0.68f * on) * a);
  }
  gfx_arco((GfxRect){ x, y, d, d }, 9.0f, 0, 0.9995f, 1, 1, 1, 0.10f * a);
  if (m > 0.002f) gfx_arco((GfxRect){ x, y, d, d }, 9.0f, f < 0 ? 1 - m : 0, m, GFX_TOK_RGB(NV_C_AJ_PECA_8FB8FF), a);
  px = cx + (d * 0.5f - 4.5f) * sinf(ang); py = cy - (d * 0.5f - 4.5f) * cosf(ang);
  insCor(px - 9, py - 9, 18, 18, 9, NV_C_GLASS_FG, a);
}
// `r`: a area do instrumento. `a` ja leva a entrada do bloco.
static void insDesenhar(int op, GfxRect r, float a) {
  int t = insTipo(op), i;
  float cx = r.x + r.w * 0.5f, cy = r.y + r.h * 0.5f, k = insK.x, sa = triClamp(insTroca.x, 0, 1) * a;
  const char *sim = insSimbolo(op, insVal);
  if (a <= 0.004f) return;
  if (t == INS_TEMPO) {
    insMostrador(cx, cy, triClamp(k, -0.5f, 1), a);
    if (sim && sim[0]) { gfx_icone((GfxRect){ cx - 22, cy - 22, 44, 44 }, sim, GFX_TOK_RGB(NV_C_GLASS_FG), sa); if (insDe[0]) insTexto(TXT_G30B, insDe, cx, cy, 92, a - sa); }
    else if (sim) insTexto(TXT_AJ_NUM58, "∞", cx, cy, 92, sa);
    else insValor(TXT_G30B, cx, cy, 92, a);
    return;
  }
  { int passo = OPCOES[op].tipo == OP_NUMERO;   // no passo a passo o valor ja esta ao lado
    float yb, h, y0;
    if (r.h > 260) { r.y = cy - 116; r.h = 232; }   // lista comprida: o conjunto fica junto, no meio
    yb = r.y + r.h - 18.0f; h = r.h - (passo ? 8.0f : 44.0f); y0 = r.y + 2.0f;   // desenho em cima, valor embaixo
    if (!passo) insValor(TXT_G23B, cx, yb, r.w - 12, a);
    cy = y0 + h * 0.5f;
    if (t == INS_TAM) {   // pilha de discos que enche
      float w = 104, dh = fminf(24, (h - 24) / 5), y = cy + 2.5f * (dh + 5) - dh;
      for (i = 0; i < 5; i++, y -= dh + 5) {
        float on = sim && !sim[0] ? 1 : triClamp(k * 5.0f - (float)i, 0, 1);
        insCor(cx - w * 0.5f, y, w, dh, 8, NV_C_GLASS_FG, 0.10f * a);
        insCor(cx - w * 0.5f, y, w * on, dh, 8, k > 0.82f ? NV_C_AJ_PECA_F0905A : NV_C_AJ_PECA_04BF8A, a);
        insCor(cx + w * 0.5f - 16, y + dh * 0.5f - 3, 6, 6, 3, NV_C_GLASS_FG, (0.35f + 0.5f * on) * a);
      }
    } else if (t == INS_OPAC) {   // o quadriculado aparece por tras
      float s = fminf(h - 8, 132), q = s / 6, x = cx - s * 0.5f, y = cy - s * 0.5f;
      int j;
      for (j = 0; j < 6; j++) for (i = 0; i < 6; i++) insCor(x + i * q, y + j * q, q, q, 0, NV_C_GLASS_FG, ((i + j) & 1 ? 0.26f : 0.08f) * (op == AJ_DET_VEU || op == AJ_LEG1_FUNDO_OPAC ? 2.4f : 1.0f) * a);
      insCor(x + q * 0.75f, y + q * 0.75f, s - q * 1.5f, s - q * 1.5f, 99, op == AJ_DET_VEU || op == AJ_LEG1_FUNDO_OPAC ? NV_C_AJ_PECA_101116 : NV_C_GLASS_FG, triClamp(k, 0, 1) * a);
    } else if (t == INS_LUZ) {
      float raio = 20.0f + 12.0f * k;
      for (i = 0; i < 12; i++) {
        float an = (float)i * 0.5235988f, c0 = raio + 12, c1 = c0 + 26.0f * k;
        int p, np = 5;
        for (p = 0; p < np; p++) { float q = c0 + (c1 - c0) * (float)p / (float)(np - 1); insCor(cx + q * sinf(an) - 3, cy - q * cosf(an) - 3, 6, 6, 3, NV_C_AJ_PECA_F5C518, triClamp(k * 1.1f, 0.2f, 1) * a); }
      }
      insCor(cx - raio, cy - raio, raio * 2, raio * 2, 99, NV_C_AJ_PECA_F5C518, triClamp(0.25f + 0.75f * k, 0, 1) * a);
    } else if (t == INS_ESCALA) {
      float base = op == AJ_LEG2_TAMANHO || op == AJ_LEG1_TAMANHO ? 34.0f : 56.0f, px = base * triClamp(k, 0.4f, 3.0f);
      TxtLinha l = txt_linha_bruta(AJ_TEXTO(TXT_AJ_NUM110), "Aa", AJ_TX);
      float z = px / 110.0f, meia = 110.0f * 0.36f * z;
      for (i = -1; i < 2; i += 2) insCor(cx - 66, cy + (float)i * (meia + 9) - 1, 132, 2, 1, NV_C_AJ_PECA_8FB8FF, 0.8f * a);   // as guias medem a letra
      gfx_transformar(cx, cy, z, 0, 0);
      txt_desenhar_alpha(l, cx - l.w * 0.5f, cy - l.h * 0.5f, a);
      gfx_sem_transformar();
    } else if (t == INS_POS) {   // a legenda sobe e desce na tela
      float w = 156, hh = 92, x = cx - w * 0.5f, y = cy - hh * 0.5f, ly;
      insCor(x, y, w, hh, 12, NV_C_GLASS_FG, 0.12f * a);
      insCor(x + 5, y + 5, w - 10, hh - 10, 8, NV_C_AJ_PECA_101116, 0.8f * a);
      ly = y + hh - 24 - k * (hh - 42);
      insCor(x + 34, ly, w - 68, 7, 3.5f, NV_C_AJ_PECA_F5C518, a);
      insCor(x + 50, ly + 11, w - 100, 5, 2.5f, NV_C_GLASS_FG, 0.6f * a);
    } else if (t == INS_VIAS) {
      for (i = 0; i < 4; i++) {
        float on = triClamp(k - (float)i, 0, 1), y = cy - 45 + (float)i * 30, w = 118, x = cx - w * 0.5f;
        insCor(x, y - 3, w, 6, 3, NV_C_GLASS_FG, 0.12f * a); insCor(x, y - 3, w * on, 6, 3, NV_C_AJ_PECA_8FB8FF, a);
        insCor(x + w * on - 8, y - 8, 16, 16, 8, NV_C_GLASS_FG, on * a);
      }
    } else if (t == INS_CARTAZES) {
      for (i = 0; i < 24; i++) {
        float on = triClamp(k - (float)i, 0, 1), s = 0.7f + 0.3f * on, x = cx - 70 + (float)(i % 6) * 24 + 10, y = cy - 54 + (float)(i / 6) * 29 + 13;
        insCor(x - 9, y - 12, 18, 24, 4, NV_C_GLASS_FG, 0.08f * a); insCor(x - 9 * s, y - 12 * s, 18 * s, 24 * s, 4, i % 5 == 2 ? NV_C_AJ_PECA_8FB8FF : NV_C_GLASS_FG, 0.85f * on * a);
      }
    } else if (t == INS_VAO) {   // duas fileiras que se afastam
      float v = 8 + 46 * triClamp(k, 0, 1);
      for (i = 0; i < 4; i++) { insCor(cx - 70 + (float)i * 36, cy - v * 0.5f - 36, 30, 36, 5, NV_C_GLASS_FG, 0.75f * a); insCor(cx - 70 + (float)i * 36, cy + v * 0.5f, 30, 36, 5, NV_C_GLASS_FG, 0.4f * a); }
      insCor(cx - 1.5f, cy - v * 0.5f + 2, 3, v - 4, 1.5f, NV_C_AJ_PECA_8FB8FF, a);
    } else if (t == INS_LADO) {
      float v = 4 + 34 * triClamp(k, 0, 1);
      for (i = -1; i < 2; i++) insCor(cx - 20 + (float)i * (40 + v), cy - 30, 40, 60, 6, NV_C_GLASS_FG, (i ? 0.4f : 0.85f) * a);
    } else if (t == INS_LARG) {
      float w = 46 + 78 * triClamp(k, 0, 1), hh = fminf(w * 1.3f, h - 22);
      insCor(cx - w * 0.5f, cy - hh * 0.5f - 8, w, hh, 10, NV_C_AJ_PECA_8FB8FF, 0.9f * a);
      insCor(cx - w * 0.5f, cy + hh * 0.5f + 2, w, 3, 1.5f, NV_C_GLASS_FG, a); insCor(cx - w * 0.5f, cy + hh * 0.5f - 3, 3, 13, 1.5f, NV_C_GLASS_FG, a); insCor(cx + w * 0.5f - 3, cy + hh * 0.5f - 3, 3, 13, 1.5f, NV_C_GLASS_FG, a);
    } else if (t == INS_CANTO) {
      gfx_cor((GfxRect){ cx - 52, cy - 66, 104, 132 }, 46.0f * triClamp(k, 0, 1) / 132.0f, GFX_TOK_RGB(NV_C_AJ_PECA_8FB8FF), 0.9f * a);
    } else if (t == INS_PROG) {   // quanto do filme ja passou
      insCor(cx - 74, cy - 50, 148, 83, 12, NV_C_GLASS_FG, 0.14f * a);
      gfx_icone((GfxRect){ cx - 18, cy - 27, 36, 36 }, op == AJ_CW_CONCLUIDO && k > 0.5f ? "aj_check" : "aj_play", GFX_TOK_RGB(NV_C_GLASS_FG), 0.9f * a);
      insCor(cx - 74, cy + 46, 148, 9, 4.5f, NV_C_GLASS_FG, 0.16f * a); insCor(cx - 74, cy + 46, fmaxf(9, 148 * triClamp(k, 0, 1)), 9, 4.5f, NV_C_AJ_PECA_8FB8FF, a);
    } else if (t == INS_NIVEL) {
      int n = OPCOES[op].max - OPCOES[op].min + 1;
      for (i = 0; i < n; i++) { float on = triClamp(k - (float)i, 0, 1), hb = 34 + 78.0f * (float)i / (float)(n - 1), w = 18, x = cx - (float)n * 14 + (float)i * 28 + 5; insCor(x, cy + 56 - hb, w, hb, 6, NV_C_GLASS_FG, 0.12f * a); insCor(x, cy + 56 - hb * on, w, hb * on, 6, NV_C_AJ_PECA_8FB8FF, a); }
    } else gfx_icone((GfxRect){ cx - 34, cy - 34, 68, 68 }, r2Icone(op), GFX_TOK_RGB(NV_C_GLASS_FG), a);
    if (sim && sim[0] && (t == INS_TAM || t == INS_CARTAZES || t == INS_POS)) {   // Automatico, Desligado: o simbolo por cima
      insCor(cx - 34, cy - 34, 68, 68, 34, NV_C_AJ_PECA_FUNDO_1, 0.96f * sa);
      gfx_icone((GfxRect){ cx - 18, cy - 18, 36, 36 }, sim, GFX_TOK_RGB(NV_C_GLASS_FG), sa);
    }
  }
}
// --- UM NUMERO, PASSO A PASSO --------------------------------------------------------
static void rpPontPasso(int d, int b) { (void)b; if (r2PopupAberto()) { uxRodape = 0; uxPendente = limita(uxOp, uxPendente + d * OPCOES[uxOp].passo); } }
static void rpPontPadrao(int a, int b) { (void)a; (void)b; if (r2PopupAberto()) { uxPendente = uxValorPadrao(uxOp); uxRodape = 0; } }
static void insPasso(int op, GfxRect r, float a, int viva) {   // ‹ 5 s ›, a regua e o padrao
  const Opcao *o = &OPCOES[op];
  int pad = uxTemPadrao(op) ? uxValorPadrao(op) : o->min, k, rod = viva && uxRodape;
  float fr = triClamp((float)(rpPend - o->min) / (float)(o->max - o->min), 0, 1), v, y;
  GfxRect q = { r.x, r.y + 4, r.w, 84 }, p = { r.x, r.y + r.h - 60, r.w, 54 };
  R2Foco *fo = r2FocoDe(R2F_ESC + 60, !rod);
  char b[160], t[220];
  v = r2FocoV(fo);
  if (fo) r2Erguer(q, fo);
  gfx_cor(q, 16 / q.h, 0, 0, 0, 0.26f * (1 - v) * a);
  if (v > 0) { gfx_sombra_caixa_sob(q, 16, 0, 6, 18, NV_C_FLOW00_SHADOW, 0.5f * v * a); fluxo00_papel(q, 16, v * a); }
  { unsigned c = v > 0.5f ? NV_C_AJ_FOCO_TINTA : NV_C_GLASS_FG;
    float n = triClamp(insTroca.x, 0, 1), cy = q.y + q.h * 0.5f;
    for (k = 0; k < 2; k++) {
      const char *s = k ? insAte : insDe;
      float al = (k ? n : triClamp(1 - n * 1.6f, 0, 1)) * a;
      if (!s[0] || al <= 0.004f) continue;
      { TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_VOD_38B), s, GFX_TOK_BYTES(c), 255, q.w - 130); txt_desenhar_alpha(l, q.x + (q.w - l.w) * 0.5f, cy - l.h * 0.5f + (k ? 12 * (1 - n) : -12 * n), al); }
    }
    gfx_icone((GfxRect){ q.x + 18, cy - 15, 30, 30 }, "aj_chevron-left", GFX_TOK_RGB(c), (rpPend > o->min ? 1 : 0.25f) * a);
    gfx_icone((GfxRect){ q.x + q.w - 48, cy - 15, 30, 30 }, "aj_chevron-right", GFX_TOK_RGB(c), (rpPend < o->max ? 1 : 0.25f) * a); }
  if (fo) gfx_sem_transformar();
  y = q.y + q.h + 24;
  insCor(r.x + 4, y, r.w - 8, 7, 3.5f, NV_C_GLASS_FG, 0.14f * a);
  if (o->min < 0) { float z = -(float)o->min / (float)(o->max - o->min), x0 = fminf(fr, z), x1 = fmaxf(fr, z); insCor(r.x + 4 + (r.w - 8) * x0, y, (r.w - 8) * (x1 - x0), 7, 3.5f, NV_C_AJ_PECA_8FB8FF, a); insCor(r.x + 2.5f + (r.w - 8) * z, y - 5, 3, 17, 1.5f, NV_C_GLASS_FG, 0.6f * a); }
  else insCor(r.x + 4, y, (r.w - 8) * fr, 7, 3.5f, NV_C_AJ_PECA_8FB8FF, a);
  insCor(r.x + 4 + (r.w - 8) * fr - 9, y - 5.5f, 18, 18, 9, NV_C_GLASS_FG, a);
  if (viva) {
    ponteiro_alvo(q.x, q.y, q.w * 0.3f, q.h, NULL, rpPontPasso, -1, 0); ponteiro_alvo(q.x + q.w * 0.7f, q.y, q.w * 0.3f, q.h, NULL, rpPontPasso, 1, 0);
  }
  if (!uxTemPadrao(op)) return;
  fo = r2FocoDe(R2F_ESC + 61, rod); v = r2FocoV(fo);
  if (fo) r2Erguer(p, fo);
  gfx_cor(p, 14 / p.h, 0, 0, 0, 0.26f * (1 - v) * a);
  if (v > 0) { gfx_sombra_caixa_sob(p, 14, 0, 6, 18, NV_C_FLOW00_SHADOW, 0.5f * v * a); fluxo00_papel(p, 14, v * a); }
  uxValorTexto(op, pad, b, sizeof b);
  snprintf(t, sizeof t, "%s · %s", i18n("Padrão"), b);
  { unsigned c = v > 0.5f ? NV_C_AJ_FOCO_TINTA : NV_C_GLASS_FG;
    TxtLinha l = txt_linha_corta_bruta(AJ_TEXTO(TXT_G21B), t, GFX_TOK_BYTES(c), 255, p.w - 80);
    float x = p.x + (p.w - l.w - 32) * 0.5f, yc = p.y + p.h * 0.5f, al = (v > 0.5f ? 1 : 0.75f) * a;
    gfx_icone((GfxRect){ x, yc - 11, 22, 22 }, "aj_rotate-ccw", GFX_TOK_RGB(c), al);
    txt_desenhar_alpha(l, x + 32, yc - l.h * 0.5f, al); }
  if (fo) gfx_sem_transformar();
  if (viva) ponteiro_alvo(p.x, p.y, p.w, p.h, NULL, rpPontPadrao, 0, 0);
}
// Os limites do controle parental, no painel deles: o relogio ao lado das opcoes.
static void insSelo(GfxRect r, int i, float a) {   // a classificacao, na cor dela
  static const unsigned SELO[] = { NV_C_AJ_PECA_218649, NV_C_AJ_PECA_1276CE, NV_C_AJ_PECA_F5C518, NV_C_AJ_PECA_F0905A, NV_C_AJ_PECA_ED1C24, NV_C_AJ_PECA_101116 };
  unsigned t = i == 2 || i == 3 ? NV_C_AJ_FOCO_TINTA : NV_C_GLASS_FG;
  char s[8];
  TxtLinha l;
  if (i) snprintf(s, sizeof s, "%d", 8 + 2 * i); else snprintf(s, sizeof s, "L");
  gfx_cor(r, 10.0f / r.h, GFX_TOK_RGB(SELO[i < 0 ? 0 : i < 6 ? i : 5]), a);
  l = txt_linha_bruta(AJ_TEXTO(TXT_G23B), s, GFX_TOK_BYTES(t), 255);
  txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, a);
}
static void insParental(GfxRect r, int min, float a) {
  static NvMola m = { 0, 0, 0, 16, .84f };
  static Uint32 em;
  Uint32 ja = SDL_GetTicks();
  float dt = em ? fminf((float)(ja - em) / 1000.0f, 0.05f) : 0;
  char b[40];
  em = ja; m.alvo = min > 0 ? (float)min / 240.0f : 1;
  nv_mola_anda(&m, dt, ajustes_animacoes_reduzidas());
  insMostrador(r.x + r.w * 0.5f, r.y + r.h * 0.5f, triClamp(m.x, 0, 1), a);
  if (min > 0) { ajPenParentText(PR_TEMPO, min, b, sizeof b); insTexto(TXT_G26B, b, r.x + r.w * 0.5f, r.y + r.h * 0.5f, 92, a); }
  else insTexto(TXT_AJ_NUM58, "∞", r.x + r.w * 0.5f, r.y + r.h * 0.5f, 92, a);
}
// --- O DESENHO DE CADA VALOR ---------------------------------------------------------
static int rpEmOp = -1, rpEm[64];
static int rpEmblema(int op, int i) {   // 0 = nao tem: vale o icone da funcao
  int k, j;
  char b[160];
  if (rpEmOp != op) {
    rpEmOp = op;
    for (k = 0; k < 64; k++) {
      const char *s = k < rpN(op) ? rpCru(op, rpValor(op, k), b, sizeof b) : "";
      rpEm[k] = 0;
      for (j = 0; s[0] && j < (int)(sizeof VALORES_EM / sizeof *VALORES_EM); j++)
        if ((VALORES_EM[j].op == op || (VALORES_EM[j].op < 0 && !rpEm[k])) && !strcmp(VALORES_EM[j].valor, s)) { rpEm[k] = VALORES_EM[j].em; if (VALORES_EM[j].op == op) break; }
    }
  }
  return i >= 0 && i < 64 ? rpEm[i] : 0;
}
static int rpEhFonte(int op) { return op == AJ_FONTE_UI || op == AJ_LEG1_FONTE || op == AJ_LEG2_FONTE; }
static TxtFamilia rpFamilia(const char *s) { int i; for (i = 1; i < TXT_FAMILIA_N; i++) if (!strcmp(s, TXT_FAMILIAS_PT[i])) return (TxtFamilia)i; return txt_fonte_interface(); }
