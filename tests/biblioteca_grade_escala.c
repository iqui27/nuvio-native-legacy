// Library grid must fill the usable width at every text scale and UI size, and
// the source badge must sit on the right edge. Includes the .c to read static layout helpers.
#include "../src/biblioteca.c"
#include <assert.h>

int main(void) {
  static const float TXT[] = { 0.9f, 1.0f, 1.1f, 1.2f, 1.3f };
  static const float UI[] = { 0.8f, 0.85f, 0.9f, 1.0f, 1.15f, 1.2f, 1.3f, 1.5f };
  int fails = 0;
  dados_iniciar(getenv("NUVIO_DADOS"));
  for (int t = 0; t < 5; t++)
    for (int u = 0; u < 8; u++) {
      float txt = TXT[t], realW = 1920.0f;
      gfx_escala_txt_definir(txt); gfx_escala_ui_definir(UI[u]);
      { TXT_INI();
        float cam = bibCam();   // a tela tem piso de 1:1 (85% nao encolhe)
        int n = colunasCartaz();
        float ultimo = bibX() + (n - 1) * passoColuna() + BIB_CARD_W;   // right edge of last poster
        float vazio = bibDireita() - ultimo;
        float margemReal = realW - bibDireita() * cam;                  // right margin in real px
        float margemEsq = bibX() * cam;
        { float previousScale = gfx_escala(); gfx_escala_sair(bibHS());
          float selo = hdrDir() * gfx_escala();                         // badge right edge, real px
          // Pranchas do fluxo 06 (22/12): sete colunas a partir de x=120 em
          // toda escala; selo e grade terminam em 1800, e so a linha da tabela
          // (e o realce dela) passa 16 px, ate 1816.
          // A 90% (31/12) o cartaz tambem diminui e cabe a oitava coluna.
          int ok = n == (txt < 1.0f ? 8 : 7) && fabsf(margemEsq - 120.0f) < 0.5f
                   && vazio >= 16.0f / cam - 0.5f && vazio < BIB_CARD_GAP
                   && fabsf(selo - 1800.0f) < 0.5f
                   && fabsf(margemReal - NV_LEGACY_CONTENT_RIGHT) < 0.5f;
          printf("txt=%.2f ui=%.2f cols=%d vazio=%.1f selo=%.1f dir=%.1f margem=%.1f/%.1f %s\n",
                 txt, UI[u], n, vazio, selo, bibDireita() * cam, margemEsq, margemReal, ok ? "ok" : "FAIL");
          fails += !ok;
          gfx_escala_sair(previousScale); }
        TXT_FIM(); }
    }
  if (fails) { printf("FAIL: %d combos\n", fails); return 1; }
  // A folga do recorte do foco: inteira em repouso, some com a fileira que sobe.
  assert(bibFolgaTopo(57.0f, 0.0f) == 57.0f && bibFolgaTopo(57.0f, -300.0f) == 57.0f);
  assert(bibFolgaTopo(57.0f, 20.0f) == 37.0f && bibFolgaTopo(57.0f, 152.0f) == 0.0f);
  printf("biblioteca_grade_escala: PASS\n");
  return 0;
}
