// A luz da migração usa três formas pequenas, repetidas em lotes. O único
// upload é o atlas de 48 KiB. As posições são funções do tempo da cena,
// inclusive quando se volta no replay. Não guardamos nenhuma foto aqui.
enum { E21_PINGO, E21_AURA, E21_ESTRELA, E21_CELULA = 16, E21_NIVEIS = 16 };
static struct { GLuint tex; unsigned contexto; int tentou; } particulas;

void estreia21_ui_liberar(void) {
  if (particulas.tex && particulas.contexto == gfx_ctx_geracao()) gfx_tex_rgba_destruir(particulas.tex);
  particulas.tex = 0;
  particulas.tentou = 0;
}

static int atlas(void) {
  enum { W = E21_CELULA * E21_NIVEIS, H = 3 * E21_CELULA };
  if (particulas.contexto != gfx_ctx_geracao()) estreia21_ui_liberar();
  if (!particulas.tentou) {
    particulas.contexto = gfx_ctx_geracao();
    particulas.tentou = 1;
    unsigned char *rgba = malloc(W * H * 4);
    if (!rgba) return 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
      float u = fabsf((x % E21_CELULA + .5f) / E21_CELULA * 2 - 1);
      float v = fabsf((y % E21_CELULA + .5f) / E21_CELULA * 2 - 1);
      float r2 = u * u + v * v, k = (float)(1 + x / E21_CELULA) / E21_NIVEIS;
      int tipo = y / E21_CELULA;
      float a = tipo == E21_PINGO ? 1 - curva(.035f, .68f, r2) :
                tipo == E21_AURA ? expf(-6 * r2) :
                (1 - curva(.82f, 1, fmaxf(u, v))) * (1 - curva(.022f, .080f, u * v + .027f * r2));
      unsigned char *p = rgba + (y * W + x) * 4;
      p[0] = p[1] = p[2] = 255;
      p[3] = (unsigned char)(a * k * k * 255 + .5f);
    }
    particulas.tex = gfx_tex_rgba_criar(W, H, rgba);
    free(rgba);
  }
  return particulas.tex != 0;
}

typedef struct {
  GfxGlifoQuad v[256];
  int n;
  float x0, y0, x1, y1;
  unsigned cor;
  float a;
} Brilhos;
static void enviar(Brilhos *b) {
  if (!b->n) return;
  GfxRect r = {b->x0, b->y0, b->x1 - b->x0, b->y1 - b->y0};
  gfx_texto_lote(particulas.tex, b->v, b->n, r, GFX_TOK_RGBA(b->cor) * b->a);
  b->n = 0;
}
static void ponto(Brilhos *b, float x, float y, float d, int tipo, float a) {
  if (a < .003f || d <= 0) return;
  float k = (int)(sqrtf(limitar(a)) * (E21_NIVEIS - 1) + .5f);
  float u = k / E21_NIVEIS, v = tipo / 3.f;
  x -= d / 2;
  y -= d / 2;
  if (!b->n) { b->x0 = x; b->x1 = x + d; b->y0 = y; b->y1 = y + d; }
  else {
    b->x0 = fminf(b->x0, x); b->x1 = fmaxf(b->x1, x + d);
    b->y0 = fminf(b->y0, y); b->y1 = fmaxf(b->y1, y + d);
  }
  b->v[b->n++] = (GfxGlifoQuad){x, y, d, d, u, v, u + 1.f / E21_NIVEIS, v + 1.f / 3};
  if (b->n == 256) enviar(b);
}
static float fracao(float x) { return x - floorf(x); }
// A distribuição das faíscas é estável ao pausar ou voltar no relógio.
static float amostra(unsigned i) {
  i ^= i >> 16;
  i *= 2246822519u;
  i ^= i >> 13;
  i *= 3266489917u;
  return (i & 65535u) / 65536.f;
}
static void estrela(float x, float y, float tamanho, float a) {
  Brilhos b = {.cor = NV_E21_FULGOR, .a = a};
  ponto(&b, x, y, tamanho * 5, E21_AURA, .43f);
  ponto(&b, x, y, tamanho * 2, E21_AURA, .76f);
  enviar(&b);
  b.cor = NV_E21_BRANCO;
  ponto(&b, x, y, tamanho * 1.20f, E21_ESTRELA, 1);
  enviar(&b);
}

