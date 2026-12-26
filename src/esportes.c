#define _POSIX_C_SOURCE 200809L
#include "esportes.h"
#include "esportesnoticias.h"
#include "dados.h"
#include "perfis.h"
#include "sessao.h"
#include "perfisessao.h"
#include "rede.h"
#include "idiomacod.h"
#include <ctype.h>
/* Keep the metadata worker independent of the graphics/settings headers. */
int ajustes_idioma(void);
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
  unsigned geracao;
  NvPerfilSessao perfil;
  int tipo, modalidade, atualizar, erro, n, dia, indice;
  EspLiga liga;
  EspLiga *ligas;
  EspEvento *eventos;
  EspNoticia *noticias;
  EspParticipante *times;
  EspClassif *classif;
  EspEstatistica *stats;
  EspLance *lances; int nLances;
  char url[500], arquivo[160], time[100], idioma[8];
} EspJob;
static EspLiga *ligas;
static EspEvento *eventos;
static int nLigas, nEventos, erro;
static EspNoticia noticias[ESP_MAX_NOTICIAS];
static int nNoticias, noticiasEstado, noticiasPedido;
static time_t noticiasDesde;
static EspJob *noticiasJob(void);
static EspClassif classif[ESP_MAX_CLASSIF];
static int nClassif, classifEstado, classifPedido, classifModalidade = -1, classifIdioma = -1;
static char classifLiga[80];
static time_t classifDesde;
static unsigned classifGeracao;
static EspJob *classifJob(void);
static EspEstatistica stats[ESP_MAX_STATS];
static int nStats, statsPedido, statsModalidade = -1, statsIdioma = -1;
static EspLance lances[ESP_MAX_LANCES];
static int nLances;
static char statsLiga[80], statsEventoId[100];
static time_t statsDesde;
static unsigned statsGeracao;
static EspJob *statsJob(void);
static int ocupadoTipo;
static unsigned geracao, revisao, desligados;
static char favoritos[128][200];
static int nFavoritos, fundoQualidade;
static EspEvento jogosSeguidos[64];
static int nJogosSeguidos, nTimes;
static EspParticipante *times;
static char (*ligasOcultas)[120];
static int nOcultas;
typedef struct { EspLiga liga; int modalidade; } EspFileira;
typedef struct { int linha, n, estado, dia, visivel; time_t desde, instante; unsigned uso; EspEvento *eventos; } EspRowCache;
static EspFileira *catalogo;
static int nCatalogo, catalogoAtivo, catalogoPreferido=-1, catalogoIdioma=-1, catalogoAtualizar;
static unsigned catalogoGeracao, catalogoFeitos, catalogoUso;
#ifndef ESP_FILEIRAS_CACHE
#define ESP_FILEIRAS_CACHE 16   /* a Agenda junta ligas de varios esportes */
#endif
static EspRowCache rowCache[ESP_FILEIRAS_CACHE];
static int eventosModalidade=-1, eventosIdioma=-1;
static char eventosLiga[80];
static EspRowCache *cacheLiga(int m,const char *id);
static void cacheEventos(const EspJob *j);
static void limparCatalogo(void);
static EspJob *catalogoJob(void);
static void catalogoPublicar(EspJob *j);
static NvPerfilSessao perfil;
static char arquivo[160];
static atomic_int pronto;
static int ocupado;
static EspJob *resultado, *fila;
static EspJob *resultadoFav, *filaFav;
static atomic_int prontoFav;
static int ocupadoFav, favoritoCursor, favoritoAtivo, favoritoAtualizar, erroFav, idiomaFav=-1;
static unsigned geracaoFav;
static time_t favoritosDesde;
static int favoritosCompleto;
static EspEvento *eventosFav;
static int nEventosFav;
static void favoritosPasso(void);
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

