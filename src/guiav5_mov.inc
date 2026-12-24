/* MOVIMENTO NUVIO nas telas de entrada da TV ao vivo (prancha T35).
 * Molas de motion_nuvio.h. O destaque nunca viaja: cada peca acende, cresce e
 * apaga no proprio lugar. Com movimento reduzido tudo vai direto ao fim e so a
 * opacidade anda, em 120 ms. */
#include "motion_nuvio.h"
static char mn_tela[48],mn_velha[48];
static float mn_ms=1e4f,mn_sai_ms=1e4f;     /* desde a troca; desde a saida da tela velha */
static NvMola mn_w,mn_h;static int mn_ilha_ok;
static int mn_saindo;                       /* desenhando o conteudo que sai */
static int mn_i,mn_fixo;                    /* item da cascata; 1: a proxima peca nao entra em cascata */
static float mn_og=1;
static unsigned mn_q;
static int mn_red(void){return gv_reduzir_movimento();}
static float mn_critica(float w,float ms){float t=w*ms/1000;return ms<=0?0:1-(1+t)*expf(-t);}
/* 0..1 do item i da cascata, `ms` depois de a tela nascer. */
static float mn_chega(float ms,int i){
  float x=mn_red()?anim_clamp(ms/NV_MV_REDUZIDO_MS,0,1):mn_critica((NV_MV_CHEGAR).w,ms-nv_cascata_ms(i));
  return x>.995f?1:x;
}
static float mn_sai(float ms){
  float x=mn_red()?1-anim_clamp(ms/NV_MV_REDUZIDO_MS,0,1):1-mn_critica((NV_MV_SAIR).w,ms);
  return x<.01f?0:x;
}
/* Foco, chegada lateral e toque de cada peca. So quem se move ocupa vaga. */
#define MN_PECAS 48
static struct{const void *dono;int id,usa;unsigned q;NvMola f,x,t;}mn_p[MN_PECAS];
static int mn_acha(const void *dono,int id,int cria){
  int livre=-1;
  for(int i=0;i<MN_PECAS;i++){
    if(mn_p[i].usa&&mn_p[i].dono==dono&&mn_p[i].id==id)return i;
    if(!mn_p[i].usa||gfx_quadro_n-mn_p[i].q>12u)livre=i;
  }
  if(!cria||livre<0)return -1;
  memset(&mn_p[livre],0,sizeof mn_p[0]);
  mn_p[livre].usa=1;mn_p[livre].dono=dono;mn_p[livre].id=id;mn_p[livre].q=gfx_quadro_n-1;
  mn_p[livre].f=nv_mola(0,NV_MV_FOCO);mn_p[livre].x=nv_mola(0,NV_MV_LIMITE);mn_p[livre].t=nv_mola(1,NV_MV_TOQUE);
  return livre;
}
/* 0..1 da luz do foco; passa do ponto na escala, nunca na cor. */
static float mn_foco(int id,int foc,float *esc,float *dx){
  *esc=1;*dx=0;
  if(id<0)return 0;
  const void *dono=gv_ff_dono(id);
  if(mn_saindo)return 0;
  int k=mn_acha(dono,id,foc);if(k<0)return foc?1:0;
  if(mn_p[k].q!=gfx_quadro_n){
    int nova=mn_p[k].f.alvo==0&&mn_p[k].f.x==0&&mn_p[k].f.v==0;
    if(foc&&mn_p[k].f.alvo<.5f){
      nv_mola_vai(&mn_p[k].f,1,NV_MV_FOCO);
      if(nova&&mn_ms<30)nv_mola_corta(&mn_p[k].f,1);   /* a tela abre com o foco aceso */
      else if(!mn_red()){mn_p[k].x.x=-NV_MV_FOCO_VEM*mn_dirx;nv_mola_vai(&mn_p[k].x,0,NV_MV_LIMITE);}
    }else if(!foc&&mn_p[k].f.alvo>.5f)nv_mola_vai(&mn_p[k].f,0,NV_MV_DESFOCO);
    int anda=nv_mola_anda(&mn_p[k].f,gv_dt,mn_red())|nv_mola_anda(&mn_p[k].x,gv_dt,mn_red())|nv_mola_anda(&mn_p[k].t,gv_dt,mn_red());
    mn_p[k].q=gfx_quadro_n;
    if(!anda&&!foc){mn_p[k].usa=0;return 0;}
  }
  *esc=mn_p[k].t.x;*dx=mn_p[k].x.x;
  return mn_p[k].f.x;
}
/* Aplica a pose da peca em `a`; mn_fim() devolve o desenho ao lugar. */
static void mn_ini(GfxRect a,float esc,float dx,float dy){
  float c=mn_saindo||mn_fixo?1:mn_chega(mn_ms,mn_i++);mn_fixo=0;
  mn_og=gfx_opacidade_grupo;gfx_opacidade_grupo=mn_og*c;
  if(mn_red())return;
  if(c<1){esc*=NV_MV_ENTRA_ESC+(1-NV_MV_ENTRA_ESC)*c;dy+=(1-c)*NV_MV_ENTRA_Y;}
  if(mn_saindo)dy+=NV_MV_SAI_Y*(1-mn_sai(mn_sai_ms));
  if(esc!=1||dx!=0||dy!=0)gfx_transformar(a.x+a.w*.5f,a.y+a.h*.5f,esc,dx,dy);
}
static void mn_fim(void){gfx_sem_transformar();gfx_opacidade_grupo=mn_og;}
/* Peca que cresce no foco (botao, tecla, cartao). Devolve a luz, 0..1. */
static float mn_objeto(int id,GfxRect a,float escala,float vizinho){
  float t,dx,f=mn_foco(id,nav<0&&focus==id&&!sem_foco,&t,&dx);
  mn_ini(a,(1+(escala-1)*f)*t,dx+vizinho,-NV_MV_FOCO_LIFT*f);
  return anim_clamp(f,0,1);
}
/* Quanto a peca `id` ocupa do foco, sem avancar nada: os vizinhos leem daqui. */
static float mn_luz(int id){int k=mn_acha(gv_ff_dono(id),id,0);return k<0||mn_red()?0:mn_p[k].f.x;}

