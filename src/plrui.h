// PECAS DO PLAYER NO GLASS UI (mockup aprovado em 03/10, player-mockup.html).
//
// O player tinha tres folhas com tres desenhos, tres barras de progresso, duas
// formulas de acento e dois sistemas de veu (inventario do mockup, secao 10).
// Estas pecas sao as UNICAS que as telas do player usam para o material da
// ilha, o foco, as dicas de tecla, o kicker, o segmentado, a barra e os veus —
// uma conta so para cada coisa, nos dois materiais (ajustes_vidro()).
#ifndef NV_PLRUI_H
#define NV_PLRUI_H
#include "gfx.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <stddef.h>

// MATERIAL DA ILHA. Vidro: rgba(14,15,18,.80) + luz larga no canto de cima;
// solido: #15161A opaco. Sombra curta (GFX_SOMBRA) nos dois, nunca contorno.
// `raioPx` em pixels; `modal` = 1 deixa o miolo um degrau mais denso (.86),
// como a ilha que vira modal.
void plrui_material(GfxRect r, float raioPx, int modal, float a);
// Rest surface inside a page (chips, strips, small pills): glass draws the
// same flat veil as the Detail source chips, never the glass rim.
void plrui_material_plano(GfxRect r, float raioPx, float a);
// Same material; semSombra = 1 drops the drop shadow (Sources sheet).
void plrui_material_s(GfxRect r, float raioPx, int modal, float a, int semSombra);
// The title-page card material (shared glass, GFX_VIDRO_DENS): what the
// "..." more menu draws, so it matches cast / trailers / comments cards.
void plrui_cartao(GfxRect r, float raioPx, float a);
// Superficie de FOCO de uma linha/celula: vidro branco 12%, solido #2B2D34
// (com o filete claro de cima e a sombra do mockup).
void plrui_linha_foco(GfxRect r, float raioPx, float a);
// Superficie clara de cima para baixo, ja no fator de HDR (gfx_degrade nao passa por ele).
void plrui_superficie(GfxRect r, float raioPx, float c0, float a0, float c1, float a1);
// FOCO NA TV, sem contorno (24/12/2026). Claro: branco suave, texto escuro (PLRUI_TINTA_CLARO).
// Cinza: neutro e opaco, texto claro; nada do item parado aparece por baixo.
#define PLRUI_TINTA_CLARO 11
// Amostra de cor: sai com a cor exata, sem o esmaecer das pecas do OSD.
void plrui_amostra(GfxRect r, float raioPx, unsigned rgb, float a);
void plrui_foco_claro(GfxRect r, float raioPx, float a);
void plrui_foco_cinza(GfxRect r, float raioPx, float a);
// O foco de LISTA no estilo escolhido. Quem usa abre PLRUI_SOBRE_FOCO(sel) antes de montar o
// texto da linha e chama plrui_foco_lista antes de desenha-la; vale ate o fim do bloco.
// Claro: a linha acende e tudo o que vem depois troca de tinta.
// Discreto: nada muda de cor. A linha inteira cresce (texto, icone e foto juntos), o texto fica
// branco e as outras linhas apagam um pouco.
void plrui_foco_lista(GfxRect r, float raioPx, float a);
void plrui_foco_lista_f(GfxRect r, float raioPx, float a, float f);   // com a mola de quem chama
// O mesmo crescimento para um cartao. f = 0..1; devolve ao normal com gfx_sem_transformar().
void plrui_cresce(GfxRect r, float f);
#define PLRUI_APAGADO 0.70f   // as linhas sem foco, no Discreto
typedef struct { int tinta; float opac; } PlruiSobre;
PlruiSobre plrui_sobre_ini(int on);
void plrui_sobre_fim(PlruiSobre *ant);
#define PLRUI_SOBRE_FOCO(on) PlruiSobre plruiSobre_ __attribute__((cleanup(plrui_sobre_fim), unused)) = plrui_sobre_ini(on)
int  plrui_tinta_video(void);   // a tinta do botao em foco direto sobre o video: sempre Claro
// A mesma linha com o aro branco de 2 px das folhas do player.
void plrui_linha_foco_aro(GfxRect r, float raioPx, float a);
// FOCO DE BOTAO: pilula cheia no acento com a luz colorida por baixo (o
// box-shadow 0 8 28 acento 35% do mockup), nos dois materiais.
void plrui_pilula_foco(GfxRect r, float a);
// Video variant: live frame keeps shining through the focused accent pill.
void plrui_pilula_foco_video(GfxRect r, float a);
// Island over live video (post-play / error cards): the shared material where
// glass exists; glass off keeps the opacity-adjustable tint, never #15161A.
void plrui_material_video(GfxRect r, float raioPx, float a);
// Botao em repouso dentro de uma ilha: branco 8% (solido #24262C).
void plrui_botao_repouso(GfxRect r, float a);
// Video variant: glass off keeps the live frame visible through the fill.
void plrui_botao_repouso_video(GfxRect r, float a);
// OSD disc: shared glass at 52%; glass off uses an opacity-dependent tint.
void plrui_disco_osd(GfxRect r, float a);

