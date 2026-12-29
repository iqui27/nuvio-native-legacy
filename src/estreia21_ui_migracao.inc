// D00.3. O mesmo tempo governa a revelação do rosto, as oito
// confirmações e o avanço. Nenhum deles lê o relógio da TV.
#include "estreia21_ui_luz.inc"

static void etapa(const E21Quadro *q, int i, float t) {
  const E21Linha *l = &q->linhas[i];
  int parado = manual(q), feito = i < q->etapa, ativo = i == q->etapa;
  float dt = t - .001f * e21_instante(i), vida = t - .001f * e21_instante(i - 1);
  float chegou = parado ? feito : feito ? curva(-.024f, .136f, dt) : 0;
  float inicia = parado ? feito || ativo : curva(-.066f, .183f, vida);
  float pulso = parado ? 0 : curva(-.15f, .018f, dt) * (1 - curva(.018f, .51f, dt));
  float realce = parado ? ativo : inicia * (1 - curva(.01f, .38f, dt));
  float a = parado ? 1 : curva(.03f + .052f * i, .49f + .052f * i, t);
  if (a < .002f) return;
  float u = limitar(dt / .34f);
  float salto = parado ? 0 : sinf(E21_PI * u) * (1 - u);
  float mostrar = parado ? ativo || feito : i ? curva(-.372f, .025f, dt) : curva(.27f, .82f, t);
  float y = 365 + 65 * i + (1 - a) * 14;
  unsigned cor = ativo ? NV_E21_ETAPA : feito ? NV_E21_PRONTO : NV_E21_PENDENTE;
  if (realce + pulso > .002f) {
    static const float p[] = {0, .38f, .83f, 1};
    unsigned c[] = NV_E21_LAVAGEM;
    for (int j = 0; j < 4; j++) c[j] = alfa(c[j], a * (.95f * realce + .18f * pulso));
    gfx_degrade((GfxRect){108, y - 31, 762, 62}, 19, 1, 4, p, c);
  }
  icone(l->icone, 143, y, 28 * (1 + .10f * pulso + .05f * realce), cor, a);
  texto(l->rotulo, TXT_VOD_26S, 1, 178 + 4 * realce, y, 345, ESQ, cor, a);
  float desloca = (1 - mostrar) * (i ? 36 : 12) - salto * 5;
  float zoom = .875f + .125f * mostrar + .045f * salto;
  texto(l->valor, TXT_VOD_25M, .96f * zoom, 534 + desloca, y, 242, DIR,
        ativo ? NV_E21_ETAPA : NV_E21_VALOR, a * mostrar);
  chapa((GfxRect){821, y - 4, 8, 8}, 4, NV_E21_PONTO, (1 - inicia) * .72f * a);
  if (inicia > 0 && chegou < 1)
    estado(E21_AGUARDA, 825, y, 26, NV_E21_ETAPA, parado ? .12f : fmodf(t * 313 / 360, 1),
           inicia * (1 - chegou) * a);
  if (feito && chegou > 0) {
    if (!gfx_efeitos_leves() && pulso > .002f)
      luz((GfxRect){797, y - 28, 56, 56}, .5f, .5f, 1, 1, NV_E21_PULSO, pulso * chegou);
    int e = l->estado == E21_NORMAL ? E21_NEUTRO : l->estado;
    estado(e, 825, y, 28 * (.5f + .5f * chegou + .39f * salto), tintaEstado(e), .25f, a * chegou);
  }
  if (i + 1 < q->nLinhas) chapa((GfxRect){178, y + 30, 660, 1}, 0, NV_E21_DIVISAO_ETAPA, a);
}

static void migracao(const E21Quadro *q) {
  float t = tempo(q);
  transformacao(q, t);
  for (int i = 0; i < q->nLinhas && i < 8; i++) etapa(q, i, t);
  int n = q->nLinhas > 0 && q->nLinhas <= 8 ? q->nLinhas : 8;
  int feitos = q->etapa < 0 ? 0 : q->etapa < n ? q->etapa : n;
  float fracao = (float)feitos / n;
  if (!manual(q) && feitos < n) {
    float a = e21_instante(feitos - 1), b = e21_instante(feitos);
    float r = limitar((t * 1000 - a) / (b - a));
    fracao += (.63f * r + .37f * curva(0, 1, r)) / n;
  }
  GfxRect barra = {128, 879, fmaxf(6, 713 * fracao), 6};
  const float p[] = {0, .66f, 1};
  const unsigned c[] = NV_E21_BARRA;
  chapa((GfxRect){128, 879, 713, 6}, 3, NV_E21_TRILHA, 1);
  if (!manual(q) && !gfx_efeitos_leves())
    gfx_sombra_caixa(barra, 3, 0, 0, 5 + 6 * sinf(fracao * E21_PI), NV_E21_BARRA_LUZ);
  gfx_degrade(barra, 3, 1, 3, p, c);
  char contagem[64];
  snprintf(contagem, sizeof contagem, i18n("%d de %d"), feitos + (!manual(q) && feitos < n), n);
  // Sem botões, o contador acompanha a barra.
  texto(contagem, TXT_VOD_23M, 1, 706, manual(q) ? 958 : 918, 136, DIR, NV_E21_APOIO, 1);
}