static void poeira(float t, float a) {
  Brilhos b = {.cor = NV_E21_PO, .a = a};
  for (int i = 1; i <= 325; i++) {
    float x = 946 + 918 * fracao(amostra(i) + .013f * t);
    float y = 107 + 740 * fracao(amostra(i + 400) - .009f * t) + 12 * sinf(1.7f * t + i);
    float brilho = .5f + .5f * sinf(i * 43.5f + t * 2.2f);
    float op = brilho * curva(940, 1150, x) * (1 - curva(1710, 1864, x));
    ponto(&b, x, y, 1.1f + fracao(i * .74873f) * 3.7f, E21_PINGO, op * .8f);
    if (!(i % 38)) ponto(&b, x, y, 14, E21_ESTRELA, op * .61f);
  }
  enviar(&b);
}

static void orbita(float angulo, float rx, float ry, unsigned c, float a) {
  // Incremento angular fixo. O núcleo e o halo seguem a mesma elipse.
  float x = cosf(angulo), y = sinf(angulo);
  float cx = 1402 + rx * x, cy = 467 + ry * y;
  const float seno = .0039999893f, cosseno = .999992f;
  Brilhos b = {.cor = c, .a = a};
  for (int i = 0; i < 800; i++) {
    float u = 1 - i / 800.f;
    float px = 1402 + x * rx, py = 467 + y * ry;
    ponto(&b, px, py, 2.6f + .85f * u, E21_PINGO, .80f * u * u);
    if (!(i % 4)) ponto(&b, px, py, 13, E21_AURA, .22f * u * u);
    float prox = x * cosseno + y * seno;
    y = y * cosseno - x * seno;
    x = prox;
  }
  enviar(&b);
  estrela(cx, cy, 25, a);
}

// Uma estrela deixa o retrato e chega ao respectivo indicador na confirmação.
static void confirmar(float t, int i) {
  if (i < 0 || i > 7) return;
  float u = (t - e21_instante(i) * .001f + .58f) / .58f;
  if (u <= 0 || u >= 1) return;
  float a = curva(0, .15f, u);
  Brilhos b = {.cor = NV_E21_ORBITA_MEL, .a = a};
  float x = 0, y = 0;
  for (int j = 40; j >= 0; j--) {
    float v = limitar(u - j * .005f);
    x = 1190 - 365 * v;
    y = 470 + (365 + 65 * i - 470) * v - 72 * sinf(E21_PI * v);
    ponto(&b, x, y, 4, E21_AURA, .9f * (1 - j / 41.f));
  }
  enviar(&b);
  estrela(x, y, 18, a);
}

