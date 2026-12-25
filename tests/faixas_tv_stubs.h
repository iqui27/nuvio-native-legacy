// A folha nova da TV (faixas_folha_tv.inc, faixas_estilo_tv.inc) fica desligada nestes testes:
// so precisa ligar o executavel. Inclua depois de "../src/faixas.c".
const int VEL_LISTA[VEL_N] = { 75, 100, 125, 150, 175, 200 };
int addons_legendas_busca_manual(int p) { (void)p; return 0; }
#ifndef NV_TPK   // no .tpk o proprio teste define
int ajustes_audio_offset_ms(void) { return 0; }
#endif
const char *audioinfo_canais(int n) { (void)n; return ""; }
const char *audioinfo_codec(const char *c) { (void)c; return ""; }
void ftv_cartao(GfxRect r, float raio, float f, float g, float a) { (void)r; (void)raio; (void)f; (void)g; (void)a; }
void ftv_foco(FtvMola *m, int on, float dt) { (void)m; (void)on; (void)dt; }
void ftv_icone(const char *i, float x, float y, float t, float f, float k, float a) { (void)i; (void)x; (void)y; (void)t; (void)f; (void)k; (void)a; }
void ftv_item_ini(GfxRect r, float f) { (void)r; (void)f; }
void ftv_item_fim(void) {}
void ftv_linha(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }
float ftv_texto(TxtEstilo e, const char *s, float x, float y, float m, int al, float f, float k, float a) { (void)e; (void)s; (void)x; (void)y; (void)m; (void)al; (void)f; (void)k; (void)a; return 0; }
int ftv_tinta(float f) { (void)f; return 243; }
void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float b, unsigned c) { (void)r; (void)raio; (void)dx; (void)dy; (void)b; (void)c; }
int layout_modo_mobile(void) { return 0; }
void legendasui_abrir_segunda(void) {}
const char *legendasui_segunda_texto(void) { return ""; }
const char *legendasui_sync_texto(void) { return ""; }
void legendasui_sync_agir(void) {}
float marca_linha_tinta(FormatoMarca f, float x, float y, float c, float t, float a) { (void)f; (void)x; (void)y; (void)c; (void)t; (void)a; return 0; }
int marca_som(const char *c) { (void)c; return -1; }
const VideoLegendaEstilo *player_leg_estilo_padrao(void) { static VideoLegendaEstilo e; return &e; }
int player_osd_novo(void) { return 0; }
void plrui_amostra(GfxRect r, float raio, unsigned c, float a) { (void)r; (void)raio; (void)c; (void)a; }
void plrui_foco_lista(GfxRect r, float raio, float a) { plrui_linha_foco(r, raio, a); }
PlruiSobre plrui_sobre_ini(int on) { PlruiSobre s = { 0, 1.0f }; (void)on; return s; }
void plrui_sobre_fim(PlruiSobre *a) { (void)a; }
int video_tem_atmos(void) { return 0; }
int addons_legendas_copiar(Legenda *d, int m, unsigned *g, int *p) { (void)d; (void)m; (void)g; (void)p; return 0; }
