#include "../src/sense_movimento.h"
#include <assert.h>
#include <math.h>
int main(void) {
  for (int hz=30; hz<=120; hz*=2) {
    float t=0;
    for(int i=0;i*1000<420*hz;i++){
      float next=sense_tempo(t,1.0f/hz,0,0);
      assert(sense_expansao(next)<=sense_expansao(t));
      t=next;
    }
    assert(t==1);
    for(int i=0;i*1000<320*hz;i++) t=sense_tempo(t,1.0f/hz,1,0);
    assert(t==0);
  }
  assert(sense_expansao(.5f)==.5f);
  assert(sense_tempo(.5f,0,0,1)==1 && sense_tempo(.5f,0,1,1)==0);
  float mid=sense_tempo(0,.21f,0,0);
  assert(fabsf(sense_tempo(mid,.16f,1,0))<.00001f);
  SenseMov m={.alvo=-1};
  float f[3];
  sense_pesos(&m,0,0,1,f);
  sense_pesos(&m,1,10,0,f);
  sense_pesos(&m,2,130,0,f);
  assert(f[1]==.875f && f[0]==.125f && f[2]==0);
  sense_pesos(&m,2,370,0,f);
  assert(f[2]==1 && f[1]==0);
  for(uint32_t i=0;i<10000;i++) {
    sense_pesos(&m,i%3,UINT32_MAX-5000+i*9,0,f);
    assert(fabsf(f[0]+f[1]+f[2]-1)<.00001f);
  }
  sense_pesos(&m,-1,100000,1,f);
  assert(f[0]+f[1]+f[2]==0);
  return 0;
}
