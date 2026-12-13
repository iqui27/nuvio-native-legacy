#include "guiav5.h"
#include <assert.h>
#include <string.h>
int main(void){
  G5Item out[2];
  const char *json="{\"episodes\":{\"1\":[{\"id\":\"111\",\"title\":\"Pilot\",\"episode_num\":1,\"container_extension\":\"mkv\",\"info\":{\"movie_image\":\"https://img.test/episode.jpg\",\"plot\":\"Episode plot\"}}],\"2\":[{\"id\":222,\"title\":\"Return\",\"episode_num\":1}]}}";
  assert(g5_parse_episodes(json,1,out,2)==1);
  assert(!strcmp(out[0].id,"111")&&out[0].kind==G5_EPISODE&&out[0].season==1);
  assert(!strcmp(out[0].poster,"https://img.test/episode.jpg")&&!strcmp(out[0].plot,"Episode plot"));
  assert(g5_parse_episodes(json,2,out,2)==1&&!strcmp(out[0].id,"222"));
  assert(g5_parse_episodes(json,3,out,2)==0);
  {int s[4];assert(g5_parse_seasons(json,s,4)==2&&s[0]==1&&s[1]==2);
   const char *desordem="{\"seasons\":[],\"episodes\":{\"10\":[],\"2\":[{\"id\":\"9\",\"title\":\"x\",\"info\":{\"duration_secs\":3540}}],\"x\":[],\"2\":[]}}";
   assert(g5_parse_seasons(desordem,s,4)==2&&s[0]==2&&s[1]==10);
   assert(g5_parse_episodes(desordem,2,out,2)==1&&out[0].duration==59);
   assert(g5_parse_seasons(desordem,s,1)==1&&s[0]==2);
   assert(g5_parse_seasons("{\"episodes\":[]}",s,4)==-1&&g5_parse_seasons("{}",s,4)==-1);}
}
