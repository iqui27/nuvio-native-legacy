#include "gfx.h"
#include "fileiras.h"
#include "ctxmenu.h"
#include "juntosui.h"
#include "ilha.h"
#include "juntosproto.h"
#include "juntos.h"
#include "menu.h"
#include "teclado.h"
#include <stddef.h>

#define W __attribute__((weak))
W void app_roteiro_tocar(const char *url) { (void)url; }
W int ctx_abrir_listas_item(const CatItem *t) { (void)t; return 0; }
W int ctx_listas_disponivel_item(const CatItem *t) { (void)t; return 0; }
W void ctx_painel_ancora(GfxRect r) { (void)r; }
W int ctx_pediu_abrir_painel(void) { return 0; }
W int ctx_pediu_lista_compartilhar(void) { return 0; }
W int ctx_pediu_lista_opcoes(void) { return 0; }
W void f10_streams_sala_bloco_desenhar(float x,float y,float w,float a){(void)x;(void)y;(void)w;(void)a;}
W float f10_streams_sala_bloco_h(void){return 0.0f;}
W void f10_streams_sala_retornar_foco(void){}
W void fil_kit_carregado(int p,const char*j,size_t t){(void)p;(void)j;(void)t;}
W int fil_kit_corresponde(int p,const char*j,size_t t){(void)p;(void)j;(void)t;return 0;}
W int fil_lote_executar(int(*fn)(void*),void*c){return fn?fn(c):0;}
W void fil_mostrar(const char*k){(void)k;}
W int fil_perfil_trancado(int p){(void)p;return 0;}
W int fil_reconciliar_prefixos(const FilRemapeamento*m,int n,int pk,int gs,DadosPersistir p,void*c){(void)m;(void)n;(void)pk;(void)gs;(void)p;(void)c;return 0;}
W int fil_renomear_chaves(const char*const*a,const char*const*d,int n,DadosPersistir p,void*c){(void)a;(void)d;(void)n;(void)p;(void)c;return 0;}
W int gfx_arte_cb(GLuint a,float b,float c,GLuint d,float e,float f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 0;}
W void gfx_arte_cover_pb(GfxRect r,GLuint t,float ta,float rp,int st,float pb,float a){(void)r;(void)t;(void)ta;(void)rp;(void)st;(void)pb;(void)a;}
W void gfx_cascata(float a,float b,float c,float d){(void)a;(void)b;(void)c;(void)d;}
W void gfx_degrade_radial(GfxRect r,float a,float b,float c,float d,int n,const float*p,const unsigned*q){(void)r;(void)a;(void)b;(void)c;(void)d;(void)n;(void)p;(void)q;}
W int gfx_fundo_fixo(GLuint t,float a,int v,void(*p)(GLuint,float,int)){(void)t;(void)a;(void)v;(void)p;return 0;}
W int gfx_sense_fluxo(GfxRect r,float a,float b,int c,float d){(void)r;(void)a;(void)b;(void)c;(void)d;return 0;}
W int gfx_sense_material(GfxRect r,float a,int b,float c,float d,float e,float f){(void)r;(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;return 0;}
W int gfx_veus_cb(const GfxVeuCb*a,const GfxVeuCb*b,int c,float d){(void)a;(void)b;(void)c;(void)d;return 0;}
W void home_fm1_iniciar(const char*k){(void)k;}
W int ilha_aviso_abrir(void){return 0;}
W GfxRect ilha_relogio_repouso(void){return (GfxRect){0,0,0,0};}
W int jsp_moderar(char*b,size_t n,const char*a,const char*q){(void)b;(void)n;(void)a;(void)q;return 0;}
W void juntos_registrar_diario(void){}
W void menu_avatar_d21(float x,float y,float s,float a){(void)x;(void)y;(void)s;(void)a;}
W int perfis_sessao_tentar(uint64_t g){(void)g;return 0;}
W void teclado_segredo(int l){(void)l;}