/* --- texto que troca no mesmo lugar --------------------------------------------- */
typedef struct{char novo[400],velho[400];float ms;int usado;unsigned q;}MnTexto;
static float mn_texto_passo(MnTexto *t,const char *s){
  if(t->q!=gfx_quadro_n){
    if(gfx_quadro_n-t->q>12u)t->usado=0;
    t->ms+=gv_dt*1000;t->q=gfx_quadro_n;
    if(!t->usado){snprintf(t->novo,sizeof t->novo,"%s",s);t->velho[0]=0;t->ms=0;t->usado=1;}
    else if(strcmp(t->novo,s)){snprintf(t->velho,sizeof t->velho,"%s",t->novo);snprintf(t->novo,sizeof t->novo,"%s",s);t->ms=0;}
  }
  return t->ms;
}
static void mn_texto(MnTexto *t,const char *s,void (*pinta)(const char *,float)){
  float ms=mn_texto_passo(t,s),og=gfx_opacidade_grupo,y=mn_red()?0:12;
  float n=mn_red()?anim_clamp(ms/NV_MV_REDUZIDO_MS,0,1):mn_critica((NV_MV_TEXTO).w,ms),v=mn_red()?1-n:1-mn_critica(26,ms);
  if(n>.995f)n=1;
  if(v>.01f&&t->velho[0]){gfx_opacidade_grupo=og*v;pinta(t->velho,-y*(1-v));}
  gfx_opacidade_grupo=og*n;pinta(s,y*(1-n));gfx_opacidade_grupo=og;
}

/* --- OK: a peca afunda e a acao roda aos 130 ms ----------------------------------- */
static struct{int id;Uint32 em;char tela[48];}mn_ok={-1,0,""};
static void mn_ok_rodar(void){
  int id=mn_ok.id;mn_ok.id=-1;
  if(id<0||strcmp(mn_ok.tela,screen))return;
  focus=id;if(gv_is(screen))gv_activate();else activate(id);
}
static void mn_afunda(int id){
  int k=mn_acha(gv_ff_dono(id),id,1);
  if(k>=0&&!mn_red()){mn_p[k].t.x=NV_MV_TOQUE_ESC;mn_p[k].t.v=0;nv_mola_vai(&mn_p[k].t,1,NV_MV_TOQUE);}
}
static void mn_tocar(int id){
  mn_afunda(id);
  mn_ok.id=id;mn_ok.em=SDL_GetTicks();snprintf(mn_ok.tela,sizeof mn_ok.tela,"%s",screen);
  if(mn_red())mn_ok_rodar();
}
static void mn_ok_passo(void){if(mn_ok.id>=0&&SDL_GetTicks()-mn_ok.em>=NV_MV_TOQUE_MS)mn_ok_rodar();}