// Botao de ilha (.btn do mockup: 60 de altura, 21/600, icone 22): devolve a
// largura. `foco` 0..1 (mola). Desenha em (x, y).
float plrui_botao_largura(const char *rotulo, const char *icone);
float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a);
float plrui_botao_video(float x, float y, const char *rotulo, const char *icone, float foco, float a);

// Kicker: 15/700 em caixa alta espacada, `cinza` 0..255 (115 = .45, 158 = .62).
// Devolve a largura. x < 0 so mede.
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a);

// DICAS DE TECLA (kbd + rotulo), lado a lado com vao de 22. `teclas` e
// `rotulos` ja traduzidos pelo chamador? Nao: os dois passam por i18n aqui.
// `alinhaDir` = 1 faz x ser a borda DIREITA. Devolve a largura total.
// x < 0 measures only, using the same translated text and spacing.
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float x, float yc, int alinhaDir, float a);
float plrui_dicas_video(const char *const *teclas, const char *const *rotulos, int n,
                        float x, float yc, int alinhaDir, float a);

// SEGMENTADO (.seg): shared frosted sheet track (solid #1D1E23), item
// selecionado 14% (solido #34363E); `ed` = selecionado E em foco (cheio no
// acento). `contagem[i]` < 0 = sem numero. Devolve a largura. x < 0 so mede.
// `sel` e `ed` aceitam FRACOES: quem chama anima com mola e a pilula de foco
// desliza entre os chips (sel) e esmaece ao entrar/sair do segmentado (ed).
float plrui_seg(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                float x, float y, float a);
// The same, stretched to `largura` when narrower (chips widened evenly, text
// centered); wider than that it draws as plrui_seg.
float plrui_seg_largura(const char *const *rotulos, const int *contagem, int n, float sel, float ed,
                        float x, float y, float a, float largura);
// plrui_seg with the chosen item apart from the focus pill (`escolhido`, -1 =
// same as `sel`) and `leve` = rimless track for the 2.1 mock surfaces.
float plrui_seg_ex(const char *const *rotulos, const int *contagem, int n, int escolhido,
                   float sel, float ed, float x, float y, float a, int leve);
// Same, with text counts ("3/4"); NULL or "" = no count.
float plrui_seg_txt(const char *const *rotulos, const char *const *contagem, int n, float sel,
                    float ed, float x, float y, float a);

