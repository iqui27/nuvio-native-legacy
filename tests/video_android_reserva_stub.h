// The subtitle audio-sync fallback relays in src/video_android.c (06/11) talk
// to legsync/legenda/addons/rede, which these JNI tests do not link: inert stubs.
static const LegSyncAudio *backendTeste;
void legsync_audio_backend(const LegSyncAudio *b) { backendTeste = b; }
void legsync_audio_modelo(const char *c, const LegSyncAudioTrecho *t, int n, int e) { (void)c; (void)t; (void)n; (void)e; }
void legsync_audio_falhou(const char *c, const char *m) { (void)c; (void)m; }
void legsync_audio_trocar(const char *c, const char *u) { (void)c; (void)u; }
int addons_legendas_copiar(Legenda *d, int max, unsigned *g, int *p) { (void)d; (void)max; (void)g; (void)p; return 0; }
const char *legenda_idioma(const char *i, const char *a) { (void)a; return i ? i : ""; }
char *rede_baixar_bin(const char *u, int s, long *n) { (void)u; (void)s; (void)n; return NULL; }
LegendaDocumento *legenda_documento_bytes(const char *b, long n, const LegendaDocumentoInfo *i) { (void)b; (void)n; (void)i; return NULL; }
const LegendaCue *legenda_documento_dados(const LegendaDocumento *d, int *n) { (void)d; if (n) *n = 0; return NULL; }
void legenda_documento_liberar(LegendaDocumento *d) { (void)d; }
// The audio of another version: no mark, so the backend plays the file
// alone. NV_TESTE_AUDIOEXT_REAL links src/audioext.c instead.
static int extAutoTeste;
int ajustes_audio_externo_auto(void) { return extAutoTeste; }
const char *ling_audio2(void) { return ""; }
const char *i18n(const char *s) { return s; }
int audioesc_tem_lembrada(void) { return 0; }
const AudioLembrada *audioesc_lembrada(void) { return NULL; }
#ifndef NV_TESTE_AUDIOEXT_REAL
int audioext_pedido(const char *u) { (void)u; return 0; }
unsigned audioext_pedido_geracao(void) { return 0; }
unsigned audioext_offset_geracao(void) { return 0; }
int audioext_offset_ms(void) { return 0; }
int audioext_dica_ms(void) { return 0; }
int audioext_faixa(void) { return -1; }
int audioext_faixa_dica(AudioExtFaixa *f) { (void)f; return 0; }
static int doadorTocando;
int audioext_tocando(void) { return doadorTocando; }
const char *audioext_url(void) { return ""; }
const char *audioext_nome(void) { return ""; }
const char *audioext_idioma(void) { return ""; }
const char *audioext_cabecalhos(void) { return ""; }
void audioext_inicio_reproducao(const char *u) { (void)u; }
void audioext_tocando_definir(int s) { doadorTocando = s; }
void audioext_carregando_definir(int s) { (void)s; }
void audioext_diferenca(int c, int v) { (void)c; (void)v; }
void audioext_falhou(const char *m) { (void)m; }
void audioext_lento_marcar(int e) { (void)e; }
void audioext_posicao(double s) { (void)s; }
void audioext_seguir_evento(int t, int ms) { (void)t; (void)ms; }
int audioext_dopasuj_ativo(void) { return 0; }
void audioext_dopasuj_parar(void) {}
int audioext_dopasuj_parar_consumir(void) { return 0; }
int audioext_dopasuj_pedido_consumir(void) { return 0; }
void audioext_dopasuj_resultado(int ok, const AudioExtDopasuj *r) { (void)ok; (void)r; }
#endif
