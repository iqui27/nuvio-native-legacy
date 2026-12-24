"""Exercita o trecho real de senseui_evento com efeitos externos simulados.
Uso: python3 teste_voltar.py /caminho/do/repositorio/src
"""
from pathlib import Path
import subprocess,sys,tempfile
src=Path(sys.argv[1]).resolve()
s=(src/'senseui.c').read_text()
a=s.index('  if (k == SDLK_BACKSPACE && S.frase[0])',s.index('void senseui_evento('))
anchor=s.find('  // O7: pergunta local',s.index('void senseui_evento('),a)
b=s.index('  // O7-01: no mostrador',a)
branch=s[anchor if anchor!=-1 else a:b]
c=r'''
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "teclavoltar.h"
enum { SENSE_EST_LIVRE, SENSE_EST_PENSANDO, SENSE_EST_PRONTO, SENSE_EST_ERRO, TARG_INPUT };
enum { OVERLAY_NENHUM, OVERLAY_CONFIRMA };
enum { SP_NADA, SP_RESUMO };
static int daDock, voltarDock, recolhida, pergunta, pilha, limpezas;
static float duracaoA;
static struct { int est, aberta, foco, nTargs, overlay, daPausa, pausa; float alpha; char frase[64], parcial[64]; struct {int tipo;} targs[1]; } S;
static int cenaGuiada(void){return pergunta;}
static int senseacao_guiada_pode_voltar(void){return pilha>0;}
static void pedirGuiada(const char *x){assert(!strcmp(x,"escolha guiada|voltar")); --pilha;}
static void senseui_fechar(void){S.aberta=daDock=0;}
static void acionarTarget(int i){(void)i;S.overlay=OVERLAY_NENHUM;}
static void pararVozSeAtiva(void){}
static void psIr(int cena){S.pausa=cena;S.est=SENSE_EST_LIVRE;}
static void senseacao_limpar(void){++limpezas;}
static void apagarUltimoCharUtf8(char *x){x[strlen(x)-1]=0;}
static void evento(SDL_Event *e){
  SDL_Keycode k=e->key.keysym.sym;
''' + branch + r'''
}
static void iniciar(int dock,int passos){
  daDock=dock; pilha=passos; pergunta=1; voltarDock=recolhida=limpezas=0;
  S.est=SENSE_EST_PRONTO; S.aberta=1; S.alpha=1; S.nTargs=1;
  S.foco=S.targs[0].tipo=0; S.overlay=S.daPausa=S.pausa=0; strcpy(S.frase,"abc");
}
int main(void){
 SDL_Keycode teclas[]={SDLK_ESCAPE,SDLK_AC_BACK,SDLK_BACKSPACE,SDLK_DELETE,SDLK_UNKNOWN};
 for(int i=0;i<5;i++){
   SDL_Event ev={0}; ev.type=SDL_KEYDOWN;ev.key.keysym.sym=teclas[i];
   if(i==4)ev.key.keysym.scancode=(SDL_Scancode)NV_SCANCODE_BACK;
   for(int dock=0;dock<2;dock++){
     iniciar(dock,0);evento(&ev);
     assert(!recolhida && !S.aberta && voltarDock==dock && limpezas==1);
     iniciar(dock,2);ev.key.repeat=1;evento(&ev);ev.key.repeat=0;
     assert(pilha==2 && S.aberta);
     evento(&ev);assert(pilha==1 && S.aberta && !limpezas);
     evento(&ev);assert(!pilha && S.aberta && !limpezas);
     evento(&ev);assert(!S.aberta && !recolhida && voltarDock==dock);
   }
 }
 SDL_Event e={0};e.type=SDL_KEYDOWN;e.key.keysym.sym=SDLK_BACKSPACE;
 iniciar(1,0);S.targs[0].tipo=TARG_INPUT;evento(&e);assert(!strcmp(S.frase,"ab")&&S.aberta);
 e.key.keysym.sym=SDLK_ESCAPE;
 iniciar(0,0);pergunta=0;evento(&e);assert(recolhida&&!limpezas);
 iniciar(0,0);S.est=SENSE_EST_PENSANDO;evento(&e);assert(recolhida&&!limpezas);
 for(int est=SENSE_EST_PRONTO;est<=SENSE_EST_ERRO;est++){   /* aberto da pausa: a resposta volta ao resumo dela */
   iniciar(0,0);pergunta=0;S.est=est;S.daPausa=1;e.key.repeat=1;evento(&e);assert(!S.pausa&&S.frase[0]);
   e.key.repeat=0;evento(&e);
   assert(S.aberta&&S.pausa==SP_RESUMO&&S.est==SENSE_EST_LIVRE&&!S.frase[0]&&!recolhida);
 }
 iniciar(0,0);pergunta=0;S.est=SENSE_EST_PENSANDO;S.daPausa=1;evento(&e);assert(!S.aberta&&recolhida);
 puts("O7 OK: 5 teclas, 2 origens, pilha, repeticao, edicao, resposta e espera");
}
'''
with tempfile.TemporaryDirectory() as t:
 path=Path(t)/'voltar.c'
 path.write_text(c)
 flags=['-I/opt/homebrew/include/SDL2','-I/usr/local/include/SDL2','-I/usr/include/SDL2']
 includes=['-I'+str(Path(f[2:]).parent) for f in flags if f.startswith('-I')]
 exe=Path(t)/'test'
 subprocess.run(['cc','-std=gnu11','-I'+str(src),*flags,*includes,str(path),'-o',str(exe)],check=True)
 subprocess.run([str(exe)],check=True,cwd=t)