// A BARRA DE PROGRESSO, a mesma em todo lugar (OSD, pausa, ao vivo, trailer):
// trilho branco 20% com cantos redondos, o buffer a 30%, o andado no acento.
// `foco` engorda 6 -> 10 e poe a cabeca branca. `caps` sao os cortes da
// abertura/creditos (fracoes), `nCaps` quantos.
// Riscos finos de capitulo sobre o trilho (feat/mkv-chapter-segments): mais
// discretos que as marcas de abertura/creditos de plrui_barra.
void plrui_barra_capitulos(float x, float y, float w, int foco, const float *ticks, int n, float a);
void plrui_barra_marcas(float x, float y, float w, int foco, const float *marcas, int n, float a);
void plrui_barra(float x, float y, float w, float frac, float buf, int foco,
                 const float *caps, int nCaps, float a);

// A camada de leitura das folhas do player no Vidro (DxJ6l): $glass-island a 58 %
// e a luz do canto, por cima do desfoque. No Solido e nos efeitos leves, nada.
void plrui_folha_leitura(GfxRect r, float raioPx, float a);
void plrui_folha_tampa(float a);   // antes do vidro da folha; o par de plrui_folha_leitura

// TRILHO FINO (4 px, .trilho): carregando, Seekr carregando, lembrete.
// `cr/cg/cb` < 0 = acento.
void plrui_trilho(GfxRect r, float frac, float cr, float cg, float cb, float a);

// Anel de 12 pontos do carregamento, centrado em (cx, cy), diametro `d`.
// `cinza` = 1 pinta em branco 70% (o Seekr esperando), senao no acento.
void plrui_anel_solto(float cx, float cy, float d, Uint32 agora, float a);
// M11b: anel continuo de 56 px do rebuffer (arco branco, sombra 8 px a 35 %).
void plrui_anel_rebuffer(float cx, float cy, Uint32 agora, float a);
void plrui_anel(float cx, float cy, float d, int cinza, Uint32 agora, float a);

// O ponto que respira (atividade): 10 px no acento com o halo de 6 a 22%.
void plrui_respira(float cx, float cy, float d, Uint32 agora, float a);
void plrui_respira_cor(float cx, float cy, float d, Uint32 agora, float a, unsigned tok);

// Separador vertical da pilula (1 x 22, branco 18%).
void plrui_sep(float x, float yc, float a);

// Alfa do texto de APOIO (o que nao e branco cheio) sobre o vidro. Em HDR a interface toda baixa
// por gfx_hdr_ui e o apoio de 66% caia de 5,0:1 para 3,6:1. Aqui ele sobe o que o HDR desceu, e le
// perto do SDR; acima de uns 76% satura em 100%. O texto principal nao muda e em SDR nada muda. NUVIO_OPT_OFF=apoiohdr desliga.
float plrui_apoio(float al);
// Mancha escura e macia atras de uma linha de texto que cai direto no video, sem vidro. Some em
// cena escura. DESLIGADA ate o dono escolher: so desenha com NUVIO_OPT_ON=sombratexto.
void plrui_sombra_texto(float x, float y, float w, float h, float a);

// Tempo "1:12:40" / "32:28" (sem hora quando menor que uma hora).
void plrui_tempo(char *b, size_t n, double seg);

// Troca o ponto decimal pela virgula nas linguas que escrevem com virgula
// (idioma_ponto_decimal): "18.2 GB" -> "18,2 GB", "+0.25 s" -> "+0,25 s".
void plrui_decimal(char *s);

// Tira separadores " · " soltos nas pontas (e espacos), e junta os
// repetidos: um campo vazio no meio de "a · b · c" nunca deixa "a ·" ou
// "· b". Edita no lugar.
void plrui_limpar_sep(char *s);

// Tinta do texto sobre a pilula de foco (0..255).
int plrui_tinta(void);
// A tinta vira enquanto a placa ainda esta a meio tom: com os dois no mesmo
// passo, texto e placa cruzam no mesmo cinza e a palavra some por dois quadros.
static inline float plrui_tinta_f(float f) {
  return f <= 0.38f ? 0.0f : f >= 0.58f ? 1.0f : (f - 0.38f) * 5.0f;
}

#endif
