// Falha de alocacao ao copiar o filtro de uma grade extra para o worker.
// Antes da copia atomica, um strdup negado virava NULL dentro do vetor ordenado
// e o primeiro bsearch do filtro derrubava o fio do EPG. A injecao usa macro
// (nao --wrap) para rodar igual em Linux e macOS, sem SDL/GLES.
#include <string.h>
#include <stdlib.h>
static int chamadas_strdup, falhar_na;
static char *strdupTeste(const char *s) {
  if ((falhar_na < 0) || (falhar_na > 0 && ++chamadas_strdup == falhar_na)) return NULL;
  size_t n = strlen(s) + 1;
  char *p = malloc(n);
  if (p) memcpy(p, s, n);
  return p;
}
#define strdup strdupTeste
#include "epg_core_fixture.h"

static const char *resposta;
static int transmitir(const char *url,int (*cb)(const char *,size_t,void *),void *u,int *st,long long *bytes) {
  (void)url;*st=200;*bytes=(long long)strlen(resposta);return cb(resposta,strlen(resposta),u);
}

// O pedido guardado cru e montado no fio tem de dar o MESMO filtro que montar na
// hora: mesmas chaves, mesma ordem e mesmo hash (que valida o cache em disco).
static void equivalencia(void) {
  const char *ids[]={"Globo.BR","abc",NULL,"","ABC","rai1.it"};
  const char *nomes[]={"Rede Globo HD","",NULL,"rede globo hd","TV Uni\xc3\xa3o (Fortaleza)","!!!","Canal 24"};
  EpgExtra v={.chave="m1234abcd",.url="https://guide.invalid/a",.ids=ids,.nIds=6,.nomes=nomes,.nNomes=7};
  EpgExtraInt a,b; EpgExtraCru c,d;
  assert(extraMontar(&a,v.chave,v.url,v.ids,v.nIds,v.nomes,v.nNomes));
  assert(cruGuardar(&c,&v) && cruCopiar(&d,&c)); free(c.url);
  assert(cruMontar(&b,&d)); free(d.url);
  assert(!strcmp(a.chave,b.chave) && !strcmp(a.url,b.url) && a.hFiltro==b.hFiltro);
  assert(a.nIds==3 && a.nIds==b.nIds && a.nNomes==b.nNomes && a.nNomes>2);
  for(int i=0;i<a.nIds;i++)assert(!strcmp(a.ids[i],b.ids[i]));
  for(int i=0;i<a.nNomes;i++)assert(!strcmp(a.nomes[i],b.nomes[i]));
  extraSoltar(&a);extraSoltar(&b);
}

int main(int argc,char **argv) {
  assert(argc==3);
  pasta=argv[1];
  int modo=atoi(argv[2]);
  assert(!mkdir(pasta,0700));
  responder=transmitir;
  if (!modo) equivalencia();

  time_t now=time(NULL);
  char a[32],b[32];
  tempo(a,now);tempo(b,now+1800);
  static char xml[1024];
  snprintf(xml,sizeof xml,
    "<tv><channel id=\"abc\"><display-name>Canal A</display-name></channel>"
    "<programme channel=\"abc\" start=\"%s\" stop=\"%s\"><title>Prog</title></programme></tv>",a,b);
  resposta=xml;

  const char *ids[]={"abc"};
  const char *nomes[]={"Canal A"};
  EpgExtra fonte={.chave="oom",.url="https://guide.invalid/oom",.ids=ids,.nIds=1,.nomes=nomes,.nNomes=1};
  epg_abrir_sessao(1);
  epg_so_provedores(1);
  epg_memoria_definir(EPG_MEMORIA_COMPLETA,8192);
  if (modo == -2) falhar_na=-1;      // falha ja na configuracao inicial
  epg_extras_definir(&fonte,1);

  // Dentro do worker: -1 falha tudo; 1 = URL, 2 = primeiro id, 3+ = nomes.
  chamadas_strdup=0;
  if (modo != -2) falhar_na=modo;
  epg_iniciar();
  esperar();

  if (modo) {
    assert(pedidos==0);              // a fonte incompleta e descartada inteira
    assert(P.nCanais==0 && P.nEvs==0);
  } else {
    assert(pedidos==1);
    assert(P.nCanais==1 && P.nEvs==1);
  }
  int canais=P.nCanais;
  epg_abrir_sessao(1);
  printf("PASS epg_extra_oom falha=%d pedidos=%d canais=%d\n",falhar_na,pedidos,canais);
  return 0;
}
