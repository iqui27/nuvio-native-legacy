#ifndef NV_BUILD_COMPAT_H
#define NV_BUILD_COMPAT_H
#include <SDL2/SDL.h>
#include <stddef.h>
#include <stdint.h>
#include "catalogo.h"
#include "streams.h"
#include "partes.h"
#include "fontevolta.h"
#include "debrid.h"
int player_tocou_real(double *pos);
int player_recomeco_ativo(void);
void player_duck_conquista(float db);
int player_proximo_do_concluido(const char *alvo);
int stream_verificar_indice_sessao(int indice, uint64_t sessao);
int stream_partes_escolheu_marca(int *fonte, PartesLista *lista, int *k, unsigned *marca);
void stream_folha_marca(unsigned marca);
int fontepref_tocando_semear(const char *id);
int sessao_convidado(void);
int detail_copia_obra(CatItem *saida);
void audioext_retomar(const char *url, const char *cabecalhos, const char *nome, const char *idioma, int faixa, int offsetMs, int velocidadePpm);
void audioext_definir_memoria_arquivo(char *(*ler)(const char *), int (*gravar)(const char *, const char *), int (*apagar)(const char *));
void resolver_abrir_escolha(void);
void central_ao_segurar(void (*fn)(void));
void dormiu_definir_ativo(int ativo);
void detail_ok_cancelar(void);
int detail_ok_tecla_armada(void);
void rewatchui_confirmar_soltar_ok(void);
void detmais_soltar_ok(void);
int menu_pediu_relogio(void);
int detail_pediu_estilo_pagina(void);
int detail_pediu_assistido_intencao(char *id, size_t idN, char *tipo, size_t tipoN, int *marcar);
int cat_salvar_progresso_id(const char *id, const char *tipo, double pos, double dur, int temporada, int episodio, int concluido);
int vertudo_tomar_titulo_tmdb(int indice);
const char *farol_conserto_frase_acao(int acao);
void player_registrar_erro_farol_silencioso(void);
int farol_conserto_acao_automatica(int acao);
int juntosui_pediu_escolher_grupo(void);
void juntos_marcar_sem_fonte(void);
int juntos_pediu_trocar_fonte(void);
void recomenda_resenhas_pedir(const char *imdb);
int detail_pediu_alvo_travado_obra(char *id, size_t idN, char *tipo, size_t tipoN, int *temporada, int *episodio, unsigned *ciclo);
int detail_ancorar_obra(const char *id, const char *tipo);
int player_concluiu_assistido(void);
void central_segurar_cor_sense(int ativo);
void detail_selecionar_episodio(int temporada, int episodio);
void resolver_abrir_diagnostico(void);
int amigosfil_pediu_adicionar(void);
int amigoperfil_pediu_juntos(char *id, size_t idN);
void juntosui_abrir_folha_amigos(int indice, int temporada, int episodio, const char (*amigos)[96], int n);
void juntosui_abrir_codigo(void);
int amigoperfil_pediu_trava(char *id, size_t idN);
int spainel_pediu_grupo(void);
int spainel_pediu_sense(int *arg);
void explorar_abrir_sense(int modo, int arg);
int spainel_sense_comparar_indices(int *indices, int max);
void biblioteca_abrir_da_home(int fonte, int ordem, int overlay);
int explorar_pediu_abrir_ep(int *indice, int *temporada, int *episodio);
int biblioteca_pediu_trakt(void);
int biblioteca_pediu_mdblist(void);
int biblioteca_pediu_explorar(void);
int cat_episodio_existe(int indice, const char *imdb, int temporada, int episodio);
int player_pediu_sense(void);
void juntos_cancelar_preparo(void);
void player_desistir_fonte(void);
int ctx_pediu_reproduzir(int *indice);
int vertudo_pediu_reproduzir(void);
void home_sob_menu(int ativo);
int homekit_consumir_aviso(char *dst, size_t n);
int ctx_cobre_ilha(void);
int home_cobre_ilha(void);
int home_sair_modal_aberto(void);
void home_sair_modal_desenhar(unsigned agora);
int farolconsentui_visivel(void);
int detail_cobre_ilha(void);
int juntosui_cobre_ilha(void);
void senseui_encerrar(void);
int debrid_definir_chave_local_se_atual(int servico, const char *chave, unsigned *geracao);
int parear_codigo_d64(const char *codigo);
int parear_rede_d64_restante(void);
void rede_fio_fechar(void);
int rede_torbox_em_voo(int *pico);
void ajustes_abrir_byok_editor(void);
void ajustes_abrir_no_estilo_pagina(void);
void ajustes_abrir_no_gosto(void);
int ajustes_dormiu(void);
int ajustes_leg_queimar(void);
int ajustes_segurar_ilha(void);
int ajustes_tb_pro(void);
void farol_gosto_atualizado_fundo(void);
void plrilha_hora_atual(char *h, size_t n);
void reacao_nota_sincronizar(const char *imdb, int nota);
int simkl_nota_vinculo(int perfil, char *out);
int simkl_nota_conta(int perfil, const char *vinculo, char *out, size_t tam);
int trakt_nota_vinculo(int perfil, char *out);
int trakt_nota_conta(int perfil, const char *vinculo, char *out, size_t tam);
void sensebyok_esquecer_tudo(void);
void senseregras_apagar_perfil(int perfil);
void senseregras_esquecer(void);
void sensesofa_reavaliar(void);
int debrid_tb_sessao_atual(uint64_t sessao);
void debrid_tb_redigir(char *texto);
char *debrid_tb_api_get_com_chave(const char *rota, int prazo, int *status, const char *chave);
int debrid_tb_em_cache_com_chave(const char *hash, const char *chave);
int debrid_tb_apagar_com_chave(int item, const char *chave);
int debrid_tb_adicionar_com_chave(const char *hash, const char *chave);
int debrid_tb_chave_sessao(char *dst, size_t n, uint64_t *sessao);
int celular_sessao_rede(void);
int celular_sessao_ip_mudou(void);
int celular_sessao_renovar(const char *pagina, const char *estado);
int qr_marca_raio(int lado);
int teclado_painel_furo(float *x, float *y, float *w, float *h);
void teclado_perfis_abrir(const char *valor, int max, int novo);
void juntosui_desenhar_relogio(float x, float y, float a);
#endif
