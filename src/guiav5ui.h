#ifndef NV_GUIAV5UI_H
#define NV_GUIAV5UI_H
#include <SDL2/SDL.h>
#include "catalogo.h"
#include "guiav5.h"
#include "esportes.h"
/* Optional espseguir slot; NULL removes the Follow action. */
void g5ui_sports_follow(void (*action)(const EspEvento *),int (*state)(const EspEvento *));
void g5ui_open(const char *screen);
void g5ui_close(void);
void g5ui_forget(void);
void g5ui_remove_source(void); // Active profile only; retain the setup page and parental rules.
int g5ui_active(void);
void g5ui_focar_canal(const char *id);   /* the channel on air takes the page focus */
int g5ui_camada_bloqueante(void);
int g5ui_cobre_ilha(void);
int g5ui_digitando(void);   /* 1 no passo dos dados do provedor, na TV */   /* 1: ilha global waits under the guide's own island */
int g5ui_event(const SDL_Event *e);
void g5ui_update(void);
int g5ui_draw(void);
int g5ui_changed(void);
const char *g5ui_play_cabecalhos(void);   /* headers of the last g5ui_play URL ("" = none) */
int g5ui_pediu_ajustes_tv(void);    /* the live TV page of the app settings (consumes) */
int g5ui_pediu_minha_noite(void);   /* "Minha noite" chip (consumes) */
int g5ui_livetv_diag_requested(char *canal, size_t n);
int g5ui_play(CatItem *item, char *url, size_t cap);
/* F05 V-19: abre a Folha Fontes (streams.c, modo VOD/VM13) para um filme ou,
 * na serie, um episodio; a guia pinta o contexto por baixo. A lista de fontes
 * do alvo ja deve estar no streams.c (stream_definir_alvo/lista). */
void g5ui_fontes_vod(const G5Item *titulo, const G5Item *ep);
int g5ui_fontes_vod_atual(void);
/* O contexto do titulo por tras da Folha Fontes do VOD (V-19), para a rota
 * do app em que o player esta na frente e o Guia nao e desenhado. */
void g5ui_fontes_vod_fundo(void);
/* O id do episodio de addon como publicado ("tmdb:1399:12:34") quando traz o
 * par T:E inteiro; "" nos demais. Vale ate o proximo g5ui_play. */
const char *g5ui_play_alvo(void);
/* 1 quando o item devolvido pelo ultimo g5ui_play nasceu de Recomecar no
 * Continuar assistindo do Guia. O app aplica player_recomecar na abertura. */
int g5ui_play_recomecar(void);
int g5ui_channel_allowed(const char *id, const char *name, const char *group, const char *source);
int g5ui_check_channel(const CatItem *item);
// PIN ja conferido pela lista do player (O-25): libera so este canal por `segundos`.
void g5ui_liberar_canal(const char *id,const char *source,int segundos);
int g5ui_channel_hidden(const char *id,const char *name,const char *group,const char *source);
int g5ui_live(const char *id, char *url, size_t cap);
int g5ui_multiview_channel(CatItem *item);
/* M-11: abre o Multiview ja com estes jogos, o do ar no quadro principal. */
struct CanalListaJuntos;
void g5ui_multiview_jogos(const struct CanalListaJuntos *j);
int g5ui_preview_sem_som(void);
int g5ui_m3u_channels(G5Item *out, int cap);
const char *g5ui_xmltv(void);
int g5ui_provider_epg(void);
void g5ui_multiview_rect(float *x,float *y,float *w,float *h);
/* CANAIS PELO COMPANION. _lista escreve ["id","nome",oculto,numero],... a partir
 * de `de`, na ordem do Guia, e devolve o total. _aplicar grava um lote do editor
 * remoto (edremoto_aplicar_lote) na hora. So o que o perfil pode ver. */
int g5ui_celular_lista(int de,char *dst,size_t cap);
int g5ui_celular_aplicar(const char *lote);

#endif