static unsigned hash(const char *s) {
  unsigned h = 2166136261u;
  for (; s && *s; s++) { h ^= (unsigned char)*s; h *= 16777619u; }
  return h;
}
static void soltar(EspJob *j) {
  if (!j) return;
  free(j->ligas); free(j->eventos); free(j->noticias); free(j->times);
  free(j->classif); free(j->stats); free(j->lances); free(j);
}
void esportes_cancelar(void) {
  geracao++;soltar(fila);fila=NULL;
  if(ocupadoFav||filaFav||favoritoAtivo)favoritosCompleto=0;
  geracaoFav++;soltar(filaFav);filaFav=NULL;favoritoAtivo=0;
  catalogoAtivo=0;catalogoGeracao++;noticiasPedido=0;
  classifPedido=0;classifGeracao++;statsPedido=0;statsGeracao++;
}
/* Encode text fields, preserving provider punctuation and line breaks. */
static int jogoCampos(EspEvento *e,char **fields,size_t *caps) {
  int n=0;
#define FIELD(v) do{fields[n]=(v);caps[n++]=sizeof(v);}while(0)
  FIELD(e->liga);FIELD(e->local);FIELD(e->cidade);FIELD(e->detalhe);FIELD(e->sessao);
  for(int i=0;i<ESP_MAX_PARTICIPANTES;i++){
    EspParticipante *p=&e->participantes[i];
    FIELD(p->id);FIELD(p->nome);FIELD(p->curto);FIELD(p->sigla);
    FIELD(p->logo);FIELD(p->pontos);FIELD(p->cor);FIELD(p->corAlternativa);
  }
  for(int i=0;i<ESP_MAX_EMISSORAS;i++)FIELD(e->emissoras[i]);
#undef FIELD
  return n;
}
void esportes_abrir_sessao(void) {
  NvPerfilSessao atual = nv_perfil_sessao_ler();
  if (arquivo[0] && atual == perfil) return;
  esportes_cancelar();limparCatalogo();free(ligasOcultas);ligasOcultas=NULL;nOcultas=0; perfil = atual; desligados = 0; nFavoritos = fundoQualidade = 0;
  free(ligas); ligas = NULL; free(eventos); eventos = NULL;
  free(times);times=NULL;nTimes=nJogosSeguidos=0;
  free(eventosFav);eventosFav=NULL;nEventosFav=erroFav=0;favoritosDesde=0;
  nLigas = nEventos = erro = nNoticias = noticiasEstado = 0;noticiasDesde=0; eventosModalidade=eventosIdioma=-1;eventosLiga[0]=0;
  nClassif = classifEstado = classifPedido = 0; classifModalidade = classifIdioma = -1; classifLiga[0] = 0; classifDesde = 0;
  nStats = statsPedido = 0; statsModalidade = statsIdioma = -1; statsLiga[0] = statsEventoId[0] = 0; statsDesde = 0;
  revisao++;
  snprintf(arquivo, sizeof arquivo, "esportes-%08x-p%d.txt", hash(sessao_usuario()), perfis_ativo());
  char *buf = dados_ler(arquivo), *salvar = NULL;
  if (!buf) return;
  int lastGame=-1;
  for (char *l = strtok_r(buf, "\n", &salvar); l; l = strtok_r(NULL, "\n", &salvar)) {
    if(!strncmp(l,"bg-quality=",11)) {int q=atoi(l+11);if(q>=0 && q<=2)fundoQualidade=q;}
    else if (!strncmp(l, "off=", 4)) desligados = (unsigned)strtoul(l + 4, NULL, 16);
    else if(!strncmp(l,"league-off=",11) && strlen(l+11)<120 && nOcultas<ESP_MAX_FILEIRAS) {
      void *novo=realloc(ligasOcultas,(size_t)(nOcultas+1)*sizeof *ligasOcultas);
      if(novo){ligasOcultas=novo;snprintf(ligasOcultas[nOcultas++],120,"%s",l+11);}
    }
    else if(!strncmp(l,"game=",5) && nJogosSeguidos<64) {
      lastGame=-1;EspEvento e={0};long long ini,fim;
      if(sscanf(l+5,"%31[^|]|%79[^|]|%99[^|]|%lld|%lld|%255[^\n]",e.modalidade,e.ligaId,e.id,&ini,&fim,e.nome)==6) {
        e.inicio=(time_t)ini;e.fim=(time_t)fim;
        if(e.fim>time(NULL)){lastGame=nJogosSeguidos;jogosSeguidos[nJogosSeguidos++]=e;}
      }
    }
    else if(!strncmp(l,"game-fetch=",11) && lastGame>=0)
      jogosSeguidos[lastGame].obtido=(uint64_t)strtoull(l+11,NULL,10);
    else if(!strncmp(l,"game-data=",10) && lastGame>=0) {
      EspEvento e=jogosSeguidos[lastGame];int used=0;
      if(sscanf(l+10,"%d|%d|%d|%n",&e.estado,&e.nParticipantes,&e.nEmissoras,&used)!=3 || !used || e.estado<0 || e.estado>3 || e.nParticipantes<0 || e.nParticipantes>ESP_MAX_PARTICIPANTES || e.nEmissoras<0 || e.nEmissoras>ESP_MAX_EMISSORAS)continue;
      char *fields[32];size_t caps[32];int n=jogoCampos(&e,fields,caps),i;
      char *p=l+10+used;
      for(i=0;i<n;i++) {
        char *end=strchr(p,'|');if(!end)break;
        size_t len=(size_t)(end-p)/2,k;
        if((end-p)%2 || len>=caps[i])break;
        for(k=0;k<len;k++){
          unsigned value;if(!isxdigit((unsigned char)p[k*2])||!isxdigit((unsigned char)p[k*2+1])||sscanf(p+k*2,"%2x",&value)!=1 || !value)break;
          fields[i][k]=(char)value;
        }
        if(k!=len)break;
        fields[i][len]=0;p=end+1;
      }
      if(i==n)jogosSeguidos[lastGame]=e;
    }
    else if (!strncmp(l, "fav=", 4) && strlen(l + 4) < sizeof favoritos[0] && nFavoritos < 128)
      snprintf(favoritos[nFavoritos++], sizeof favoritos[0], "%s", l + 4);
  }
  free(buf);
  if(nJogosSeguidos)esportes_pedir_favoritos(1);
}
static int gravar(void) {
  size_t cap=64+(size_t)nFavoritos*205+(size_t)nOcultas*135+(size_t)nJogosSeguidos*(640+2*sizeof(EspEvento));
  char *buf=calloc(1,cap);if(!buf)return 0;
  size_t usado=(size_t)snprintf(buf,cap,"off=%x\nbg-quality=%d\n",desligados,fundoQualidade);
  for(int i=0;i<nFavoritos;i++)usado+=(size_t)snprintf(buf+usado,cap-usado,"fav=%s\n",favoritos[i]);
  for(int i=0;i<nOcultas;i++)usado+=(size_t)snprintf(buf+usado,cap-usado,"league-off=%s\n",ligasOcultas[i]);
  for(int i=0;i<nJogosSeguidos;i++) {
    EspEvento *e=&jogosSeguidos[i];
    usado+=(size_t)snprintf(buf+usado,cap-usado,"game=%s|%s|%s|%lld|%lld|%s\n",e->modalidade,e->ligaId,e->id,(long long)e->inicio,(long long)e->fim,e->nome);
    usado+=(size_t)snprintf(buf+usado,cap-usado,"game-fetch=%llu\n",(unsigned long long)e->obtido);
    usado+=(size_t)snprintf(buf+usado,cap-usado,"game-data=%d|%d|%d|",e->estado,e->nParticipantes,e->nEmissoras);
    char *fields[32];size_t caps[32];int n=jogoCampos(e,fields,caps);
    const char *hex="0123456789abcdef";
    for(int f=0;f<n;f++){
      for(const unsigned char *p=(const unsigned char *)fields[f];*p;p++){
        buf[usado++]=hex[*p>>4];buf[usado++]=hex[*p&15];
      }
      buf[usado++]='|';
    }
    buf[usado++]='\n';buf[usado]=0;
  }
  int ok = nv_perfil_sessao_atual(perfil) && dados_gravar(arquivo, buf);
  free(buf); return ok;
}
int esportes_fundo_qualidade(void){return fundoQualidade;}
int esportes_fundo_definir_qualidade(int qualidade) {
  if(qualidade<0 || qualidade>2)return 0;
  int antes=fundoQualidade;fundoQualidade=qualidade;
  if(!gravar()){fundoQualidade=antes;return 0;}
  revisao++;return 1;
}
int esportes_habilitado(int m) { return esportes_modalidade(m) && !(desligados & (1u << m)); }
int esportes_habilitar(int m, int on) {
  if (!esportes_modalidade(m)) return 0;
  unsigned antes = desligados;
  if (on) desligados &= ~(1u << m); else desligados |= 1u << m;
  if (!gravar()) { desligados = antes; return 0; }
  esportes_pedir_favoritos(1);return 1;
}
static int chaveFav(const EspEvento *e, int p, char *out, size_t n) {
  if (!e || p < 0 || p >= e->nParticipantes || !e->participantes[p].id[0]) return 0;
  snprintf(out, n, "%s|%s|%s", e->modalidade, e->ligaId, e->participantes[p].id); return 1;
}
static int favoritoIndice(const char *c) {
  for(int i=0;i<nFavoritos;i++) {
    if(!strcmp(c,favoritos[i]))return i;
    /* Soccer team IDs span league/cup competitions. Other sports may reuse
     * numeric IDs between professional, college and women's leagues. */
    if(!strncmp(c,"soccer|",7) && !strncmp(favoritos[i],"soccer|",7)) {
      const char *a=strrchr(c,'|'),*b=strrchr(favoritos[i],'|');
      if(a && b && !strcmp(a,b))return i;
    }
  }
  return -1;
}
int esportes_favorito(const EspEvento *e,int p) {
  char c[200];return chaveFav(e,p,c,sizeof c) && favoritoIndice(c)>=0;
}
int esportes_alternar_favorito(const EspEvento *e, int p) {
  char c[200]; if (!chaveFav(e, p, c, sizeof c)) return 0;
  int i=favoritoIndice(c);if(i<0)i=nFavoritos;
  /* Removal from another competition must restore the original key on failure. */
  if (i<nFavoritos) snprintf(c,sizeof c,"%s",favoritos[i]);
  if (i < nFavoritos) {
    char ultimo[200]; memcpy(ultimo, favoritos[nFavoritos-1], sizeof ultimo);
    memcpy(favoritos[i], ultimo, sizeof ultimo); nFavoritos--;
    if (!gravar()) { memcpy(favoritos[nFavoritos++], ultimo, sizeof ultimo); snprintf(favoritos[i], sizeof favoritos[i], "%s", c); return 0; }
  } else {
    if (nFavoritos >= 128) return 0;
    snprintf(favoritos[nFavoritos++], sizeof favoritos[0], "%s", c);
    if (!gravar()) { nFavoritos--; return 0; }
  }
  esportes_pedir_favoritos(1);revisao++; return 1;
}
#include "esportes_seguir.inc"

