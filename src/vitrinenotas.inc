// Vitrine, KyrX9 · Lado a lado. As marcas ficam nas posições finais desde
// o primeiro quadro. Os valores das fontes já estão normalizados em 0..100.
static void cbAvNota(char *s, size_t n, int fonte, int v) {
  if (fonte == EX_IMDB || fonte == EX_TMDB) badge_nota_texto(s, n, v);
  else snprintf(s, n, "%d", v);
}

static void cbAvFontes(const int *fontes, float t, float red, float a) {
  static const float logos[] = { 99, 49, 50, 38, 70 };
  int valor[5], n = 0;
  float largura[5], soma = 0, x, vao;
  char s[20];
  for (int i = 0; i < 5; i++) {
    int f = fontes[i], v = extras_nota(f);
    valor[i] = extras_fonte_percentual(f) ? v / 10 : v;
    if (valor[i] <= 0) continue;
    cbAvNota(s, sizeof s, f, valor[i]);
    largura[i] = cbTextoLarg(TXT_CB_44B, s);
    if (f == EX_TOMATOES || f == EX_AUDIENCE) largura[i] += 2 + cbTextoLarg(TXT_CB_32B, "%");
    soma += logos[i] + 14 + largura[i];
    n++;
  }
  if (!n) return;
  vao = n > 1 ? fminf(76, (CB_XD(1800.0f) - CB_XE(780.0f) - soma) / (n-1)) : 0;
  x = CB_XD(1800.0f) - soma - vao*(n-1);
  int ordem = 0;
  for (int i = 0; i < 5; i++) {
    if (valor[i] <= 0) continue;
    int f = fontes[i], pct = f == EX_TOMATOES || f == EX_AUDIENCE;
    float tempo = t - 0.24f - 0.06f*ordem;
    float k = red >= 0 ? 1 : anim_saida(anim_clamp(tempo / 0.72f, 0, 1));
    float op = a * (red >= 0 ? red : anim_clamp(tempo / 0.18f, 0, 1));
    const char *url = extras_caminho_marca(f);
    GLuint tex = url && *url && !tex_falhou(url) ? tex_obter(url) : 0;
    if (ordem++) {
      const float p[4] = {0,0.30f,0.70f,1};
      unsigned c = movfoco_cor(1, 1, 1, 0.34f * op), borda = movfoco_cor(1, 1, 1, 0);
      unsigned cores[4] = { borda, c, c, borda };
      gfx_degrade((GfxRect){x-vao/2,CB_Y(815.0f),1,40},0,0,4,p,cores);
    }
    if (tex) {
      float h = 50, w = h * tex_aspecto(url);
      if (w > logos[i]) { h *= logos[i]/w; w = logos[i]; }
      gfx_tex_aspect_atual = 0;
      gfx_rect((GfxRect){x+(logos[i]-w)/2,CB_Y(835.0f)-h/2,w,h}, tex,GFX_ARTE,0,0,0,0,1,1,1,op);
    }
    x += logos[i] + 14;
    cbAvNota(s, sizeof s, f, (int)(valor[i]*k+0.5f));
    float fim = x + largura[i], dy = 10*(1-k);
    if (pct) {
      fim -= cbTextoLarg(TXT_CB_32B, "%");
      cbTexto(TXT_CB_32B, "%", NV_C_GLASS_FG, fim, CB_Y(818.0f)+dy, op);
      fim -= 2;
    }
    cbTexto(TXT_CB_44B, s, NV_C_GLASS_FG, fim-cbTextoLarg(TXT_CB_44B,s),CB_Y(808.0f)+dy,op);
    x += largura[i] + vao;
  }
}

// Reservar o mesmo espaço nos dois lados, mesmo com rótulos traduzidos.
static void cbAvComparar(int cr, int pu, float a) {
  if ((!cr && !pu) || cbAvBarra <= 0.001f) return;
  const char *rot[2] = { i18n("Crítica"), i18n("Público") };
  const int nota[2] = {cr,pu};
  char val[2][12];
  float w[2], num[2], espaco = 188, k = anim_clamp(cbAvBarra,0,1);
  a *= fminf(1,1.4f*k);
  for (int i=0; i<2; i++) {
    if (nota[i]) snprintf(val[i],sizeof val[i],"%d",nota[i]);
    else snprintf(val[i],sizeof val[i],"–");
    w[i]=cbTextoLarg(TXT_CB_24M,rot[i]);
    num[i]=cbTextoLarg(TXT_CB_38B,val[i]);
    espaco=fmaxf(espaco,34+20+w[i]+num[i]);
  }
  // As duas barras vao da coluna (780) a margem direita, com o fiel no meio.
  const float esq = CB_XE(780.0f), dir = CB_XD(1800.0f), meio = (esq+dir)/2;
  float metade = fmaxf(1,meio-esq-28-espaco);
  for (int i=0; i<2; i++) {
    float x = i ? dir-espaco : esq+espaco-num[i];
    float tx = i ? (x+num[i]+dir-34-w[i])/2 : (esq+34+x-w[i])/2;
    cbIcone(i?"icons8-user-group-man-man":"icons8-news",i?dir-34:esq,CB_Y(904.0f),34,NV_C_GLASS_FG_88,a);
    cbTexto(TXT_CB_24M,rot[i],NV_C_GLASS_FG_88,tx,CB_Y(906.0f),a);
    cbTexto(TXT_CB_38B,val[i],NV_C_GLASS_FG,x,CB_Y(898.0f),a);
    GfxRect r={i?meio+8:meio-8-metade,CB_Y(914.5f),metade,13};
    gfx_cor(r,0.5f,1,1,1,0.21f*a);
    r.w *= k*anim_clamp(nota[i]/100.0f,0,1);
    if (r.w <= 0.01f) continue;
    if (!i) r.x = meio-8-r.w;
    const float p[2]={0,1};
    unsigned cor[2]={movfoco_cor(1,1,1,a),movfoco_cor(0.88f,0.875f,0.875f,a)};
    gfx_degrade(r,0.5f,0,2,p,cor);
  }
  gfx_cor((GfxRect){meio-2,CB_Y(906.0f),4,30},2.0f/30,1,1,1,0.63f*a);
}
