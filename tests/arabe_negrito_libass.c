/* #637 — o ajuste de negrito vale para o arabe como para o latim, no fluxo
 * real: plainass_document -> ass_carregar -> ass_plain_style_locked (o mesmo
 * estilo que player.c monta de legEstilo.negrito). Prova a diferenca
 * ligada/desligada em legenda simples e authored, o estilo explicito do cue
 * e do autor inclusive em linha mista, comparando pixels COM stride e
 * recusando imagem vazia. */
#define main previous_area_main
#include "ass_area.c"
#undef main
#include "../src/assrender.c"
#include <assert.h>
int perftv_enabled, perftv_uploads;
/* Stubs de bancada: os caminhos que os usam (desenhar/guarda de memoria) nao
 * sao exercitados — o teste renderiza direto no libass. */
long memlog_livre_mb(void) { return 9999; }
long memlog_total_mb(void) { return 9999; }
int gfx_grupo_comecar(GfxGrupo *g, GfxRect caixa, float alpha) { (void)g; (void)caixa; (void)alpha; return 0; }
void gfx_grupo_terminar(GfxGrupo *g, float alpha) { (void)g; (void)alpha; }

static int falhas;
#define CHECK(c) do { if (!(c)) { fprintf(stderr, "FALHOU %d: %s\n", __LINE__, #c); falhas++; } } while (0)

/* Soma da tinta dos bitmaps respeitando o stride; 0 = imagem vazia. */
static unsigned long tinta(ASS_Image *im) {
  unsigned long ink = 0;
  for (; im; im = im->next)
    if (im->type == IMAGE_TYPE_CHARACTER)
      for (int y = 0; y < im->h; y++)
        for (int x = 0; x < im->w; x++) ink += im->bitmap[y * im->stride + x];
  return ink;
}

static unsigned long render_tinta(long ms) {
  return tinta(ass_render_frame(assRenderer, assTrack, ms, NULL));
}

/* FNV-1a dos pixels (posicao e alpha), linha a linha COM o stride — dois
 * renders so passam por iguais se cada bitmap casar. */
static unsigned long hash_pixels(ASS_Image *im) {
  unsigned long h = 1469598103934665603ul;
  for (; im; im = im->next) {
    if (im->type != IMAGE_TYPE_CHARACTER) continue;
    for (int y = 0; y < im->h; y++)
      for (int x = 0; x < im->w; x++) {
        h = (h ^ im->bitmap[y * im->stride + x]) * 1099511628211ul;
        h = (h ^ (unsigned long)(im->dst_x + x) ^ ((unsigned long)(im->dst_y + y) << 16)) * 1099511628211ul;
      }
  }
  return h;
}

typedef struct { unsigned long tinta, hash; } Render;
static Render render_medir(long ms) {
  ASS_Image *im = ass_render_frame(assRenderer, assTrack, ms, NULL);
  Render r = { tinta(im), hash_pixels(im) };
  return r;
}

static void subir_renderer(void) {
  if (assRenderer) ass_renderer_done(assRenderer);
  assRenderer = ass_renderer_init(assLib); assert(assRenderer);
  ass_set_frame_size(assRenderer, 1920, 1080);
  ass_set_fonts(assRenderer, NULL, "Noto Naskh Arabic", ASS_FONTPROVIDER_NONE, NULL, 1);
}

static void carregar(const char *doc, int plain) {
  if (assTrack) { ass_authored_styles_free(); ass_free_track(assTrack); assTrack = NULL; }
  subir_renderer();
  assUsaSistema = 1;
  plainAplValido = 0;
  assert(ass_carregar(doc, strlen(doc), 0, 0, plain));
}

static Render com_negrito(int bold) {
  PlainAssStyle p = {0};
  snprintf(p.font, sizeof p.font, "Noto Naskh Arabic");
  p.size = 48; p.rgb = 0xffffff; p.overrides = PLAIN_ASS_BOLD; p.bold = bold;
  ass_plain_style_locked(&p);
  return render_medir(1500);
}

/* O par ligada/desligada da configuracao: imagens nao vazias, pixels
 * diferentes e traco mais grosso com ela ligada. */
static void checa_ligada_desligada(const char *rotulo, Render off, Render on) {
  fprintf(stderr, "%s: off tinta=%lu hash=%lx | on tinta=%lu hash=%lx\n",
          rotulo, off.tinta, off.hash, on.tinta, on.hash);
  CHECK(off.tinta > 0 && on.tinta > 0);  /* recusa imagem vazia */
  CHECK(off.hash != on.hash);            /* a configuracao muda pixels */
  CHECK(on.tinta > off.tinta);           /* ligada e mais grossa */
}

static void carregar_fonte(const char *nome) {
  size_t n; char caminho[256];
  snprintf(caminho, sizeof caminho, "deploy/app/fonts/%s", nome);
  char *font = ler(caminho, &n); assert(font);
  ass_add_font(assLib, nome, font, n); free(font);
}

