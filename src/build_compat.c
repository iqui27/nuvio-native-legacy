#include "build_compat.h"
#include "fontevolta.h"
#include "debrid.h"
#include "senseui.h"
#include "senseacao.h"
#include "farolsinal.h"
#include <string.h>

__attribute__((weak)) int celular_reivindicar_regen(void) { return 1; }

__attribute__((weak)) int player_tocou_real(double *pos) { if (pos) *pos = 0.0; return 0; }
__attribute__((weak)) int player_recomeco_ativo(void) { return 0; }
__attribute__((weak)) void player_duck_conquista(float db) { (void)db; }
__attribute__((weak)) int player_proximo_do_concluido(const char *alvo) { (void)alvo; return 0; }
__attribute__((weak)) int stream_verificar_indice_sessao(int indice, uint64_t sessao) {
  (void)indice; (void)sessao; return -1;
}
__attribute__((weak)) int stream_partes_escolheu_marca(int *fonte, PartesLista *lista, int *k, unsigned *marca) {
  (void)fonte; (void)lista; (void)k; (void)marca; return 0;
}
__attribute__((weak)) void stream_folha_marca(unsigned marca) { (void)marca; }
__attribute__((weak)) int fontepref_tocando_semear(const char *id) { (void)id; return 0; }
__attribute__((weak)) int sessao_convidado(void) { return 0; }
__attribute__((weak)) int contapend_visto_oculto_tipo(const char *imdb, int temporada, int episodio, long long marco) {
  (void)imdb; (void)temporada; (void)episodio; (void)marco; return 0;
}
__attribute__((weak)) int detail_copia_obra(CatItem *saida) { if (saida) memset(saida, 0, sizeof *saida); return 0; }
__attribute__((weak)) int fontevolta_audio(const char *alvo, const char *sessao, int perfil, FontevoltaAudio *out) {
  (void)alvo; (void)sessao; (void)perfil; if (out) memset(out, 0, sizeof *out); return 0;
}
__attribute__((weak)) void fontevolta_conferir_fonte(const Stream *fonte) { (void)fonte; }
__attribute__((weak)) void audioext_retomar(const char *url, const char *cabecalhos, const char *nome,
                                             const char *idioma, int faixa, int offsetMs, int velocidadePpm) {
  (void)url; (void)cabecalhos; (void)nome; (void)idioma; (void)faixa; (void)offsetMs; (void)velocidadePpm;
}
__attribute__((weak)) void audioext_definir_memoria_arquivo(char *(*ler)(const char *),
                                                             int (*gravar)(const char *, const char *),
                                                             int (*apagar)(const char *)) {
  (void)ler; (void)gravar; (void)apagar;
}
__attribute__((weak)) int debrid_status_cache(int servico, DebridStatusConta *out) {
  (void)servico; if (out) memset(out, 0, sizeof *out); return 0;
}
__attribute__((weak)) int debrid_aviso_expiracao(int servico, DebridStatusConta *out) {
  (void)servico; if (out) memset(out, 0, sizeof *out); return 0;
}
__attribute__((weak)) void player_recomecar(void) {}
__attribute__((weak)) void resolver_abrir_escolha(void) {}
__attribute__((weak)) void resolver_ao_executar_extra(int (*fn)(int, int)) { (void)fn; }
__attribute__((weak)) int resolver_executar_extra(int acao, int persistir) { (void)acao; (void)persistir; return 0; }
__attribute__((weak)) void central_ao_segurar(void (*fn)(void)) { (void)fn; }
__attribute__((weak)) void dormiu_definir_ativo(int ativo) { (void)ativo; }
__attribute__((weak)) void detail_ok_cancelar(void) {}
__attribute__((weak)) int detail_ok_tecla_armada(void) { return 0; }
__attribute__((weak)) void rewatchui_confirmar_soltar_ok(void) {}
__attribute__((weak)) void detmais_soltar_ok(void) {}
__attribute__((weak)) int comecar_gesto(const SDL_Event *evento) { (void)evento; return 0; }
__attribute__((weak)) int menu_pediu_relogio(void) { return 0; }
__attribute__((weak)) int detail_pediu_estilo_pagina(void) { return 0; }
__attribute__((weak)) int detail_pediu_assistido_intencao(char *id, size_t idN, char *tipo, size_t tipoN, int *marcar) {
  if (id && idN) id[0] = 0; if (tipo && tipoN) tipo[0] = 0; if (marcar) *marcar = 0; return 0;
}
__attribute__((weak)) int cat_salvar_progresso_id(const char *id, const char *tipo, double pos, double dur,
                                                  int temporada, int episodio, int concluido) {
  (void)id; (void)tipo; (void)pos; (void)dur; (void)temporada; (void)episodio; (void)concluido; return 0;
}
__attribute__((weak)) int vertudo_tomar_titulo_tmdb(int indice) { (void)indice; return 0; }
__attribute__((weak)) const char *farol_conserto_frase_acao(int acao) { (void)acao; return ""; }
__attribute__((weak)) void player_registrar_erro_farol_silencioso(void) {}
__attribute__((weak)) int farol_conserto_acao_automatica(int acao) { (void)acao; return 0; }
__attribute__((weak)) int juntosui_pediu_escolher_grupo(void) { return 0; }
__attribute__((weak)) void juntos_marcar_sem_fonte(void) {}
__attribute__((weak)) int juntos_pediu_trocar_fonte(void) { return 0; }
__attribute__((weak)) void recomenda_resenhas_pedir(const char *imdb) { (void)imdb; }
__attribute__((weak)) int detail_pediu_alvo_travado_obra(char *id, size_t idN, char *tipo, size_t tipoN,
                                                         int *temporada, int *episodio, unsigned *ciclo) {
  if (id && idN) id[0] = 0; if (tipo && tipoN) tipo[0] = 0;
  if (temporada) *temporada = 0; if (episodio) *episodio = 0; if (ciclo) *ciclo = 0; return 0;
}
__attribute__((weak)) int detail_ancorar_obra(const char *id, const char *tipo) { (void)id; (void)tipo; return -1; }
__attribute__((weak)) int player_concluiu_assistido(void) { return 0; }
__attribute__((weak)) void central_segurar_cor_sense(int ativo) { (void)ativo; }
__attribute__((weak)) void detail_selecionar_episodio(int temporada, int episodio) { (void)temporada; (void)episodio; }
__attribute__((weak)) void resolver_abrir_diagnostico(void) {}
__attribute__((weak)) int amigosfil_pediu_adicionar(void) { return 0; }
__attribute__((weak)) int amigoperfil_pediu_juntos(char *id, size_t idN) { if (id && idN) id[0] = 0; return 0; }
__attribute__((weak)) void juntosui_abrir_folha_amigos(int indice, int temporada, int episodio,
                                                        const char (*amigos)[96], int n) {
  (void)indice; (void)temporada; (void)episodio; (void)amigos; (void)n;
}
__attribute__((weak)) void juntosui_abrir_codigo(void) {}
__attribute__((weak)) int amigoperfil_pediu_trava(char *id, size_t idN) { if (id && idN) id[0] = 0; return 0; }
__attribute__((weak)) int spainel_pediu_grupo(void) { return 0; }
__attribute__((weak)) int spainel_pediu_sense(int *arg) { if (arg) *arg = 0; return 0; }
__attribute__((weak)) void explorar_abrir_sense(int modo, int arg) { (void)modo; (void)arg; }
__attribute__((weak)) int spainel_sense_comparar_indices(int *indices, int max) { (void)indices; (void)max; return 0; }
__attribute__((weak)) void biblioteca_abrir_da_home(int fonte, int ordem, int overlay) { (void)fonte; (void)ordem; (void)overlay; }
__attribute__((weak)) int explorar_pediu_abrir_ep(int *indice, int *temporada, int *episodio) {
  if (indice) *indice = -1; if (temporada) *temporada = 0; if (episodio) *episodio = 0; return 0;
}
__attribute__((weak)) int biblioteca_pediu_trakt(void) { return 0; }
__attribute__((weak)) int biblioteca_pediu_mdblist(void) { return 0; }
__attribute__((weak)) int biblioteca_pediu_explorar(void) { return 0; }
__attribute__((weak)) int cat_episodio_existe(int indice, const char *imdb, int temporada, int episodio) {
  (void)indice; (void)imdb; (void)temporada; (void)episodio; return 0;
}
__attribute__((weak)) int player_pediu_sense(void) { return 0; }
__attribute__((weak)) void juntos_cancelar_preparo(void) {}
__attribute__((weak)) void player_desistir_fonte(void) {}
__attribute__((weak)) int ctx_pediu_reproduzir(int *indice) { if (indice) *indice = -1; return 0; }
__attribute__((weak)) int vertudo_pediu_reproduzir(void) { return -1; }
__attribute__((weak)) void home_sob_menu(int ativo) { (void)ativo; }
__attribute__((weak)) int homekit_consumir_aviso(char *dst, size_t n) { if (dst && n) dst[0] = 0; return 0; }
__attribute__((weak)) int ctx_cobre_ilha(void) { return 0; }
__attribute__((weak)) int home_cobre_ilha(void) { return 0; }
__attribute__((weak)) int home_sair_modal_aberto(void) { return 0; }
__attribute__((weak)) void home_sair_modal_desenhar(unsigned agora) { (void)agora; }
__attribute__((weak)) int farolconsentui_visivel(void) { return 0; }
__attribute__((weak)) int detail_cobre_ilha(void) { return 0; }
__attribute__((weak)) int juntosui_cobre_ilha(void) { return 0; }
__attribute__((weak)) void senseui_encerrar(void) {}
__attribute__((weak)) int debrid_definir_chave_local_se_atual(int servico, const char *chave, unsigned *geracao) {
  (void)servico; (void)chave; if (geracao) (*geracao)++; return 0;
}
__attribute__((weak)) void senseacao_iniciar(void) {}
__attribute__((weak)) void senseacao_encerrar(void) {}
__attribute__((weak)) void senseui_abrir(int iniciarOuvindo) { (void)iniciarOuvindo; }
__attribute__((weak)) void senseui_abrir_frase(const char *frase) { (void)frase; }
__attribute__((weak)) void senseui_abrir_pedido(SensePedidoLocal pedido) { (void)pedido; }
__attribute__((weak)) void senseui_fechar(void) {}
__attribute__((weak)) int senseui_aberto(void) { return 0; }
__attribute__((weak)) void senseui_evento(const SDL_Event *e) { (void)e; }
__attribute__((weak)) void senseui_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; }
__attribute__((weak)) void senseui_desenhar(Uint32 agora) { (void)agora; }
__attribute__((weak)) int senseui_pediu_central(void) { return 0; }
__attribute__((weak)) int senseui_pediu_titulo(char *imdb, size_t cap, int *idx) { if (imdb && cap) imdb[0] = 0; if (idx) *idx = -1; return 0; }
__attribute__((weak)) int senseui_pediu_titulo_ep(char *imdb, size_t cap, int *idx, int *t, int *e) {
  if (imdb && cap) imdb[0] = 0; if (idx) *idx = -1; if (t) *t = 0; if (e) *e = 0; return 0;
}
__attribute__((weak)) int senseui_pediu_comparar(int *idx, int max) { (void)idx; (void)max; return 0; }
__attribute__((weak)) int senseui_pediu_tela(char *tela, size_t cap) { if (tela && cap) tela[0] = 0; return 0; }
__attribute__((weak)) int qr_gerar_nivel(void *qr, const char *texto, int nivel) { (void)nivel; return qr && texto && *texto; }
__attribute__((weak)) int qr_textura_q_marca(void *tex, const void *qr, int marca) { (void)tex; (void)qr; (void)marca; return 0; }
__attribute__((weak)) int parear_codigo_d64(const char *codigo) { return codigo && *codigo; }
__attribute__((weak)) int parear_rede_d64_restante(void) { return 0; }
__attribute__((weak)) void rede_fio_fechar(void) {}
__attribute__((weak)) int rede_torbox_em_voo(int *pico) { if (pico) *pico = 0; return 0; }
__attribute__((weak)) void ajustes_abrir_byok_editor(void) {}
__attribute__((weak)) void ajustes_abrir_no_estilo_pagina(void) {}
__attribute__((weak)) void ajustes_abrir_no_gosto(void) {}
__attribute__((weak)) int ajustes_dormiu(void) { return 0; }
__attribute__((weak)) int ajustes_leg_queimar(void) { return 0; }
__attribute__((weak)) int ajustes_segurar_ilha(void) { return 0; }
__attribute__((weak)) int ajustes_tb_pro(void) { return 0; }
__attribute__((weak)) void farol_gosto_atualizado_fundo(void) {}
__attribute__((weak)) void farol_gosto_atualizado(void) {}
__attribute__((weak)) int cat_remover_fileira_chave(const char *chave) { (void)chave; return 0; }
__attribute__((weak)) int farolsinal_importacao_pode(int perfil, FarolNotaOrigem origem, unsigned long long sig, char *cursor, size_t cap, int *completo) {
  (void)perfil; (void)origem; (void)sig; if (cursor && cap) cursor[0] = 0; if (completo) *completo = 1; return 0;
}
__attribute__((weak)) int farolsinal_importar_notas(int perfil, uint64_t sessao, const FarolNotaSync *itens, int n) { (void)perfil; (void)sessao; (void)itens; (void)n; return 0; }
__attribute__((weak)) int farolsinal_importacao_marcar(int perfil, uint64_t sessao, FarolNotaOrigem origem, unsigned long long sig, const char *cursor, int completo) { (void)perfil; (void)sessao; (void)origem; (void)sig; (void)cursor; (void)completo; return 0; }
__attribute__((weak)) void plrilha_hora_atual(char *h, size_t n) { if (h && n) h[0] = 0; }
__attribute__((weak)) void reacao_nota_sincronizar(const char *imdb, int nota) { (void)imdb; (void)nota; }
__attribute__((weak)) int simkl_nota_vinculo(int perfil, char *out) { (void)perfil; if (out) out[0] = 0; return 0; }
__attribute__((weak)) int simkl_nota_conta(int perfil, const char *vinculo, char *out, size_t tam) { (void)perfil; (void)vinculo; if (out && tam) out[0] = 0; return 0; }
__attribute__((weak)) int trakt_nota_vinculo(int perfil, char *out) { (void)perfil; if (out) out[0] = 0; return 0; }
__attribute__((weak)) int trakt_nota_conta(int perfil, const char *vinculo, char *out, size_t tam) { (void)perfil; (void)vinculo; if (out && tam) out[0] = 0; return 0; }
__attribute__((weak)) void sensebyok_esquecer_tudo(void) {}
__attribute__((weak)) void senseregras_apagar_perfil(int perfil) { (void)perfil; }
__attribute__((weak)) void senseregras_esquecer(void) {}
__attribute__((weak)) void sensesofa_reavaliar(void) {}
const char *volatile nv_passo_atual;
volatile unsigned nv_passo_quadros;
__attribute__((weak)) int debrid_tb_sessao_atual(uint64_t sessao) { (void)sessao; return 1; }
__attribute__((weak)) void debrid_tb_redigir(char *texto) { if (texto) texto[0] = 0; }
__attribute__((weak)) char *debrid_tb_api_get_com_chave(const char *rota, int prazo, int *status, const char *chave) {
  (void)rota; (void)prazo; (void)chave; if (status) *status = 0; return NULL;
}
__attribute__((weak)) int debrid_tb_em_cache_com_chave(const char *hash, const char *chave) { (void)hash; (void)chave; return 0; }
__attribute__((weak)) int debrid_tb_apagar_com_chave(int item, const char *chave) { (void)item; (void)chave; return 0; }
__attribute__((weak)) int debrid_tb_adicionar_com_chave(const char *hash, const char *chave) { (void)hash; (void)chave; return 0; }
__attribute__((weak)) int debrid_tb_chave_sessao(char *dst, size_t n, uint64_t *sessao) { if (dst && n) dst[0] = 0; if (sessao) *sessao = 0; return 0; }
__attribute__((weak)) int celular_sessao_rede(void) { return 1; }
__attribute__((weak)) int celular_sessao_ip_mudou(void) { return 0; }
__attribute__((weak)) int celular_sessao_renovar(const char *pagina, const char *estado) { (void)pagina; (void)estado; return 0; }
__attribute__((weak)) int qr_marca_raio(int lado) { return lado > 0 ? lado / 32 : 0; }
__attribute__((weak)) int teclado_painel_furo(float *x, float *y, float *w, float *h) {
  if (x) *x = 0; if (y) *y = 0; if (w) *w = 0; if (h) *h = 0;
  return 0;
}
__attribute__((weak)) void teclado_perfis_abrir(const char *valor, int max, int novo) { (void)valor; (void)max; (void)novo; }
__attribute__((weak)) void juntosui_desenhar_relogio(float x, float y, float a) { (void)x; (void)y; (void)a; }
__attribute__((weak)) void sessao_convidado_comecar(void) {}
__attribute__((weak)) void sessao_convidado_cancelar(void) {}
