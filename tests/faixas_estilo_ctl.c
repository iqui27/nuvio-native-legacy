// ESTILO TAB CONTROLS (owner, 11/10): OK on Tamanho/Opacidade/Posicao/Atraso opens
// a slider under the item, Cor opens the swatch palette, Fonte opens the font
// list; Back closes the control before the panel; the panel never changes height.
#include "../src/faixas.c"
#include <assert.h>
static VideoFaixa emb[1];
static int nEmb;
int video_n_legenda(void) { return nEmb; }
const VideoFaixa *video_legenda(int i) { return i >= 0 && i < nEmb ? &emb[i] : NULL; }
int video_legenda_atual(void) { return nEmb > 0 ? 0 : -1; }
void legendasui_id_addon(const Legenda *l, char out[24]) { (void)l; out[0] = 0; }
int mkvass_estado(void) { return 0; }
int video_n_audio(void) { return 1; }
int mkvass_varredura(void) { return 0; }
int addons_n_legendas(void) { return 0; }
const Legenda *addons_legenda(int i) { (void)i; return NULL; }
int audioext_tocando(void) { return 0; }
int audioext_carregando(void) { return 0; }
const char *player_id_canal(void) { return ""; }
const char *i18n(const char *s) { return s; }
static VideoLegendaEstilo estilo;
static int tocou, mudou, fonteLocal = -1, camposTocados;
VideoLegendaEstilo *player_leg_estilo(void) { return &estilo; }
void player_leg_estilo_mudou(void) { mudou++; }
void player_leg_estilo_tocou(int m) {
  if (m == PLR_LEG_NADA) camposTocados = 0; else camposTocados |= m;
  if (m == PLR_LEG_COR) tocou++;
}
int player_leg_estilo_tocado(int m) { return (camposTocados & m) != 0; }
unsigned ajustes_leg_borda_rgb(int cor) { return video_legenda_borda_rgb(cor); }
int player_leg_estilo_restaurar(void) {
  estilo = (VideoLegendaEstilo){120, 0, 0, 3, 1, 0, 0, TXT_FAMILIA_INTER, 0, -1};
  fonteLocal = -1; camposTocados = 0; mudou++;
  return 1;
}
int legfontes_n(void) { return 2; }
const char *legfontes_nome(int i) { return i == 0 ? "Imported One" : i == 1 ? "Imported Two" : ""; }
int legfontes_selecionada(int slot) { return slot == 0 ? fonteLocal : -1; }
int player_leg_fonte_definir(int familia) { estilo.familia = familia; fonteLocal = -1; player_leg_estilo_tocou(PLR_LEG_FONTE); return 1; }
int player_leg_fonte_local_definir(int indice) { if (indice < 0 || indice >= legfontes_n()) return 0; fonteLocal = indice; player_leg_estilo_tocou(PLR_LEG_FONTE); return 1; }
static int ass;
int assrender_ativo(void) { return ass; }
int assrender_texto_simples(void) { return 0; }
#if ASS_NOVO
static int mockAssNovo = 0;
static int mockLibass = 1;
int ass_novo_ligado(void) { return mockAssNovo; }
int assperf_get(int op) { return op == AP_LIBASS ? mockLibass : 0; }
void assperf_set(int op, int v) { if (op == AP_LIBASS) mockLibass = v; }
void assperf_definir(int id, int v) { if (id == AP_LIBASS) mockLibass = v; }
void assperf_restaurar(void) { mockLibass = 1; }
void assperf_rotulo(int op, char *dst, size_t n) { (void)op; snprintf(dst, n, "ok"); }
void legimagem_valores(int *a, int *b, int *c) { if (a) *a = 0; if (b) *b = 0; if (c) *c = 0; }
void legimagem_definir(int a, int b) { (void)a; (void)b; }
void legimagem_ajustar(int deltaMs, int pesada) { (void)deltaMs; (void)pesada; }
void legimagem_restaurar(void) {}
void assrender_motor_invalidar(void) {}
int legenda_ass_ativa(void) { return 0; }
void legenda_desligar(void) {}
void mkvass_parar(void) {}
void video_escolher_legenda(int i) { (void)i; }
void legsync_primaria_outra(int embutida) { (void)embutida; }
int faixasmkv_overlay(const char *codecId, int textoSimples) { (void)codecId; (void)textoSimples; return 0; }
int video_mkv_sondado(void) { return 0; }
const char *video_url_atual(void) { return ""; }
int video_legenda_ordinal_mkv(int i) { (void)i; return -1; }
int xtream_url_limitada(const char *url) { (void)url; return 0; }
void mkvass_iniciar_ordinal(const char *url, int ordinalFaixa) { (void)url; (void)ordinalFaixa; }
void video_sondar_mkv_agora(void) {}
Uint32 SDL_GetTicks(void) { return 0; }
#endif
const char *audioext_url(void) { return ""; }
// "Edit: Main / Second" (owner 12/11): no second subtitle here, so the tab
// edits the main one, as before the switch existed.
static int segundaAtiva, segundaTraduzida, atrasoSegunda;
Leg2Estado legenda2_estado(void) { return segundaAtiva ? LEG2_ATIVA : LEG2_NENHUMA; }
int legenda2_traduzida(void) { return segundaTraduzida; }
int legenda2_offset_manual(void) { return atrasoSegunda; }
void legenda2_definir_offset_manual(int ms) { atrasoSegunda = ms; }
int  ajustes_leg2_op(int campo) { (void)campo; return -1; }
int  ajustes_op_indice(int op) { (void)op; return 0; }
int  ajustes_op_definir(int op, int v) { (void)op; (void)v; return 0; }
int  ajustes_op_n(int op) { (void)op; return 0; }
void ajustes_leg2_restaurar(void) {}