int main(void) {
  assWorkerCriado = 1;
  assLib = ass_library_init(); assert(assLib);
  carregar_fonte("NotoNaskhArabic-Regular.ttf");
  carregar_fonte("NotoNaskhArabic-Bold.ttf");
  subir_renderer();

  static const char *AR = "مرحبا بالعالم";
  static const char *MISTO = "abc مرحبا def";
  Render off, on, exp, expM;

  /* 1. LEGENDA SIMPLES: a configuracao faz diferenca no arabe puro. */
  { LegendaCue cue = {0}; cue.inicio = 1; cue.fim = 3; snprintf(cue.texto, sizeof cue.texto, "%s", AR);
    char *doc = plainass_document(&cue, 1); assert(doc);
    CHECK(!strstr(doc, "\\b1"));   /* nada forcado no documento */
    carregar(doc, 1); free(doc);
    off = com_negrito(0); on = com_negrito(1);
    checa_ligada_desligada("simples arabe", off, on); }

  /* 2. LEGENDA SIMPLES, LINHA MISTA: latim e arabe seguem o mesmo ajuste. */
  { LegendaCue cue = {0}; cue.inicio = 1; cue.fim = 3; snprintf(cue.texto, sizeof cue.texto, "%s", MISTO);
    char *doc = plainass_document(&cue, 1); assert(doc);
    carregar(doc, 1); free(doc);
    off = com_negrito(0); on = com_negrito(1);
    fprintf(stderr, "simples mista: off tinta=%lu hash=%lx | on tinta=%lu hash=%lx\n",
            off.tinta, off.hash, on.tinta, on.hash);
    CHECK(off.tinta > 0 && on.tinta > 0);
    CHECK(off.hash != on.hash); }
  /* …e a mista inteira segue o ajuste exatamente como seguiria o explicito:
   * cue com <b> e ajuste ligado produzem os mesmos pixels. */
  { LegendaCue cue = {0}; cue.inicio = 1; cue.fim = 3; cue.negrito = 1; snprintf(cue.texto, sizeof cue.texto, "%s", MISTO);
    char *doc = plainass_document(&cue, 1); assert(doc);
    carregar(doc, 1); free(doc);
    expM = com_negrito(0); }
  { LegendaCue cue = {0}; cue.inicio = 1; cue.fim = 3; snprintf(cue.texto, sizeof cue.texto, "%s", MISTO);
    char *doc = plainass_document(&cue, 1); assert(doc);
    carregar(doc, 1); free(doc);
    Render onM = com_negrito(1);
    fprintf(stderr, "mista explicito hash=%lx x ajuste-on hash=%lx\n", expM.hash, onM.hash);
    CHECK(expM.hash == onM.hash); }

  /* 3. EXPLICITO DO CUE (<b> do SRT) vale mesmo com o ajuste desligado, e
   * renderiza os mesmos pixels do ajuste ligado (a mesma face Bold real). */
  { LegendaCue cue = {0}; cue.inicio = 1; cue.fim = 3; cue.negrito = 1; snprintf(cue.texto, sizeof cue.texto, "%s", AR);
    char *doc = plainass_document(&cue, 1); assert(doc);
    CHECK(strstr(doc, ",,{\\b1}"));
    carregar(doc, 1); free(doc);
    exp = com_negrito(0);
    CHECK(exp.tinta > 0); }
  { LegendaCue cue = {0}; cue.inicio = 1; cue.fim = 3; snprintf(cue.texto, sizeof cue.texto, "%s", AR);
    char *doc = plainass_document(&cue, 1); assert(doc);
    carregar(doc, 1); free(doc);
    on = com_negrito(1); off = com_negrito(0);
    fprintf(stderr, "explicito hash=%lx x ajuste-on hash=%lx\n", exp.hash, on.hash);
    CHECK(exp.hash == on.hash);   /* bit a bit a mesma face Bold real */
    CHECK(exp.hash != off.hash);  /* e difere do desligado */
    CHECK(exp.tinta > off.tinta); }

  /* 4. AUTHORED ASS: o ajuste (via estilo) tambem faz diferenca no arabe. */
  static const char AUTHORED[] =
    "[Script Info]\nScriptType: v4.00+\nPlayResX: 1920\nPlayResY: 1080\n"
    "[V4+ Styles]\n"
    "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding\n"
    "Style: Default,Noto Naskh Arabic,48,&H00FFFFFF,&H00FFFFFF,&H00000000,&H00000000,0,0,0,0,100,100,0,0,1,2,0,2,130,130,80,-1\n"
    "[Events]\nFormat: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n"
    "Dialogue: 0,0:00:01.00,0:00:03.00,Default,,0,0,0,,%s\n";
  { char doc[2048]; snprintf(doc, sizeof doc, AUTHORED, AR);
    carregar(doc, 0);
    off = com_negrito(0); on = com_negrito(1);
    checa_ligada_desligada("authored arabe", off, on); }

  /* 5. AUTHORED, EXPLICITO DO AUTOR: \b1 no texto vence o ajuste desligado —
   * os pixels sao os do negrito mesmo com ela off. */
  { char doc[2048], linha[256];
    snprintf(linha, sizeof linha, "{\\b1}%s", AR);
    snprintf(doc, sizeof doc, AUTHORED, linha);
    carregar(doc, 0);
    exp = com_negrito(0);
    CHECK(exp.tinta > 0); }
  { char doc[2048]; snprintf(doc, sizeof doc, AUTHORED, AR);
    carregar(doc, 0);
    Render semNada = com_negrito(0);
    fprintf(stderr, "authored explicito hash=%lx x sem-negrito hash=%lx\n", exp.hash, semNada.hash);
    CHECK(semNada.tinta > 0);
    CHECK(exp.hash != semNada.hash);
    CHECK(exp.tinta > semNada.tinta); }

  fprintf(stderr, falhas ? "FALHOU\n" : "arabe_negrito_libass: ok\n");
  return falhas != 0;
}