typedef struct { float y, rx, inclinacao; } Feixe;
static float passagem(Feixe f, float dx, int frente) {
  float u = dx / f.rx;
  float h = 46 * sqrtf(fmaxf(0, 1 - u * u));
  return f.y - 46 + dx * f.inclinacao + (frente ? h : -h);
}
static void anel(Feixe f, float t, float a, int frente) {
  Brilhos b = {.cor = NV_E21_ORLA, .a = a};
  for (int j = 0; j <= 480; j++) {
    float x = f.rx * sinf(E21_PI * (j / 480.f - .5f));
    float y = passagem(f, x, frente);
    ponto(&b, 1402 + x, y, 4.3f, E21_PINGO, .93f);
    ponto(&b, 1402 + x, y, 16, E21_AURA, .15f);
  }
  enviar(&b);
  float theta = (t - 2.12f) * 4.2f + .2f;
  float dx = f.rx * cosf(theta);
  if ((sinf(theta) > 0) == frente) estrela(1402 + dx, passagem(f, dx, frente), 21, a);
  else estrela(1402 - dx, passagem(f, -dx, frente), 25, a);
  if (!frente) return;
  // Pó iluminado na fronteira das duas silhuetas. A luz se estreita
  // ao cruzar o topo da cabeça e o queixo.
  float meio = 230 * sqrtf(limitar(1 - powf((f.y - 442) / 285, 2)));
  if (meio < 2) return;
  b.cor = NV_E21_FULGOR;
  for (int i = 0; i < 180; i++) {
    float x = meio * (i / 89.5f - 1);
    ponto(&b, 1402 + x, passagem(f, x, 1), 86, E21_AURA, .19f);
  }
  enviar(&b);
  b.cor = NV_E21_ETAPA;
  for (int i = 0; i < 190; i++) {
    float x = meio * (i / 94.5f - 1);
    ponto(&b, 1402 + x, passagem(f, x, 1), 42, E21_AURA, .40f);
  }
  enviar(&b);
  b.cor = NV_E21_FAISCA;
  for (int i = 0; i < 1100; i++) {
    float x = meio * (fracao(amostra(i) + .046f * t) * 2 - 1);
    float op = fracao(amostra(i + 1100) - t * 1.22f);
    float y = passagem(f, x, 1) + 60 * op * (amostra(i + 2200) - .5f);
    ponto(&b, 1402 + x, y, 2.5f + 3.1f * op, E21_PINGO, 1 - .40f * op);
  }
  enviar(&b);
  b.cor = NV_E21_BRANCO;
  for (int i = 0; i < 340; i++) {
    float x = meio * (i / 169.5f - 1);
    ponto(&b, 1402 + x, passagem(f, x, 1), 19, E21_AURA, .95f);
  }
  enviar(&b);
}

static void revelar(const E21Quadro *q, Feixe f, GfxRect antigo, GfxRect novo,
                    float angulo, int expressao, int brilho) {
  // A tesoura respeita a curvatura do feixe. As faixas só são necessárias
  // durante a travessia. Um rosto nunca vira textura do outro.
  int n = !brilho ? 1 : gfx_efeitos_leves() ? 9 : 18;
  // glScissor trunca a largura e a origem separadamente. Determinar os
  // limites em pixels do alvo evita riscas verticais em 720p e telas HiDPI.
  float px = fmaxf(.125f, gfx_px_por_unidade());
  float passo = roundf(696 * px / n), x0 = roundf(1402 * px - n * passo / 2);
  float w = (passo + .01f) / px;
  for (int lado = 0; lado < 2; lado++) {
    if (!lado) gfx_girar(angulo, antigo.x + antigo.w / 2, antigo.y + antigo.h / 2);
    for (int i = 0; i < n; i++) {
      float x = (x0 + i * passo + .01f) / px;
      float y = roundf(passagem(f, x + w / 2 - 1402, 1));
      GfxRecorteAnt r = gfx_recorte_dentro(x, lado ? 0 : y, w, lado ? y : 1080 - y);
      imagem(q, lado ? E21_NOVO : E21_ANTERIOR, lado ? novo : antigo, 1, lado ? expressao : 0);
      gfx_recorte_voltar(r);
    }
    if (!lado) gfx_sem_girar();
  }
}

