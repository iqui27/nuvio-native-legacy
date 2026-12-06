// LG DTS row: On (AC3 5.1) = 0, Off = 1, saved as dtsAc3Local; the three
// modes of dtsSaidaLocal before (0 AAC, 1 AC3, 2 Off) migrate on read.
#include "ajustes.h"
#define NV_WEBOS 1
#include "../src/ajustes.c"
#include <assert.h>
void avisos_tv_linha(char *line,size_t cap,char *model,size_t model_cap){if(cap)line[0]=0;if(model_cap)model[0]=0;}
static int run(const char *linha){
  char dir[]="/tmp/nuvio-dts-mig-XXXXXX",p[600];assert(mkdtemp(dir));
  snprintf(p,sizeof p,"%s/ajustes.txt",dir);FILE*f=fopen(p,"w");if(linha)fputs(linha,f);fclose(f);
  setenv("NUVIO_DADOS",dir,1);dados_iniciar(dir);snprintf(dirAjustes,sizeof dirAjustes,"%s",dir);
  for(int i=0;i<AJ_N;i++)valor[i]=valorPadrao[i];
  ajustes_dir(dir);return valor[AJ_DTS_AC3];
}
int main(void){
  assert(SDL_Init(SDL_INIT_TIMER)==0);assert(txt_iniciar("deploy/app",1));ajustes_iniciar();
  assert(run(NULL)==0 && ajustes_dts_ac3() && !ajustes_dts_desligado());
  assert(run("dtsSaidaLocal 0\n")==0 && ajustes_dts_ac3());
  assert(run("dtsSaidaLocal 1\n")==0 && ajustes_dts_ac3());
  assert(run("dtsSaidaLocal 2\n")==1 && !ajustes_dts_ac3() && ajustes_dts_desligado());
  assert(run("dtsSaidaLocal 2\ndtsAc3Local 0\n")==0);
  assert(run("dtsAc3Local 1\n")==1 && ajustes_dts_desligado());
  puts("PASS ajustes_dts_lg");return 0;
}