static int ordem(const void *a, const void *b) {
  const EspEvento *x = a, *y = b;
  int gx = x->estado == 1 ? 0 : x->estado == 0 ? 1 : 2;
  int gy = y->estado == 1 ? 0 : y->estado == 0 ? 1 : 2;
  if (gx != gy) return gx - gy;
  if(x->inicio!=y->inicio)return x->inicio<y->inicio?-1:1;
  /* qsort is not stable on every platform. Equal kickoffs must not exchange
   * cards whenever a date page or score refresh republishes the list. */
  int m=strcmp(x->modalidade,y->modalidade);if(m)return m;
  int l=strcmp(x->ligaId,y->ligaId);if(l)return l;
  return strcmp(x->id,y->id);
}
static void *buscar(void *arg) {
  EspJob *j = arg;
  char *cache = j->atualizar ? NULL : dados_ler(j->arquivo), *corpo = NULL;
  if (cache) {
    char *nl = strchr(cache, '\n');
    long long t = strtoll(cache, NULL, 10), idade = (long long)time(NULL) - t;
    unsigned chave = 0; char *espaco = strchr(cache, ' ');
    if (espaco) chave = (unsigned)strtoul(espaco + 1, NULL, 16);
    if (nl && chave == hash(j->url) && idade >= 0 && idade < ((j->tipo == 1 || j->tipo == 5) ? 86400 : (j->tipo == 10 ? 300 : j->tipo == 11 ? 25 : 60))) corpo = nl + 1;
  }
  struct timespec fetched={0};
  if(corpo){
    long long seconds;unsigned key;long nanos=0;
    if(sscanf(cache,"%lld %x %ld",&seconds,&key,&nanos)>=2){
      fetched.tv_sec=(time_t)seconds;
      fetched.tv_nsec=nanos>=0&&nanos<1000000000?nanos:0;
    }
  }
  char *baixado = NULL;
  if (!corpo) {
    clock_gettime(CLOCK_REALTIME,&fetched);
    RedeMedida medida = {0}; RedeControle controle = {2 * 1024 * 1024, NULL};
    baixado = rede_baixar_medido_controle(j->url, 8, NULL, &controle, &medida);
    if (medida.status == 200 && baixado) corpo = baixado;
    printf("[esportes] fetch tipo=%d modalidade=%d liga=%s HTTP=%d corpo=%s\n",j->tipo,j->modalidade,j->liga.id,medida.status,baixado?"ok":"ausente");
  }
  if (corpo) {
    if(j->tipo==11) {
      j->stats=calloc(ESP_MAX_STATS,sizeof *j->stats);
      if(j->stats)j->n=esportes_estatisticas_ler(corpo,j->stats,ESP_MAX_STATS);
      j->lances=calloc(ESP_MAX_LANCES,sizeof *j->lances);
      if(j->lances)j->nLances=esportes_lances_ler(corpo,j->lances,ESP_MAX_LANCES);
      j->erro=!j->stats || !j->lances;
    } else if(j->tipo==10) {
      j->classif=calloc(ESP_MAX_CLASSIF,sizeof *j->classif);
      if(j->classif)j->n=esportes_classificacao_ler(corpo,j->classif,ESP_MAX_CLASSIF);
      j->erro=!j->classif || (!j->n && !strstr(corpo,"\"entries\""));
    } else if(j->tipo==8) {
      j->times=calloc(ESP_MAX_TIMES,sizeof *j->times);
      if(j->times)j->n=esportes_times_ler(corpo,j->times,ESP_MAX_TIMES);
      j->erro=!j->times || !strstr(corpo,"\"teams\"");
    } else if(j->tipo==7) {
      j->noticias=calloc(ESP_MAX_NOTICIAS,sizeof *j->noticias);
      if(j->noticias)j->n=esportes_noticias_ler(corpo,j->noticias,ESP_MAX_NOTICIAS);
      j->erro=!j->noticias || !strstr(corpo,"\"articles\"");
    } else if (j->tipo == 1 || j->tipo == 5) {
      j->ligas = calloc(ESP_MAX_LIGAS, sizeof *j->ligas);
      if (j->ligas) j->n = esportes_ligas_ler(corpo, j->ligas, ESP_MAX_LIGAS);
      j->erro = !j->ligas || !strstr(corpo, "\"leagues\"");
    } else {
      j->eventos = calloc(ESP_MAX_EVENTOS, sizeof *j->eventos);
      if (j->eventos) j->n = esportes_eventos_ler(corpo, esportes_modalidade(j->modalidade)->id, &j->liga, j->eventos, ESP_MAX_EVENTOS);
      j->erro = !j->eventos || (j->tipo==9 ? !j->n || strcmp(j->eventos[0].id,j->time) : !strstr(corpo, "\"events\""));
      for(int i=0;i<j->n;i++)j->eventos[i].obtido=(uint64_t)fetched.tv_sec*1000000000u+(uint64_t)fetched.tv_nsec;
      if (j->n) qsort(j->eventos, (size_t)j->n, sizeof *j->eventos, ordem);
    }
    if (baixado && !j->erro) {
      size_t n = strlen(corpo) + 48; char *s = malloc(n);
      if (s) { snprintf(s, n, "%lld %08x %ld\n%s", (long long)fetched.tv_sec, hash(j->url), fetched.tv_nsec, corpo); dados_gravar_leve(j->arquivo, s); free(s); }
    }
  } else j->erro = 1;
  printf("[esportes] ESPN %s: %d itens, erro=%d\n", j->tipo == 1 ? "ligas" : "eventos", j->n, j->erro);
  free(baixado); free(cache);
  pthread_mutex_lock(&trava);
  if (j->tipo==3 || j->tipo==4 || j->tipo==9) resultadoFav=j;else resultado=j;
  pthread_mutex_unlock(&trava);
  atomic_store_explicit((j->tipo==3 || j->tipo==4 || j->tipo==9)?&prontoFav:&pronto,1,memory_order_release);return NULL;
}
static void agendar(EspJob *j) {
  if (!j) { erro = 1; return; }
  geracao++; j->geracao = geracao; j->perfil = perfil;
  soltar(fila); fila = j; erro = 0;
}
void esportes_pedir_times(int m,const EspLiga *l) {
  if(!esportes_modalidade(m)||!l||!seguirId(l->id))return;
  free(times);times=NULL;nTimes=0;revisao++;
  EspJob *j=calloc(1,sizeof *j);if(!j){erro=1;return;}
  j->tipo=8;j->modalidade=m;j->liga=*l;
  snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/teams?limit=%d&lang=%s",esportes_modalidade(m)->id,l->id,ESP_MAX_TIMES,idioma_iso(ajustes_idioma()));
  snprintf(j->arquivo,sizeof j->arquivo,"esportes-times-cache.json");agendar(j);
}
int esportes_times_n(void){return nTimes;}
const EspParticipante *esportes_time(int i){return i>=0&&i<nTimes?&times[i]:NULL;}
void esportes_pedir_ligas(int m, int atualizar) {
  if (!esportes_habilitado(m)) return;
  EspJob *j = calloc(1, sizeof *j); if (!j) { erro = 1; return; }
  j->tipo = 1; j->modalidade = m; j->atualizar = atualizar;
  snprintf(j->idioma,sizeof j->idioma,"%s",idioma_iso(ajustes_idioma()));
  snprintf(j->url, sizeof j->url, "https://site.api.espn.com/apis/site/v2/leagues/dropdown?lang=%s&region=us&sport=%s",j->idioma,esportes_modalidade(m)->id);
  snprintf(j->arquivo, sizeof j->arquivo, "esportes-ligas-%s.json", esportes_modalidade(m)->id);
  free(ligas); ligas = NULL; nLigas = 0; revisao++; agendar(j);
}
void esportes_pedir_eventos(int m, const EspLiga *l, int atualizar) {
  if (!l || !esportes_habilitado(m)) return;
  int idioma=ajustes_idioma();
  int mesma=eventosModalidade==m && eventosIdioma==idioma && !strcmp(eventosLiga,l->id);
  esportes_catalogo_visiveis();
  EspRowCache *cache=idioma==catalogoIdioma?cacheLiga(m,l->id):NULL;
  if(!mesma) {
    free(eventos);eventos=NULL;nEventos=0;
    if(cache && cache->eventos) {
      eventos=calloc(ESP_MAX_EVENTOS,sizeof *eventos);
      if(eventos){memcpy(eventos,cache->eventos,(size_t)cache->n*sizeof *eventos);nEventos=cache->n;}
    }
    revisao++;
  }
  eventosModalidade=m;eventosIdioma=idioma;snprintf(eventosLiga,sizeof eventosLiga,"%s",l->id);
  /* Cancel the previous league even on a cache hit. Never let an old worker
   * append its games to the league the user has just opened. */
  if(!atualizar && cache && cache->dia>7 && cache->desde && time(NULL)-cache->desde<60 && (!cache->n || eventos)) {
    fprintf(stderr,"[esportes] abrir liga=%s cache=recente itens=%d\n",l->id,nEventos);
    geracao++;soltar(fila);fila=NULL;erro=0;return;
  }
  EspJob *j = calloc(1, sizeof *j); if (!j) { erro = 1; return; }
  fprintf(stderr,"[esportes] abrir liga=%s cache=%s itens=%d atualizar=%d\n",l->id,nEventos?"visivel":"ausente",nEventos,atualizar);
  j->tipo = 2; j->modalidade = m; j->atualizar = atualizar; j->liga = *l;
  snprintf(j->idioma,sizeof j->idioma,"%s",idioma_iso(ajustes_idioma()));
  snprintf(j->url, sizeof j->url, "https://site.api.espn.com/apis/site/v2/sports/%s/%s/scoreboard?limit=%d&lang=%s", esportes_modalidade(m)->id, l->id, ESP_MAX_EVENTOS,j->idioma);
  snprintf(j->arquivo, sizeof j->arquivo, "esportes-eventos-cache.json");
  /* A quick Back/reopen can interrupt date expansion. Resume that snapshot
   * instead of replacing visible games with an empty default scoreboard. */
  if(!atualizar && cache && cache->dia>0 && cache->dia<=7 && cache->instante && time(NULL)-cache->instante<60) {
    j->dia=cache->dia;char dia[16];struct tm tm;time_t t=time(NULL)+(j->dia-1)*86400;
    gmtime_r(&t,&tm);strftime(dia,sizeof dia,"%Y%m%d",&tm);
    snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/scoreboard?dates=%s&limit=%d&lang=%s",esportes_modalidade(m)->id,l->id,dia,ESP_MAX_EVENTOS,j->idioma);
  }
  agendar(j);
}
void esportes_passo(void) {
  if (atomic_load_explicit(&pronto, memory_order_acquire)) {
    pthread_mutex_lock(&trava); EspJob *j = resultado; resultado = NULL; pthread_mutex_unlock(&trava);
    atomic_store_explicit(&pronto, 0, memory_order_release); ocupado = 0; ocupadoTipo = 0;
    if(j && j->tipo==11) {
      if(j->geracao==statsGeracao && j->perfil==perfil && nv_perfil_sessao_atual(perfil)) {
        if(!j->erro){nStats=j->n;if(nStats>0)memcpy(stats,j->stats,(size_t)nStats*sizeof *stats);nLances=j->nLances;if(nLances>0)memcpy(lances,j->lances,(size_t)nLances*sizeof *lances);statsDesde=time(NULL);}
        revisao++;
      }
    } else if(j && j->tipo==10) {
      if(j->geracao==classifGeracao && j->perfil==perfil && nv_perfil_sessao_atual(perfil)) {
        classifEstado=j->erro?-1:1;
        if(!j->erro){nClassif=j->n;if(nClassif>0)memcpy(classif,j->classif,(size_t)nClassif*sizeof *classif);classifDesde=time(NULL);}
        revisao++;
      }
    } else if(j && j->tipo==8) {
      if(j->geracao==geracao && j->perfil==perfil && nv_perfil_sessao_atual(perfil)) {
        erro=j->erro;
        if(!erro){free(times);times=j->times;j->times=NULL;nTimes=j->n;}
        revisao++;
      }
    } else if(j && j->tipo==7) {
      if(j->geracao==geracao && j->perfil==perfil && nv_perfil_sessao_atual(perfil)) {
        noticiasEstado=j->erro?-1:1;
        if(!j->erro){nNoticias=j->n;memcpy(noticias,j->noticias,(size_t)nNoticias*sizeof *noticias);noticiasDesde=time(NULL);}
        revisao++;
      }
    } else if(j && j->tipo>=5)catalogoPublicar(j);
    else if (j && j->geracao == geracao && j->perfil == perfil && nv_perfil_sessao_atual(j->perfil)) {
      erro = j->erro;
      if (!j->erro && j->tipo == 1) { free(ligas); ligas = j->ligas; j->ligas = NULL; nLigas = j->n; }
      else if (!j->erro) {
        atualizarSeguidos(j);
        if (!eventos) eventos = calloc(ESP_MAX_EVENTOS, sizeof *eventos);
        if (eventos) {
          /* Keep the old cards visible until the replacement arrives. A new
           * default scoreboard replaces an expired snapshot; date pages merge. */
          if(!j->atualizar && !j->dia)nEventos=0;
          for (int k=0;k<j->n;k++) {
            int pos;
            for (pos=0;pos<nEventos;pos++) if (!strcmp(eventos[pos].id,j->eventos[k].id)) break;
            if (pos < ESP_MAX_EVENTOS) { eventos[pos]=j->eventos[k]; if (pos==nEventos) nEventos++; }
          }
          qsort(eventos,(size_t)nEventos,sizeof *eventos,ordem);
        } else erro = 1;
        if(!erro)cacheEventos(j);
        /* Default scoreboard first, then one date per request: several ESPN
         * leagues reject ranges. Publish every day's results immediately;
         * user navigation/profile changes discard the remaining work. */
        if (!erro && !j->atualizar && j->dia < 7 && nEventos < ESP_MAX_EVENTOS) {
          EspJob *proximo=calloc(1,sizeof *proximo);
          if (proximo) {
            *proximo=*j; proximo->ligas=NULL; proximo->eventos=NULL; proximo->n=0; proximo->dia++;
            char dia[16]; struct tm tm; time_t t=time(NULL)+(proximo->dia-1)*86400;
            gmtime_r(&t,&tm); strftime(dia,sizeof dia,"%Y%m%d",&tm);
            snprintf(proximo->url,sizeof proximo->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/scoreboard?dates=%s&limit=%d&lang=%s",esportes_modalidade(j->modalidade)->id,j->liga.id,dia,ESP_MAX_EVENTOS,j->idioma);
            soltar(fila); fila=proximo;
          }
        }
      }
      revisao++;
    }
    soltar(j);
  }
  if(!ocupado && !fila)fila=noticiasPedido?noticiasJob():classifPedido?classifJob():statsPedido?statsJob():catalogoJob();
  if (!ocupado && fila) {
    EspJob *j = fila; fila = NULL; pthread_t fio; ocupado = 1; ocupadoTipo = j->tipo;
    if (pthread_create(&fio, NULL, buscar, j)) { ocupado = 0; ocupadoTipo = 0; erro = 1; soltar(j); }
    else pthread_detach(fio);
  }
  favoritosPasso();
}
int esportes_carregando(void) { return ocupado || fila != NULL; }
void esportes_noticias_pedir(int atualizar) {
  if(!atualizar && noticiasDesde && time(NULL)-noticiasDesde<300)return;
  noticiasPedido=atualizar?2:1;noticiasEstado=0;
}
static EspJob *noticiasJob(void) {
  EspJob *j=calloc(1,sizeof *j);if(!j){noticiasEstado=-1;noticiasPedido=0;return NULL;}
  j->tipo=7;j->geracao=geracao;j->perfil=perfil;j->atualizar=noticiasPedido==2;noticiasPedido=0;
  snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/soccer/all/news?limit=%d&lang=%s",ESP_MAX_NOTICIAS,idioma_iso(ajustes_idioma()));
  snprintf(j->arquivo,sizeof j->arquivo,"esportes-noticias-cache.json");return j;
}
int esportes_noticias_n(void){return nNoticias;}
const EspNoticia *esportes_noticia(int i){return i>=0 && i<nNoticias?&noticias[i]:NULL;}
int esportes_noticias_estado(void){return noticiasEstado;}

static EspJob *classifJob(void) {
  EspJob *j = calloc(1, sizeof *j);
  const EspModalidade *mod = esportes_modalidade(classifModalidade);
  if (!j || !mod || !classifLiga[0]) { free(j); classifPedido = 0; classifEstado = -1; return NULL; }
  j->tipo = 10; j->geracao = classifGeracao; j->perfil = perfil;
  j->modalidade = classifModalidade;
  snprintf(j->liga.id, sizeof j->liga.id, "%s", classifLiga);
  snprintf(j->url, sizeof j->url, "https://site.api.espn.com/apis/v2/sports/%s/%s/standings?lang=%s",
           mod->id, classifLiga, idioma_iso(classifIdioma));
  snprintf(j->arquivo, sizeof j->arquivo, "esportes-classif-cache.json");
  classifPedido = 0;
  return j;
}

void esportes_pedir_classificacao(int modalidade, const EspLiga *liga) {
  int idioma = ajustes_idioma();
  if (modalidade < 0 || modalidade >= esportes_modalidades_n() || !liga || !liga->id[0]) return;
  if (modalidade == classifModalidade && idioma == classifIdioma && !strcmp(liga->id, classifLiga) &&
      classifDesde && time(NULL) - classifDesde < 300 && classifEstado == 1) return;
  if (modalidade != classifModalidade || idioma != classifIdioma || strcmp(liga->id, classifLiga)) {
    nClassif = 0; classifDesde = 0; classifGeracao++;
  }
  classifModalidade = modalidade; classifIdioma = idioma;
  snprintf(classifLiga, sizeof classifLiga, "%s", liga->id);
  classifEstado = 0; classifPedido = 1;
}

int esportes_classificacao_carregando(void) { return classifPedido || (ocupado && ocupadoTipo == 10); }
int esportes_classificacao_erro(void) { return classifEstado < 0; }
int esportes_classificacao_n(void) { return nClassif; }
const EspClassif *esportes_classificacao_item(int i) { return i >= 0 && i < nClassif ? &classif[i] : NULL; }

static EspJob *statsJob(void) {
  EspJob *j = calloc(1, sizeof *j);
  const EspModalidade *mod = esportes_modalidade(statsModalidade);
  if (!j || !mod || !statsLiga[0] || !statsEventoId[0]) { free(j); statsPedido = 0; return NULL; }
  j->tipo = 11; j->geracao = statsGeracao; j->perfil = perfil;
  j->modalidade = statsModalidade;
  snprintf(j->liga.id, sizeof j->liga.id, "%s", statsLiga);
  snprintf(j->time, sizeof j->time, "%s", statsEventoId);
  snprintf(j->url, sizeof j->url, "https://site.api.espn.com/apis/site/v2/sports/%s/%s/summary?event=%s&lang=%s",
           mod->id, statsLiga, statsEventoId, idioma_iso(statsIdioma));
  snprintf(j->arquivo, sizeof j->arquivo, "esportes-resumo-cache.json");
  statsPedido = 0;
  return j;
}

void esportes_pedir_estatisticas(int modalidade, const EspLiga *liga, const char *eventoId) {
  int idioma = ajustes_idioma();
  char evClean[100] = "";
  if (modalidade < 0 || modalidade >= esportes_modalidades_n() || !liga || !liga->id[0] || !eventoId || !eventoId[0]) return;
  snprintf(evClean, sizeof evClean, "%s", eventoId);
  char *sep = strchr(evClean, ':');
  if (sep && sep > evClean) *sep = 0;
  if (modalidade == statsModalidade && idioma == statsIdioma && !strcmp(liga->id, statsLiga) &&
      !strcmp(evClean, statsEventoId) && statsDesde && time(NULL) - statsDesde < 25) return;
  if (modalidade != statsModalidade || idioma != statsIdioma || strcmp(liga->id, statsLiga) || strcmp(evClean, statsEventoId)) {
    nStats = nLances = 0; statsDesde = 0; statsGeracao++;
  }
  statsModalidade = modalidade; statsIdioma = idioma;
  snprintf(statsLiga, sizeof statsLiga, "%s", liga->id);
  snprintf(statsEventoId, sizeof statsEventoId, "%s", evClean);
  statsPedido = 1;
}

int esportes_estatisticas_carregando(void) { return statsPedido || (ocupado && ocupadoTipo == 11); }
int esportes_estatisticas_n(void) { return nStats; }
int esportes_lances_n(void) { return nLances; }
const EspLance *esportes_lance(int i) { return i >= 0 && i < nLances ? &lances[i] : NULL; }
const EspEstatistica *esportes_estatistica_item(int i) { return i >= 0 && i < nStats ? &stats[i] : NULL; }
int esportes_erro(void) { return erro; }
unsigned esportes_revisao(void) { return revisao; }
int esportes_ligas_n(void) { return nLigas; }
const EspLiga *esportes_liga(int i) { return i >= 0 && i < nLigas ? &ligas[i] : NULL; }
int esportes_eventos_n(void) { return nEventos; }
const EspEvento *esportes_evento(int i) { return i >= 0 && i < nEventos ? &eventos[i] : NULL; }

static int modalidadeDe(const char *id) {
  for(int i=0;i<esportes_modalidades_n();i++) if(!strcmp(esportes_modalidade(i)->id,id))return i;
  return -1;
}
static int idSeguro(const char *id) {
  if(!id[0])return 0;
  for(;*id;id++)if(!isalnum((unsigned char)*id) && *id!='-' && *id!='.' && *id!='_')return 0;
  return 1;
}
static int favoritoAtual(const EspEvento *e) {
  int m=modalidadeDe(e->modalidade);
  return m>=0 && esportes_habilitado(m) && esportes_segue_evento(e);
}
static int eventoDisponivel(const EspEvento *e,time_t agora) {
  return e->estado==1 || (e->estado==0 && e->inicio>=agora-6*3600);
}
static void podarFavoritos(void) {
  int n=0;time_t agora=time(NULL);
  for(int i=0;i<nEventosFav;i++)if(favoritoAtual(&eventosFav[i]) && eventoDisponivel(&eventosFav[i],agora))eventosFav[n++]=eventosFav[i];
  nEventosFav=n;
}
void esportes_pedir_favoritos(int atualizar) {
  int idioma=ajustes_idioma();time_t agora=time(NULL);
  if(!atualizar && idioma==idiomaFav && favoritosDesde && agora>=favoritosDesde && agora-favoritosDesde<60 && (favoritosCompleto||favoritoAtivo))return;
  geracaoFav++;soltar(filaFav);filaFav=NULL;
  favoritosCompleto=0;favoritoCursor=0;favoritoAtivo=1;favoritoAtualizar=atualizar;erroFav=0;
  idiomaFav=idioma;favoritosDesde=agora;podarFavoritos();revisao++;
}
static void urlFavorito(EspJob *j) {
  const char *mod=esportes_modalidade(j->modalidade)->id;
  if(j->tipo==9) {
    snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/summary?event=%s&lang=%s",mod,j->liga.id,j->time,j->idioma);
  } else if(j->tipo==3) {
    snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/teams/%s/schedule?fixture=true&lang=%s",mod,!strcmp(mod,"soccer")?"all":j->liga.id,j->time,j->idioma);
  } else if(j->dia) {
    time_t t=time(NULL)+(j->dia-1)*86400;struct tm tm;char dia[16];
    gmtime_r(&t,&tm);strftime(dia,sizeof dia,"%Y%m%d",&tm);
    snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/scoreboard?dates=%s&limit=%d&lang=%s",mod,j->liga.id,dia,ESP_MAX_EVENTOS,j->idioma);
  } else snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/scoreboard?limit=%d&lang=%s",mod,j->liga.id,ESP_MAX_EVENTOS,j->idioma);
}
static EspJob *proximoFavorito(void) {
  while(favoritoAtivo && favoritoCursor<nFavoritos+nJogosSeguidos) {
    int game=favoritoCursor>=nFavoritos;
    const EspEvento *saved=game?&jogosSeguidos[favoritoCursor-nFavoritos]:NULL;
    const char *chave=game?NULL:favoritos[favoritoCursor];favoritoCursor++;
    char mod[32],ligaId[80],timeId[100],extra;
    if(game){snprintf(mod,sizeof mod,"%s",saved->modalidade);snprintf(ligaId,sizeof ligaId,"%s",saved->ligaId);snprintf(timeId,sizeof timeId,"%s",saved->id);}
    else if(sscanf(chave,"%31[^|]|%79[^|]|%79[^|]%c",mod,ligaId,timeId,&extra)!=3 ||
       !idSeguro(ligaId)||!idSeguro(timeId))continue;
    int m=modalidadeDe(mod);if(m<0 || !esportes_habilitado(m))continue;
    EspJob *j=calloc(1,sizeof *j);if(!j){erroFav=1;return NULL;}
    j->tipo=game?9:(!strcmp(mod,"tennis")||!strcmp(mod,"mma"))?4:3;
    j->modalidade=m;j->geracao=geracaoFav;j->perfil=perfil;j->atualizar=favoritoAtualizar;
    snprintf(j->liga.id,sizeof j->liga.id,"%s",ligaId);
    snprintf(j->liga.nome,sizeof j->liga.nome,"%s",game?saved->liga:ligaId);
    for(int k=0;k<nLigas;k++)if(!strcmp(ligas[k].id,ligaId)){j->liga=ligas[k];break;}
    snprintf(j->time,sizeof j->time,"%s",timeId);
    snprintf(j->idioma,sizeof j->idioma,"%s",idioma_iso(idiomaFav));
    /* One bounded public cache slot; profile-owned favorites never go here. */
    snprintf(j->arquivo,sizeof j->arquivo,"esportes-favoritos-cache.json");
    urlFavorito(j);return j;
  }
  favoritoAtivo=0;favoritosCompleto=1;return NULL;
}
static void publicarFavoritos(const EspJob *j) {
  atualizarSeguidos(j);
  if(!eventosFav)eventosFav=calloc(ESP_MAX_EVENTOS,sizeof *eventosFav);
  if(!eventosFav){erroFav=1;return;}
  if(j->tipo==3) {
    int n=0;const char *mod=esportes_modalidade(j->modalidade)->id;
    for(int i=0;i<nEventosFav;i++) {
      const EspEvento *e=&eventosFav[i];int pertence=0;
      if(!strcmp(e->modalidade,mod) && (!strcmp(mod,"soccer") || !strcmp(e->ligaId,j->liga.id)))
        for(int p=0;p<e->nParticipantes;p++)if(!strcmp(e->participantes[p].id,j->time))pertence=1;
      if(!pertence)eventosFav[n++]=*e;
    }
    nEventosFav=n;
  }
  for(int k=0;k<j->n;k++) {
    const EspEvento *e=&j->eventos[k];if(!favoritoAtual(e))continue;
    int pos;for(pos=0;pos<nEventosFav;pos++)
      if(!strcmp(eventosFav[pos].modalidade,e->modalidade) && !strcmp(eventosFav[pos].ligaId,e->ligaId) && !strcmp(eventosFav[pos].id,e->id))break;
    if(pos==ESP_MAX_EVENTOS) {
      qsort(eventosFav,(size_t)nEventosFav,sizeof *eventosFav,ordem);
      if(ordem(e,&eventosFav[pos-1])>=0)continue;
      pos--;
    }
    eventosFav[pos]=*e;if(pos==nEventosFav)nEventosFav++;
  }
  podarFavoritos();qsort(eventosFav,(size_t)nEventosFav,sizeof *eventosFav,ordem);revisao++;
}
static void favoritosPasso(void) {
  if(atomic_load_explicit(&prontoFav,memory_order_acquire)) {
    pthread_mutex_lock(&trava);EspJob *j=resultadoFav;resultadoFav=NULL;pthread_mutex_unlock(&trava);
    atomic_store_explicit(&prontoFav,0,memory_order_release);ocupadoFav=0;
    if(j && j->geracao==geracaoFav && j->perfil==perfil && nv_perfil_sessao_atual(j->perfil)) {
      if(j->erro && j->tipo==3) {
        j->tipo=4;j->dia=0;j->erro=0;free(j->eventos);j->eventos=NULL;j->n=0;urlFavorito(j);
        filaFav=j;j=NULL; /* Unsupported team schedule: existing league metadata path. */
      } else if(!j->erro) {
        publicarFavoritos(j);
        if(j->tipo==4 && j->dia<7) {
          EspJob *p=calloc(1,sizeof *p);
          if(p){*p=*j;p->eventos=NULL;p->ligas=NULL;p->n=0;p->dia++;urlFavorito(p);filaFav=p;}
          else erroFav=1;
        }
      } else {erroFav=1;revisao++;}
    }
    soltar(j);
  }
  if(!ocupadoFav) {
    EspJob *j=filaFav;filaFav=NULL;if(!j)j=proximoFavorito();
    if(j) {
      pthread_t fio;ocupadoFav=1;
      if(pthread_create(&fio,NULL,buscar,j)){ocupadoFav=0;erroFav=1;soltar(j);revisao++;}
      else pthread_detach(fio);
    }
  }
}
int esportes_favoritos_times(void) {
  int n=0;
  for(int i=0;i<nFavoritos;i++) {
    char mod[32];if(sscanf(favoritos[i],"%31[^|]",mod)!=1)continue;
    int m=modalidadeDe(mod);if(m>=0 && esportes_habilitado(m))n++;
  }
  return n;
}
int esportes_favoritos_n(void){return nEventosFav;}
const EspEvento *esportes_favoritos_evento(int i){return i>=0 && i<nEventosFav?&eventosFav[i]:NULL;}
int esportes_favoritos_carregando(void){return ocupadoFav||filaFav||favoritoAtivo;}
int esportes_favoritos_erro(void){return erroFav;}

/* Public league metadata is independent of the selected league. Keep at most
 * eight recent match payloads; browsing league cards never requests scoreboards.
 * Requests reuse the foreground worker, without an extra thread or fanout. */
static void limparCatalogo(void) {
  free(catalogo);catalogo=NULL;nCatalogo=0;catalogoFeitos=0;catalogoIdioma=-1;
  for(int i=0;i<ESP_FILEIRAS_CACHE;i++){free(rowCache[i].eventos);memset(&rowCache[i],0,sizeof rowCache[i]);rowCache[i].linha=-1;}
}
static int chaveLiga(int m,const char *id,char *out,size_t n) {
  if(!esportes_modalidade(m)||!id||!idSeguro(id))return 0;
  return snprintf(out,n,"%s|%s",esportes_modalidade(m)->id,id)<(int)n;
}
int esportes_liga_habilitada(int m,const char *id) {
  char chave[120];if(!chaveLiga(m,id,chave,sizeof chave))return 0;
  for(int i=0;i<nOcultas;i++)if(!strcmp(ligasOcultas[i],chave))return 0;
  return 1;
}
int esportes_liga_habilitar(int m,const char *id,int on) {
  char chave[120];if(!chaveLiga(m,id,chave,sizeof chave))return 0;
  int i;for(i=0;i<nOcultas;i++)if(!strcmp(ligasOcultas[i],chave))break;
  if(on && i<nOcultas) {
    char antiga[120];memcpy(antiga,ligasOcultas[i],120);
    memmove(ligasOcultas+i,ligasOcultas+i+1,(size_t)(nOcultas-i-1)*120);nOcultas--;
    if(!gravar()){memcpy(ligasOcultas[nOcultas++],antiga,120);return 0;}
  } else if(!on && i==nOcultas) {
    if(nOcultas==ESP_MAX_FILEIRAS)return 0;
    void *novo=realloc(ligasOcultas,(size_t)(nOcultas+1)*120);if(!novo)return 0;
    ligasOcultas=novo;snprintf(ligasOcultas[nOcultas++],120,"%s",chave);
    if(!gravar()){nOcultas--;return 0;}
  }
  revisao++;return 1;
}
void esportes_catalogo_iniciar(int m,int atualizar) {
  int idioma=ajustes_idioma();
  if(idioma!=catalogoIdioma){catalogoGeracao++;limparCatalogo();catalogoIdioma=idioma;revisao++;}
  catalogoAtivo=1;catalogoPreferido=m;catalogoAtualizar=atualizar;
  if(atualizar){catalogoFeitos=0;for(int i=0;i<ESP_FILEIRAS_CACHE;i++){rowCache[i].desde=0;rowCache[i].dia=0;}}
}
int esportes_catalogo_n(void){return nCatalogo;}
int esportes_catalogo_modalidade(int i){return i>=0 && i<nCatalogo?catalogo[i].modalidade:-1;}
const EspLiga *esportes_catalogo_liga(int i){return i>=0 && i<nCatalogo?&catalogo[i].liga:NULL;}
static EspRowCache *rowObter(int linha) {
  for(int i=0;i<ESP_FILEIRAS_CACHE;i++)if(rowCache[i].linha==linha)return &rowCache[i];
  return NULL;
}
static EspRowCache *cacheLiga(int m,const char *id) {
  for(int i=0;i<nCatalogo;i++)if(catalogo[i].modalidade==m && !strcmp(catalogo[i].liga.id,id)) {
    esportes_catalogo_pedir(i);return rowObter(i);
  }
  return NULL;
}
static void cacheEventos(const EspJob *j) {
  if(eventosIdioma!=catalogoIdioma)return;
  EspRowCache *r=cacheLiga(j->modalidade,j->liga.id);if(!r)return;
  if(!r->eventos)r->eventos=calloc(ESP_MAX_EVENTOS,sizeof *r->eventos);
  if(!r->eventos)return;
  memcpy(r->eventos,eventos,(size_t)nEventos*sizeof *eventos);r->n=nEventos;r->estado=1;r->instante=time(NULL);
  if(!j->atualizar){r->dia=nEventos==ESP_MAX_EVENTOS?8:j->dia+1;r->desde=r->dia>7?time(NULL):0;}
  else if(r->dia>7)r->desde=time(NULL);
}
void esportes_catalogo_suspender(void){catalogoAtivo=0;esportes_catalogo_visiveis();}
void esportes_catalogo_visiveis(void){for(int i=0;i<ESP_FILEIRAS_CACHE;i++)rowCache[i].visivel=0;}
void esportes_catalogo_pedir(int linha) {
  if(linha<0 || linha>=nCatalogo)return;
  int m=catalogo[linha].modalidade;if(!esportes_habilitado(m)||!esportes_liga_habilitada(m,catalogo[linha].liga.id))return;
  EspRowCache *r=rowObter(linha);
  if(!r){
    for(int i=0;i<ESP_FILEIRAS_CACHE;i++)if(!rowCache[i].visivel && (!r || rowCache[i].uso<r->uso))r=&rowCache[i];
    if(!r)return;
    free(r->eventos);memset(r,0,sizeof *r);r->linha=linha;
  }
  r->visivel=1;r->uso=++catalogoUso;
  if(r->desde && time(NULL)-r->desde>=60){r->desde=0;r->dia=0;}
}
int esportes_catalogo_eventos_n(int i){EspRowCache *r=rowObter(i);return r?r->n:0;}
const EspEvento *esportes_catalogo_evento(int i,int e){EspRowCache *r=rowObter(i);return r && e>=0 && e<r->n?&r->eventos[e]:NULL;}
int esportes_catalogo_buscando(void){for(int i=0;i<ESP_FILEIRAS_CACHE;i++)if(rowCache[i].visivel && !rowCache[i].dia && !rowCache[i].desde)return 1;return 0;}
int esportes_catalogo_estado(int i){EspRowCache *r=rowObter(i);return r?r->estado:0;}
int esportes_catalogo_carregando(void) {
  if(!catalogoAtivo)return 0;
  for(int m=0;m<esportes_modalidades_n();m++)if(esportes_habilitado(m) && !(catalogoFeitos&(1u<<m)))return 1;
  return 0;
}
static EspJob *catalogoJob(void) {
  if(!catalogoAtivo)return NULL;
  EspJob *j=NULL;int slot=-1,m=catalogoPreferido;
  if(m<0 || !esportes_habilitado(m) || (catalogoFeitos&(1u<<m)))
    for(m=0;m<esportes_modalidades_n();m++)if(esportes_habilitado(m) && !(catalogoFeitos&(1u<<m)))break;
  /* Each newly visible row gets its default scoreboard before date expansion. */
  for(int i=0;i<ESP_FILEIRAS_CACHE;i++)if(rowCache[i].visivel && !rowCache[i].desde && rowCache[i].linha>=0 && rowCache[i].linha<nCatalogo &&
      esportes_habilitado(catalogo[rowCache[i].linha].modalidade) &&
      esportes_liga_habilitada(catalogo[rowCache[i].linha].modalidade,catalogo[rowCache[i].linha].liga.id) && (slot<0 || rowCache[i].dia<rowCache[slot].dia))slot=i;
  if(slot>=0 && (!rowCache[slot].dia || m==esportes_modalidades_n())) {
    EspRowCache *r=&rowCache[slot];int k=r->linha;
    if(k<0 || k>=nCatalogo)return NULL;
    j=calloc(1,sizeof *j);if(!j)return NULL;
    j->tipo=6;j->indice=k;j->modalidade=catalogo[k].modalidade;j->liga=catalogo[k].liga;j->dia=r->dia;
    snprintf(j->arquivo,sizeof j->arquivo,"esportes-fileira-%d.json",slot);
    char data[24]="";if(j->dia){struct tm tm;time_t t=time(NULL)+(j->dia-1)*86400;gmtime_r(&t,&tm);strftime(data,sizeof data,"&dates=%Y%m%d",&tm);}
    snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/sports/%s/%s/scoreboard?limit=%d&lang=%s%s",esportes_modalidade(j->modalidade)->id,j->liga.id,ESP_MAX_EVENTOS,idioma_iso(catalogoIdioma),data);
  } else {
    if(m==esportes_modalidades_n())return NULL;
    j=calloc(1,sizeof *j);if(!j)return NULL;
    j->tipo=5;j->modalidade=m;
    snprintf(j->url,sizeof j->url,"https://site.api.espn.com/apis/site/v2/leagues/dropdown?lang=%s&region=us&sport=%s",idioma_iso(catalogoIdioma),esportes_modalidade(m)->id);
    snprintf(j->arquivo,sizeof j->arquivo,"esportes-ligas-%s.json",esportes_modalidade(m)->id);
  }
  j->geracao=catalogoGeracao;j->perfil=perfil;j->atualizar=catalogoAtualizar;return j;
}
static void catalogoPublicar(EspJob *j) {
  if(j->geracao!=catalogoGeracao || j->perfil!=perfil || !nv_perfil_sessao_atual(perfil))return;
  if(j->tipo==5) {
    catalogoFeitos|=1u<<j->modalidade;
    if(!j->erro)for(int i=0;i<j->n && nCatalogo<ESP_MAX_FILEIRAS;i++) {
      int k;for(k=0;k<nCatalogo;k++)if(catalogo[k].modalidade==j->modalidade && !strcmp(catalogo[k].liga.id,j->ligas[i].id))break;
      if(k==nCatalogo){void *novo=realloc(catalogo,(size_t)(nCatalogo+1)*sizeof *catalogo);if(!novo)break;catalogo=novo;nCatalogo++;}
      catalogo[k]=(EspFileira){j->ligas[i],j->modalidade};
    }
  } else {
    EspRowCache *r=rowObter(j->indice);if(!r)return;
    if(j->erro){r->estado=-1;r->desde=time(NULL);}
    else {
      atualizarSeguidos(j);
      if(!r->eventos)r->eventos=calloc(ESP_MAX_EVENTOS,sizeof *r->eventos);
      if(!r->eventos){r->estado=-1;r->desde=time(NULL);return;}
      if(!j->dia)r->n=0;
      for(int i=0;i<j->n;i++) {
        int k;for(k=0;k<r->n;k++)if(!strcmp(r->eventos[k].id,j->eventos[i].id))break;
        if(k<ESP_MAX_EVENTOS){r->eventos[k]=j->eventos[i];if(k==r->n)r->n++;}
      }
      qsort(r->eventos,(size_t)r->n,sizeof *r->eventos,ordem);r->estado=r->n || j->dia==7?1:0;
      r->dia=j->dia+1;if(r->dia>7 || r->n==ESP_MAX_EVENTOS)r->desde=time(NULL);
    }
  }
  revisao++;
}
