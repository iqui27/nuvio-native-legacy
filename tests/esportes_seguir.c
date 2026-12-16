/* Follow persistence uses real disk storage and a second process on restart. */
#define _POSIX_C_SOURCE 200809L
#include "../src/esportes.c"
#include "lembrete.h"
#include "dados.h"
#include "rede.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static int profile=1, providerState;
static time_t providerStart;
static int requests;
static uint64_t generation=1;
uint64_t perfis_sessao_geracao(void){return generation;}
int perfis_sessao_atual(uint64_t s){return s==generation;}
int perfis_ativo(void){return profile;}
const char *sessao_usuario(void){return "follow-proof";}
int ajustes_idioma(void){return 1;}
char *rede_baixar_medido_controle(const char *u,int s,const char *const *h,const RedeControle *c,RedeMedida *m){
  (void)s;(void)h;(void)c;
  if(!providerStart){m->status=503;return NULL;}
  requests++;
  /* ESPN ignores event= on scoreboards: the off-date target is absent. */
  if(strstr(u,"/scoreboard?")){
    m->status=200;return strdup("{\"events\":[{\"id\":\"unrelated-today\",\"name\":\"Other game\",\"date\":\"2026-10-29T20:00Z\"}]}");
  }
  assert(strstr(u,"/soccer/bra.1/summary?event=game-1&"));
  char date[40],json[1400];struct tm tm;gmtime_r(&providerStart,&tm);strftime(date,sizeof date,"%Y-%m-%dT%H:%M:%SZ",&tm);
  /* Real summary shape: no events array, header name/date, or competition venue. */
  snprintf(json,sizeof json,"{\"gameInfo\":{\"venue\":{\"fullName\":\"Updated stadium\"}},\"header\":{\"id\":\"game-1\",\"competitions\":[{\"id\":\"game-1\",\"date\":\"%s\",\"status\":{\"type\":{\"state\":\"pre\",\"name\":\"%s\"}},\"competitors\":[{\"team\":{\"id\":\"fla\",\"displayName\":\"Flamengo\"}},{\"team\":{\"id\":\"pal\",\"displayName\":\"Palmeiras\"}}]}]}}",date,providerState?"STATUS_CANCELED":"STATUS_SCHEDULED");
  m->status=200;return strdup(json);
}
static void drain(void){
  for(int i=0;esportes_favoritos_carregando()&&i<5000;i++){
    esportes_passo();struct timespec t={0,1000000};nanosleep(&t,NULL);
  }
  assert(!esportes_favoritos_carregando());
}
void esportes_seguir_lembretes(void);
static EspEvento game(void){
  EspEvento e={0};strcpy(e.id,"game-1");strcpy(e.modalidade,"soccer");strcpy(e.ligaId,"bra.1");
  strcpy(e.liga,"Brasileirão");strcpy(e.local,"Stadium | Main\nGate");
  strcpy(e.participantes[1].nome,"Palmeiras");e.nEmissoras=1;strcpy(e.emissoras[0],"ESPN");
  strcpy(e.nome,"Flamengo × Palmeiras");e.inicio=time(NULL)+3600;e.fim=e.inicio+7200;
  e.nParticipantes=2;strcpy(e.participantes[0].id,"fla");strcpy(e.participantes[0].nome,"Flamengo");strcpy(e.participantes[1].id,"pal");return e;
}
int main(int argc,char **argv){
  assert(argc==3);assert(!setenv("NUVIO_DADOS",argv[1],1));dados_iniciar(argv[1]);esportes_abrir_sessao();EspEvento e=game();
  if(!strcmp(argv[2],"game-write")){
    assert(esportes_seguir_jogo(&e,1));return 0;
  }
  if(!strncmp(argv[2],"stale-",6)){
    assert(esportes_segue_jogo(&e));
    /* Both loaded surfaces retain a scheduled snapshot while summary refreshes. */
    eventos=calloc(1,sizeof *eventos);assert(eventos);
    eventos[0]=*esportes_jogo_seguido(0);nEventos=1;
    catalogo=calloc(1,sizeof *catalogo);assert(catalogo);nCatalogo=1;
    rowCache[0].linha=0;rowCache[0].n=1;
    rowCache[0].eventos=calloc(1,sizeof *eventos);assert(rowCache[0].eventos);
    rowCache[0].eventos[0]=eventos[0];
    esportes_seguir_lembretes();assert(lembrete_n()==1);
    providerStart=eventos[0].inicio+86400;
    providerState=!strcmp(argv[2],"stale-cancel");
    drain();assert(requests==1);
    esportes_seguir_lembretes();
    if(providerState){
      assert(!lembrete_n());
      esportes_seguir_lembretes();assert(!lembrete_n());
    }else{
      assert(lembrete_n()==1&&lembrete_item(0)->ini==providerStart);
    }
    /* A later publication of an older fetch must not replace the refresh. */
    EspJob older={0};older.eventos=eventos;older.n=1;
    atualizarSeguidos(&older);
    assert(esportes_jogo_seguido(0)->inicio==providerStart);
    assert(esportes_jogo_seguido(0)->estado==(providerState?3:0));
    /* A genuinely newer provider snapshot may reschedule/reinstate the game. */
    eventos[0].obtido=esportes_jogo_seguido(0)->obtido+1;
    eventos[0].inicio=providerStart+3600;eventos[0].fim=eventos[0].inicio+7200;
    atualizarSeguidos(&older);esportes_seguir_lembretes();
    assert(lembrete_n()==1&&lembrete_item(0)->ini==eventos[0].inicio);
    puts("PASS stale loaded event/catalog snapshots versus refreshed summary");return 0;
  }
  if(!strncmp(argv[2],"game-",5)){
    assert(!esportes_favoritos_times()&&esportes_segue_jogo(&e));
    const EspEvento *saved=esportes_jogo_seguido(0);assert(saved);
    if(!strcmp(argv[2],"game-restart")){
      assert(saved->nParticipantes==2&&!strcmp(saved->participantes[1].nome,"Palmeiras"));
      assert(!strcmp(saved->liga,e.liga)&&!strcmp(saved->local,e.local));
      assert(saved->nEmissoras==1&&!strcmp(saved->emissoras[0],"ESPN"));
      esportes_seguir_lembretes();assert(lembrete_n()==1&&lembrete_item(0)->ini==saved->inicio);
    }else{
      esportes_seguir_lembretes();assert(lembrete_n()==1);
      providerStart=saved->inicio+86400;
      drain();assert(requests==1);
      saved=esportes_jogo_seguido(0);assert(saved->inicio==providerStart&&!strcmp(saved->local,"Updated stadium"));
      assert(saved->nParticipantes==2&&!strcmp(saved->participantes[0].nome,"Flamengo"));
      esportes_seguir_lembretes();assert(lembrete_n()==1&&lembrete_item(0)->ini==providerStart);
      uint64_t fetched=saved->obtido;assert(fetched);
      generation++;esportes_abrir_sessao();
      saved=esportes_jogo_seguido(0);assert(saved&&saved->inicio==providerStart&&saved->obtido==fetched);
      lembrete_carregar(profile);assert(lembrete_n()==1&&lembrete_item(0)->ini==providerStart);
      providerState=1;esportes_pedir_favoritos(1);drain();
      assert(esportes_jogo_seguido(0)->estado==3);
      esportes_seguir_lembretes();assert(!lembrete_n());
    }
    puts("PASS game-only restart/provider refresh/reminders");return 0;
  }
  if(!strcmp(argv[2],"write")){
    assert(!esportes_segue_evento(&e));
    assert(esportes_seguir_time(&e,0,1));assert(esportes_seguir_time(&e,0,1));
    assert(esportes_favoritos_times()==1&&esportes_segue_time(&e,0));
    assert(esportes_seguir_jogo(&e,1));assert(esportes_seguir_jogo(&e,1));
    assert(esportes_jogos_seguidos_n()==1&&esportes_segue_jogo(&e));
  }else{
    assert(esportes_segue_time(&e,0)&&esportes_segue_jogo(&e));
    assert(esportes_segue_evento(&e));EspEvento other=e;strcpy(other.id,"other");
    assert(esportes_segue_evento(&other));strcpy(other.participantes[0].id,"other");assert(!esportes_segue_evento(&other));
    profile=2;generation++;esportes_abrir_sessao();
    assert(!esportes_segue_evento(&e)&&!esportes_jogos_seguidos_n());
    esportes_seguir_lembretes();assert(!lembrete_n());
    profile=1;generation++;esportes_abrir_sessao();
    esportes_seguir_lembretes();assert(lembrete_n()==1);
    esportes_seguir_lembretes();assert(lembrete_n()==1);
    assert(lembrete_item(0)->ini==esportes_jogo_seguido(0)->inicio);
    lembrete_ajustar(0,e.inicio+600,e.fim+600);esportes_seguir_lembretes();
    assert(lembrete_item(0)->ini==e.inicio+600); /* Stored snapshot must not undo a provider update. */
    /* Force the real atomic writer to fail by making dados_dir() read-only
     * (dados.c uses randomized .tmp.<hex> paths for loose files). */
    assert(!chmod(dados_dir(),0500));
    assert(!esportes_seguir_jogo(&e,0)&&esportes_segue_jogo(&e));
    assert(!esportes_seguir_time(&e,0,0)&&esportes_segue_time(&e,0));
    assert(!chmod(dados_dir(),0700));
    assert(esportes_seguir_time(&e,0,0));assert(!esportes_segue_time(&e,0)&&esportes_segue_evento(&e));
    assert(esportes_seguir_jogo(&e,0));assert(!esportes_segue_evento(&e));
    esportes_seguir_lembretes();assert(!lembrete_n());
    generation++;esportes_abrir_sessao();assert(!esportes_segue_evento(&e));
    e.participantes[0].id[0]=0;assert(!esportes_seguir_time(&e,0,1));
    e.id[0]=0;assert(!esportes_seguir_jogo(&e,1));
    /* Same game ID across distinct competitions must stay isolated by identity. */
    {
      EspEvento a=game(), b=game();
      strcpy(b.ligaId,"eng.fa"); strcpy(b.liga,"FA Cup");
      assert(esportes_seguir_jogo(&a,1));
      assert(esportes_segue_jogo(&a) && !esportes_segue_jogo(&b));
      assert(esportes_seguir_jogo(&b,1));
      assert(esportes_segue_jogo(&a) && esportes_segue_jogo(&b));
      assert(esportes_seguir_jogo(&a,0));
      assert(!esportes_segue_jogo(&a) && esportes_segue_jogo(&b));
      assert(esportes_seguir_jogo(&b,0));
      assert(!esportes_segue_jogo(&b));
    }
    EspParticipante teams[4];
    const char *json="{\"sports\":[{\"leagues\":[{\"teams\":[{\"team\":{\"id\":\"fla\",\"displayName\":\"Flamengo\"}},{\"team\":{\"id\":\"pal\",\"displayName\":\"Palmeiras\"}}]}]}]}";
    assert(esportes_times_ler(json,teams,4)==2&&!strcmp(teams[1].nome,"Palmeiras"));
  }
  puts("PASS follow persistence, restart, profile isolation, filter, reminders and roster");return 0;
}