static void transformacao(const E21Quadro *q, float t) {
  int parado = manual(q);
  // O modo manual tem duas poses estáveis. Nem pulsos, nem relógio implícito.
  if (parado) t = q->etapa ? 5.f : 0;
  float recolhe = curva(8.72f, 9.59f, t);
  float sobe = curva(.55f, 1.55f, t);
  float intensa = curva(.1f, 1.55f, t) * (1 - curva(2.45f, 4.42f, t));
  float a = curva(.11f, .97f, t) * (1 - curva(8.64f, 9.42f, t));
  float dx = 197.5f * recolhe;
  float altura = parado ? 463 : 481 - sobe * 38 + 28 * curva(2.22f, 4.2f, t) + 7 * sinf(t * 1.7f);
  float cx = 1402 + dx, cy = altura + (481.5f - altura) * recolhe;
  float d = 624 + 7 * intensa + 6 * sinf(t * 2.3f);
  d += (475 - d) * recolhe;
  GfxRect novo = {cx - d / 2, cy - d / 2 + 12 * intensa, d, d};
  GfxRect antigo = {1143, cy - 262, 518, 518};
  float inclinacao = -.173f * curva(.58f, 1.47f, t);
  int expressao = q->editado ? 3 : parado ? 0 :
    (t < 2.30f || (t > 5.13f && t < 5.34f) || (t > 8.12f && t < 8.37f)) ? 2 :
    (t < 3.89f || (t > 7.16f && t < 8.88f)) ? 1 : 0;
  luz((GfxRect){904 + dx, 84, 996, 874}, .50f, .50f, 1, 1, NV_E21_HALO, .34f + .31f * intensa);
  luz((GfxRect){858 + dx, 12, 1100, 920}, .50f, .50f, 1, 1, NV_E21_REFLEXO, .27f + .44f * intensa);
  if (!gfx_efeitos_minimos()) {
    luz((GfxRect){480, 0, 1210, 1080}, .44f, .44f, .88f, .95f, NV_E21_PENUMBRA, .75f);
    luz((GfxRect){1030 + dx, 340, 724, 628}, .53f, .5f, 1, .92f, NV_E21_HALO, .28f + .31f * intensa);
  }
  int brilho = !parado && !gfx_efeitos_minimos() && a > .002f && atlas() && !gfx_texto_lote_falhou();
  if (brilho) {
    float fase = t - 2.12f;
    if (!gfx_efeitos_leves()) poeira(t, a);
    orbita(4.13f + .79f * fase, 354, 411, NV_E21_ORBITA_ROSA, a);
    orbita(.42f + .96f * fase, 429, 367, NV_E21_ORBITA_MEL, a);
    orbita(1.43f + .62f * fase, 407, 344, NV_E21_ORBITA_IRIS, a);
  }
  Feixe f = {185 + 309 * (t - .98f), 208 + 117 * sinf(limitar((t - .62f) / 2.9f) * E21_PI),
             .04f - .167f * curva(.96f, 2.07f, t)};
  float forca = curva(.55f, 1.04f, t) * (1 - curva(2.94f, 3.32f, t));
  if (brilho && forca > .002f) anel(f, t, forca * .60f, 0);
  if (!parado && t > .83f && t < 2.94f) {
    revelar(q, f, antigo, novo, inclinacao, expressao, brilho);
    if (!brilho) {
      // Sem atlas, um feixe de três camadas oculta a troca entre os dois recortes.
      const float p[] = {0, .19f, .81f, 1};
      const unsigned c[] = {NV_C_FLOW00_TRANSPARENT, NV_E21_BRANCO, NV_E21_BRANCO, NV_C_FLOW00_TRANSPARENT};
      luz((GfxRect){1062, f.y - 32, 680, 64}, .5f, .5f, 1, 1, NV_E21_ORBITA_MEL, forca);
      luz((GfxRect){1072, f.y - 14, 660, 28}, .5f, .5f, 1, 1, NV_E21_FAISCA, forca);
      gfx_degrade((GfxRect){1072, f.y - 2, 660, 4}, 2, 1, 4, p, c);
    }
  } else if (t <= .83f) {
    if (inclinacao) gfx_girar(inclinacao, 1402, cy);
    imagem(q, E21_ANTERIOR, antigo, 1, 0);
    if (inclinacao) gfx_sem_girar();
  } else {
    float ang = parado ? 0 : .05f * sinf((t - 2.94f) * 2.7f) * (1 - recolhe);
    if (ang) gfx_girar(ang, cx, cy);
    imagem(q, E21_NOVO, novo, 1, expressao);
    if (ang) gfx_sem_girar();
  }
  if (brilho && forca > .002f) anel(f, t, forca, 1);
  if (brilho) confirmar(t, q->etapa);
}