static int osdNovoTeste;
int layout_modo_mobile(void) { return 0; }
int layout_modo_desktop(void) { return 0; }
float gfx_escala_ui(void) { return 1.0f; }
int player_osd_novo(void) { return osdNovoTeste; }
static int tecla(SDL_Keycode k, int rep) { return estiloTecla(k, rep); }
static void irPara(int item) { foco[FX_COL_ESTILO] = item; ctl = -1; }
int main(void) {
  float h0 = alturaEstilo();
  estilo = (VideoLegendaEstilo){ 120, 0, 0, 3, 1, 0, 0, TXT_FAMILIA_INTER, 0, -1 };
  coluna = FX_COL_ESTILO;

  // Tamanho: OK opens the slider; the arrows change the value; Back closes it.
  irPara(0);
  assert(tecla(SDLK_RETURN, 0) == 1 && ctl == 0 && estTipo(ctl) == 1);
  assert(tecla(SDLK_RIGHT, 0) && estilo.tamanho == 130);
  assert(tecla(SDLK_LEFT, 0) && tecla(SDLK_LEFT, 0) && estilo.tamanho == 110);
  assert(tecla(SDLK_RIGHT, 1) && estilo.tamanho == 130);             // holding: bigger step
  for (int i = 0; i < 40; i++) tecla(SDLK_RIGHT, 0);
  assert(estilo.tamanho == 300);                                      // clamps, no wrap
  assert(alturaEstilo() == h0);
  assert(tecla(SDLK_ESCAPE, 0) == 1 && ctl == -1);                    // Back closes the slider...
  assert(tecla(SDLK_ESCAPE, 0) == 0);                                 // ...then the panel

  // Atraso: 0,1 s per tap, 0,5 s while held, +-60 s.
  irPara(estPos(7));
  assert(tecla(SDLK_RETURN, 0) && ctl == 7);
  tecla(SDLK_RIGHT, 0); assert(estilo.atrasoMs == 100);
  tecla(SDLK_RIGHT, 1); assert(estilo.atrasoMs == 600);
  for (int i = 0; i < 400; i++) tecla(SDLK_RIGHT, 1);
  assert(estilo.atrasoMs == LEGUI_ATRASO_MAX);
  for (int i = 0; i < 400; i++) tecla(SDLK_LEFT, 1);
  assert(estilo.atrasoMs == -LEGUI_ATRASO_MAX);
  assert(tecla(SDLK_RETURN, 0) && ctl == -1);                         // OK closes too

  // Opacidade: 5% steps (mode 0=100% ... 19=5%); right = more opaque.
  irPara(estPos(3)); estilo.opacidade = 3;
  tecla(SDLK_RETURN, 0); assert(ctl == 3);
  tecla(SDLK_RIGHT, 0); assert(estilo.opacidade == 15);   // 25% -> 30%
  tecla(SDLK_LEFT, 0); tecla(SDLK_LEFT, 0); tecla(SDLK_LEFT, 0); assert(estilo.opacidade == 17); // 30% -> 15%
  ctl = -1;

  // Posicao: eight levels, slider + miniature.
  irPara(estPos(5)); estilo.posicao = 3;
  tecla(SDLK_RETURN, 0); assert(ctl == 5);
  tecla(SDLK_RIGHT, 0); assert(estilo.posicao == 4);
  for (int i = 0; i < 20; i++) tecla(SDLK_RIGHT, 0);
  assert(estilo.posicao == 7);
  ctl = -1;

  // Pointer: a click on the track puts the marker under the cursor.
  irPara(0); tecla(SDLK_RETURN, 0);
  estDeFrac(0, 0.0f); assert(estilo.tamanho == 50);
  estDeFrac(0, 1.0f); assert(estilo.tamanho == 300);
  estDeFrac(0, 0.5f); assert(estilo.tamanho == 180);
  ctl = -1;

  // Cor: the palette opens; the arrows apply live and mark "touched"; OK closes.
  irPara(estPos(2)); tocou = 0;
  tecla(SDLK_RETURN, 0); assert(ctl == 2 && estTipo(ctl) == 2 && ctlSub == 0);
  tecla(SDLK_RIGHT, 0); assert(estilo.cor == 1 && tocou == 1);
  tecla(SDLK_LEFT, 0); tecla(SDLK_LEFT, 0); assert(estilo.cor == VIDEO_LEG_NCORES - 1);
  assert(alturaEstilo() == h0);
  tecla(SDLK_RETURN, 0); assert(ctl == -1 && estilo.cor == VIDEO_LEG_NCORES - 1);

  // Fonte: the list opens, the panel keeps its height, the choice is live.
  irPara(1);
  tecla(SDLK_RETURN, 0); assert(ctl == 1 && estTipo(ctl) == 3 && ctlSub == TXT_FAMILIA_INTER);
  tecla(SDLK_RIGHT, 0); assert(estilo.familia == 1);
  tecla(SDLK_DOWN, 0); assert(estilo.familia == 3);
  tecla(SDLK_UP, 0); tecla(SDLK_LEFT, 0); assert(estilo.familia == 0);
  tecla(SDLK_UP, 0); assert(estilo.familia == 0);
  assert(alturaEstilo() > h0); // imported rows remain fully visible
  tecla(SDLK_BACKSPACE, 0); assert(ctl == -1);

  // The same in-player menu reaches imported faces, applies them, and reopens
  // with the correct check/focus. Picking a bundled face clears the override.
  tecla(SDLK_RETURN, 0); ctlSub = TXT_FAMILIA_N - 2;
  tecla(SDLK_DOWN, 0); assert(fonteLocal == 0 && ctlSub == TXT_FAMILIA_N);
  tecla(SDLK_RETURN, 0); assert(ctl == -1);
  tecla(SDLK_RETURN, 0); assert(ctlSub == TXT_FAMILIA_N);
  estEscolher(TXT_FAMILIA_N + 1); assert(fonteLocal == 1);
  estEscolher(2); assert(fonteLocal == -1 && estilo.familia == 2);
  estilo.familia = 0; ctl = -1;

  // Hover only focuses: nothing is applied until the click.
  tecla(SDLK_RETURN, 0); ponteiroSub(4, 0); assert(ctlSub == 4 && estilo.familia == 0);
  ponteiroEscolher(4, 0); assert(estilo.familia == 4 && ctl == -1);

  assert(FX_BARRA_COLS == 4 && estId(2) == 8 && estId(11) == 7);
  irPara(estPos(EST_FUNDO_OPAC));
  estilo.fundo = 0;
  tecla(SDLK_RETURN, 0); assert(ctl == -1);
  estilo.fundo = 1;
  tecla(SDLK_RETURN, 0); assert(ctl == EST_FUNDO_OPAC);
  tecla(SDLK_BACKSPACE, 0);

  // Rows without a control still act on OK; Restaurar resets (and sits last).
  assert(!strcmp(EST_ROT[EST_FONTE], "Fonte da legenda"));
  assert(estId(nEst() - 1) == EST_RESTAURAR);
  irPara(estPos(8)); tecla(SDLK_RETURN, 0); assert(ctl == -1 && estilo.negrito == 1);
  irPara(nEst() - 1); tecla(SDLK_RETURN, 0); assert(estilo.tamanho == 120 && estilo.familia == TXT_FAMILIA_INTER);

  // D-pad DOWN from partial top rows (col 3-4 -> row 1 col 3-4 -> last item on ragged last row).
  irPara(8); tecla(SDLK_DOWN, 0); assert(foco[FX_COL_ESTILO] == nEst() - 1);
  irPara(9); tecla(SDLK_DOWN, 0); assert(foco[FX_COL_ESTILO] == nEst() - 1);

  // Authored ASS values stay preserved until the user explicitly changes a
  // field. The controls remain editable, as in the upstream player, except Espacamento.
  ass = 1;
  irPara(1); assert(estiloPreservadoAss(1));
  tecla(SDLK_RETURN, 0); assert(ctl == 1);
  tecla(SDLK_RIGHT, 0); assert(!estiloPreservadoAss(1));
  irPara(estPos(2)); assert(estiloPreservadoAss(2));
  tecla(SDLK_RETURN, 0); assert(ctl == 2);
  tecla(SDLK_RIGHT, 0); assert(!estiloPreservadoAss(2));
  assert(estiloPreservadoAss(EST_ESPACO) == 1);
  for (int i = 0; i < nEst(); i++) if (estId(i) == EST_ESPACO) { irPara(i); break; }
  tecla(SDLK_RETURN, 0); assert(ctl == -1);
  irPara(0); tecla(SDLK_RETURN, 0); assert(ctl == 0);                 // size stays a slider
  ctl = -1; ass = 0;

  // M6 & chaveNegrito / chaveLibass spring animation (normal and reduced motion).
  aberta = 1; modo = 1; coluna = FX_COL_ESTILO;
  estilo.negrito = 0; chaveNegrito = 0.0f;
  estilo.negrito = 1;
  moverChaves(0.016f);
  assert(chaveNegrito > 0.0f && chaveNegrito < 1.0f);
  anim_politica_reduzida = 1;
  moverChaves(0.016f);
  assert(chaveNegrito == 1.0f);
  anim_politica_reduzida = 0;
#if ASS_NOVO
  mockAssNovo = 1;
  mockLibass = 0; chaveLibass = 0.0f;
  mockLibass = 1;
  moverChaves(0.016f);
  assert(chaveLibass > 0.0f && chaveLibass < 1.0f);
  anim_politica_reduzida = 1;
  moverChaves(0.016f);
  assert(chaveLibass == 1.0f);
  mockLibass = 0;
  moverChaves(0.016f);
  assert(chaveLibass == 0.0f);
  anim_politica_reduzida = 0;
  mockAssNovo = 0;
#endif
  // M6 grid <-> control spring uses NV_MOLA_TELA (normal smooth, reduced instant).
  ctl = 0; ctlAnim = 0.0f;
  ctlAnim = anim_mola(ctlAnim, 1.0f, 0.016f, NV_MOLA_TELA);
  assert(ctlAnim > 0.0f && ctlAnim < 1.0f);
  anim_politica_reduzida = 1;
  ctlAnim = anim_mola(ctlAnim, 1.0f, 0.016f, NV_MOLA_TELA);
  assert(ctlAnim == 1.0f);
  anim_politica_reduzida = 0;
  ctl = -1;
  // TV, new OSD: Back gives the value back, OK keeps it, Position uses Up/Down,
  // Edge is a list and the colour grid stores a free RGB.
  osdNovoTeste = 1;
  if (etvLigado()) {
    player_leg_estilo_restaurar(); estilo.posicao = 3; fonteLocal = -1;
    irPara(0); tecla(SDLK_RETURN, 0); tecla(SDLK_RIGHT, 0); assert(estilo.tamanho == 130);
    tecla(SDLK_ESCAPE, 0); assert(ctl == -1 && estilo.tamanho == 120);
    tecla(SDLK_RETURN, 0); tecla(SDLK_RIGHT, 0); tecla(SDLK_RETURN, 0); assert(ctl == -1 && estilo.tamanho == 130);
    irPara(estPos(5)); tecla(SDLK_RETURN, 0); tecla(SDLK_UP, 0); assert(estilo.posicao == 4);
    assert(camposTocados & PLR_LEG_POSICAO);
    tecla(SDLK_ESCAPE, 0); assert(estilo.posicao == 3 && !(camposTocados & PLR_LEG_POSICAO));
    irPara(estPos(6)); estilo.borda = 1; tecla(SDLK_RETURN, 0); assert(ctl == 6 && ctlSub == 1);
    tecla(SDLK_DOWN, 0); tecla(SDLK_DOWN, 0); assert(estilo.borda == 2);   // the last row holds
    tecla(SDLK_ESCAPE, 0); assert(estilo.borda == 1);
    irPara(EST_FONTE); tecla(SDLK_RETURN, 0); tecla(SDLK_DOWN, 0); assert(estilo.familia == 1);
    tecla(SDLK_ESCAPE, 0); assert(estilo.familia == 0 && fonteLocal == -1);
    irPara(estPos(EST_COR)); tecla(SDLK_RETURN, 0); assert(etv.lin == -1 && etv.col == 0);
    tecla(SDLK_DOWN, 0); tecla(SDLK_DOWN, 0); tecla(SDLK_RIGHT, 0);
    assert(estilo.cor == (int)(VIDEO_LEG_COR_LIVRE | etvTom(1, 1)));
    tecla(SDLK_RETURN, 0); tecla(SDLK_RETURN, 0); assert(etv.lin == 1 && etv.col == 1);   // reopens on it
    tecla(SDLK_UP, 0); tecla(SDLK_UP, 0); assert(etv.lin == -1 && estilo.cor == etv.col);
    tecla(SDLK_ESCAPE, 0); assert(estilo.cor == (int)(VIDEO_LEG_COR_LIVRE | etvTom(1, 1)));
    assert(video_leg_cor_indice(VIDEO_LEG_COR_LIVRE | 0xffdd33, 0) == 1 && video_leg_cor_indice(3, 0) == 3);
    puts("tv: ok");
  } else puts("tv: SKIPPED (layout)");
  osdNovoTeste = 0; ctl = -1; player_leg_estilo_restaurar();

  // Image subtitles (PGS/VobSub/DVB): style grid only offers Opacity (3) and Delay (7).
  memset(&emb[0], 0, sizeof emb[0]);
  snprintf(emb[0].codec, sizeof emb[0].codec, "S_HDMV/PGS");
  nEmb = 1;
  assert(faixas_legenda_eh_pgs() == 1);
  assert(nEst() == 2 && estId(0) == 3 && estId(1) == 7);
  nEmb = 0;
  segundaAtiva = segundaTraduzida = estAlvo = 1;
  atrasoSegunda = 1250; ctl = -1;
  assert(estPos(EST2_RESTAURAR) > 0 && !estPos(EST2_ATRASO));
  estAbrir(EST2_ATRASO); assert(ctl == -1);
  estGravar(EST2_ATRASO, 500);
  ciclarEstilo(EST2_RESTAURAR);
  assert(atrasoSegunda == 1250);
  segundaTraduzida = 0;
  assert(estPos(EST2_ATRASO) > 0);
  ciclarEstilo(EST2_RESTAURAR); assert(!atrasoSegunda);
  puts("estilo: traducao oculta o atraso e preserva o ajuste da segunda manual");
  puts("estilo controls: sliders, palette, PGS, ASS spacing and font list ok");
  return 0;
}
