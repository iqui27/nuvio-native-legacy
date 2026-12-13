#include "gfx.h"
#include "logotitulo.h"
// DUBLE do tex_cache para tests/home.sh, que linka home.c sem SDL nem GL.
//
// arte_hero_do_item (home.c) pergunta ao cache se o still do episodio falhou
// e qual a largura dele. Em 226af57 o link passava sem isto: o -dead_strip
// levava o ramo de tela cheia embora. Com a escolha de fonte indo para
// artehero_url_destaque (22/09), `-Wl,-why_live,_arte_hero_do_item` mostra a
// funcao viva por arte_por_identidade <- main, e o link quebrava em
// _tex_falhou/_tex_largura_fonte antes de o teste rodar um caso — o que
// escondia a falha deliberada dele (nFileiras == 17). "Nada falhou, largura
// desconhecida" e o estado de um cache que ainda nao viu a url.
__attribute__((weak)) int tex_falhou(const char *caminho) { (void)caminho; return 0; }
__attribute__((weak)) int tex_largura_fonte(const char *caminho) { (void)caminho; return 0; }

// m6SobeFim() (home.c) mede o aviso de fim com m6_aviso_altura(), que chama
// txt_linha no caminho de layout. Sem fonte carregada a linha tem h == 0 e a
// conta cai no piso nominal M6_AVISO_H, o mesmo valor de antes da medida.
#include "text.h"
__attribute__((weak)) TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b; (void)a;
  return (TxtLinha){0};
}
// As guardas de margem segura do M6 perguntam onde a linha termina na tela.
// Sem GL nao ha grade de drawable: o canto fica onde o layout o pos.
__attribute__((weak)) float txt_base_desenhada(TxtLinha l, float y) { return y + (float)l.h; }
__attribute__((weak)) void gfx_sombra_caixa_sob(GfxRect card, float raioPx, float dx, float dy, float blur,
                                                unsigned cor, float alfaCartao) {
  (void)card; (void)raioPx; (void)dx; (void)dy; (void)blur; (void)cor; (void)alfaCartao;
}

// Chave e passada unica A3 do hero M6: sem gfx.c, cai no caminho padrao.
__attribute__((weak)) int gfx_opt_a3_ativo(void) { return 0; }
__attribute__((weak)) int gfx_recorte_home;
__attribute__((weak)) int gfx_sombra_larga;
__attribute__((weak)) float gfx_px_por_unidade(void) { return 1.0f; }
__attribute__((weak)) int logotitulo_desenhar(const CatItem *item, const char *nome, TxtEstilo estilo,
                                             float x, float y, float maxW, float maxH,
                                             float largTexto, float alfa) {
  (void)item; (void)nome; (void)estilo; (void)x; (void)y;
  (void)maxW; (void)maxH; (void)largTexto; (void)alfa;
  return 0;
}
__attribute__((weak)) unsigned long long gfx_modos_desligados;
__attribute__((weak)) int gfx_transformado(void) { return 0; }
__attribute__((weak)) void gfx_furo_definir(const GfxRect *furo) { (void)furo; }
__attribute__((weak)) void gfx_furo_limpar(void) {}
__attribute__((weak)) int gfx_cartao_m6(GfxRect area, GfxArteM6 arte, float raio, float inicio,
                                        float alturaArte, float alturaVeu, float logoY, float logoH) {
  (void)area; (void)arte; (void)raio; (void)inicio; (void)alturaArte; (void)alturaVeu;
  (void)logoY; (void)logoH;
  return 0;
}
__attribute__((weak)) int gfx_luz_m6(GfxRect area, GfxArteM6 atual, GfxArteM6 anterior,
                                     GfxArteM6 hero, float topo, const GfxRect *furos, int nFuros) {
  (void)furos; (void)nFuros;
  (void)area; (void)atual; (void)anterior; (void)hero; (void)topo;
  return 0;
}
__attribute__((weak)) int gfx_hero_m6(GfxRect r, GLuint tex, float texAsp, unsigned bgCor) {
  (void)r; (void)tex; (void)texAsp; (void)bgCor;
  return 0;
}
