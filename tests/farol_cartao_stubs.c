// Dependências das rotas de saída, histórico e controles de reprodução.
// O GCC pode mantê-las em player_evento mesmo nos testes isolados do cartão.
// O teste usa player.c, streams.c e as decisões do Farol sem substituições.
#include <SDL2/SDL.h>
#include "ajustes.h"
#include "atividade.h"
#include "audioext.h"
#include "catalogo.h"
#include "conquistasdados.h"
#include "credfonte.h"
#include "descoberta.h"
#include "diario.h"
#include "diariofontes.h"
#include "fontevolta.h"
#include "guialembrete.h"
#include "home.h"
#include "ilhacart.h"
#include "intro.h"
#include "juntos.h"
#include "juntosui.h"
#include "mdbponte.h"
#include "p2pmotor.h"
#include "partes.h"
#include "pausao.h"
#include "progresso.h"
#include "recomenda.h"
#include "rewatch.h"
#include "traktscrobble.h"
#include "trakt.h"
#include "trava.h"
#include "travarede.h"
#include "video.h"
#include "visto.h"

int ajustes_intro_envio(void) { return 0; }
void video_android_destino_esquecer(void) {}
void atividade_player_saiu(double pos, double dur, int concluiu) {}
const char *audioext_cabecalhos(void) { return ""; }
int audioext_faixa(void) { return 0; }
const char *audioext_idioma(void) { return ""; }
const char *audioext_nome(void) { return ""; }
int audioext_offset_ms(void) { return 0; }
int audioext_pedido(const char *url) { return 0; }
const char *audioext_url(void) { return ""; }
int audioext_velocidade(void) { return 0; }
int cat_indice_por_imdb_tipo(const char *id, const char *tipo) { return -1; }
int cat_salvar_progresso_id(const char *id, const char *tipo, double pos, double dur,
                            int t, int e, int tocou) { return 0; }
void cqd_concluir_local(const char *id) {}
const char *cred_fonte_nome(int fonte) { return ""; }
void desc_refazer_continuar(void) {}
void diario_separar_id(const char *src, char *id, size_t tam, int *t, int *e) {
  if (id && tam) *id = 0;
  if (t) *t = 0;
  if (e) *e = 0;
}
void diariofontes_player_saiu(double pos, double dur, int concluiu) {}
void fontevolta_guardar(const char *id, const char *conta, int perfil,
                        const Stream *s, Uint32 idade, Uint32 agora) {}
int fontevolta_guardar_audio(const char *id, const char *conta, int perfil,
                             const char *url, const FontevoltaAudio *a) { return 0; }
void glem_aviso_curto(const char *texto) {}
void home_registrar_retorno(int indice, double pos, double dur) {}
void ilhacart_player_saiu(int indice, double pos, double dur, int t, int e) {}
int intro_ativo_contrib(double pos, double *inicio, double *fim, int *tipo, int *arquivo,
                        int *fimArquivo, double *fimMarcador, IntroAlvoAni *alvo) { return 0; }
int intro_confirmar_aniskip(const IntroAlvoAni *alvo) { return 0; }
int intro_contrib_enviar(const IntroContribEnvio *p) { return 0; }
int intro_contrib_pode(const IntroContribEnvio *p) { return 0; }
int intro_voto_aniskip_enviar(const IntroAlvoAni *alvo, int perfil, int voto) { return 0; }
const JsMotor *juntos_motor(void) { return NULL; }
void juntos_registrar_diario(void) {}
int juntosui_escolhendo_filme(void) { return 0; }
void mdbponte_scrobble(int ev, const char *id, const CatItem *ci, double pos, double dur) {}
void p2pmotor_usb_info(P2pmUsbInfo *o) { if (o) *o = (P2pmUsbInfo){0}; }
int partes_barra(const char *id, double dur, double catDur, double *off, double *tot) { return 0; }
int pausao_evento(const SDL_Event *e) { return 0; }
int pausao_focar_barra_consumir(void) { return 0; }
const char *pausao_pessoa_focada(void) { return ""; }
int pausao_sense_consumir(void) { return 0; }
void plrui_tempo(char *b, size_t n, double seg) { if (b && n) *b = 0; }
void prog_anterior_esquecer(const char *chave) {}
void prog_content_id(char *dst, unsigned n, const char *id, int *t, int *e) {
  if (dst && n) *dst = 0;
  if (t) *t = 0;
  if (e) *e = 0;
}
void recomenda_atividade_fim(const CatItem *ci, int concluiu) {}
void rewatch_parcial(const char *id, int t, int e, int pct) {}
int rewatch_registrar(const char *id, int t, int e) { return 0; }
int scrobble_alvo_congelar(TraktScrobbleAlvo *out, int *pronto, const char *id,
                           int listaFinal, int parFinalExiste, int tvdbEp) { return 0; }
int trakt_cw_concluiu_tvdb(const char *id, int tvdbEp, long long progressoMs) { return 0; }
void trakt_marcar(const char *id, double pos, double dur, double assistido, int assistiu) {}
int trava_passo(const char *serie, int perfil, int t, int e, int desfazer) { return 0; }
int trava_perfil_ativo(void) { return 0; }
void travarede_visto(const char *id, const VistoPar *pares, int n, int visto) {}
void video_dv_recusar(void) {}
int video_iniciando(void) { return 0; }
int visto_destinos(void) { return 0; }
int visto_episodios(const char *id, const char *tipo, const VistoPar *pares,
                    int n, int visto, int destinos) { return 0; }
int visto_titulo(const char *id, const char *tipo, const int *temporadas,
                 int n, int visto, int destinos) { return 0; }
void ialegtrad_serie(const char *tipo, const char *id) { (void)tipo; (void)id; }
int ialegtrad_serie_ligada(void) { return 0; }

// Ponto pela legenda (pontofalas.h): desligado neste ensaio.
#include "legsync.h"
#include "pontofalas.h"
LegendaDocumento *legsync_externa_aceita(void) { return NULL; }
void pontofalas_contexto(PontoFalas *pf, const char *t, const char *e, int perfil) { (void)pf; (void)t; (void)e; (void)perfil; }
void pontofalas_cancelar(PontoFalas *pf) { (void)pf; }
void pontofalas_fechar_fonte(PontoFalas *pf) { (void)pf; }
void pontofalas_limpar(PontoFalas *pf) { (void)pf; }
void pontofalas_trocar(PontoFalas *pf, unsigned c, double p, double d, LegendaDocumento *x, double px) {
  (void)pf; (void)c; (void)p; (void)d; (void)x; (void)px;
}
int pontofalas_ler_nova(PontoFalas *pf, const char *u, const char *i, unsigned c) { (void)pf; (void)u; (void)i; (void)c; return 0; }
int ajustes_legenda_estilo_ligado(void) { return 0; }
