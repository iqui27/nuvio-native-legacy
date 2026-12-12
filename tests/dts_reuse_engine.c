/* Real FFmpeg contexts and packets; reuse the authenticated file-range fixture. */
#define NV_DTS_FFMPEG
#include "../src/dts/dts_engine.c"
#define main original_engine_fixture
#include "dts_engine.c"
#undef main

static void drain(DtsEngine *e, const char *dir, int pass, double target, int stream) {
  char name[2048];snprintf(name,sizeof name,"%s/%d.aac",dir,pass);
  FILE *out=fopen(name,"wb");assert(out);
  DtsFrame f;int r,audio=0,video=0;int64_t previous=INT64_MIN;
  while((r=dts_engine_next(e,&f))>0) {
    if(f.kind==DTS_VIDEO) { video++;continue; }
    if(f.kind!=DTS_AUDIO) continue;
    assert(f.stream_index==stream && f.pts_ns>=previous);
    assert(f.pts_ns+f.duration_ns>(int64_t)(target*1e9));
    if(!audio) assert(f.pts_ns<(int64_t)((target+0.06)*1e9));
    previous=f.pts_ns;audio++;
    if(!strcmp(e->info.audio_codec,"aac")) { aac_adts(out,&f);assert(fwrite(f.data,1,f.size,out)==(size_t)f.size); }
  }
  check(e,r);fclose(out);assert(audio>20 && video>10);
}
static int probe_yes(void) { return 1; }
static int probe_no(void) { return 0; }

int main(int argc,char **argv) {
  assert(argc==6);DtsEngine *e=dts_engine_create();assert(e);
  dts_engine_set_http_workers(4);dts_engine_dv(e,1);
  check(e,dts_engine_open(e,argv[1],HEADERS,1,0,0));
  AVFormatContext *fmt=e->fmt;AVIOContext *io=e->io;
  drain(e,argv[2],0,0,1);
  unsigned downloaded=__atomic_load_n(&requests,__ATOMIC_RELAXED);
  /* Forward/backward/zero and EOF -> track switch reuse actual contexts and
   * cached bytes. Different tones prove old decoder/FIFO output is gone. */
  const int streams[]={2,1,2,1,3,4,1};
  const double targets[]={1.2,0,2.1,0.15,1,0,0.5};
  for(unsigned i=0;i<sizeof streams/sizeof *streams;i++) {
    check(e,dts_engine_audio(e,streams[i],0,targets[i]));
    assert(e->fmt==fmt && e->io==io && e->info.audio_stream==streams[i]);
    assert(!strcmp(e->info.audio_codec,streams[i]==3?"ac3":streams[i]==4?"eac3":"aac"));
    drain(e,argv[2],(int)i+1,targets[i],streams[i]);
    assert(__atomic_load_n(&requests,__ATOMIC_RELAXED)==downloaded);
  }
  assert(dts_engine_audio(e,0,0,0)<0 && e->info.audio_stream==1);
  assert(dts_engine_audio(e,99,0,0)<0 && dts_engine_audio(e,1,0,NAN)<0);
  check(e,dts_engine_seek(e,0));drain(e,argv[2],8,0,1);
  dts_engine_cancel(e);assert(dts_engine_audio(e,2,0,0)<0);
  dts_engine_destroy(e);
  e=dts_engine_create();dts_engine_dv(e,0);
  check(e,dts_engine_open(e,argv[1],HEADERS,1,0,0));
  assert(dts_engine_audio(e,3,0,0)<0); /* Native AC-3 passthrough stays DV-only. */
  check(e,dts_engine_receiver_core(e,probe_yes,0,0));
  assert(!strcmp(e->info.audio_codec,"aac")); /* 44.1 kHz is not the receiver carrier. */
  check(e,dts_engine_audio(e,2,0,0));
  check(e,dts_engine_receiver_core(e,probe_no,0,0));
  assert(!strcmp(e->info.audio_codec,"aac"));
  check(e,dts_engine_receiver_core(e,probe_yes,0,0));
  assert(e->passthrough && !strcmp(e->info.audio_codec,NV_DTS_CORE_PCM));
  assert(e->info.channels==2 && e->info.sample_rate==48000);
  DtsFrame burst;
  do { assert(dts_engine_next(e,&burst)>0); } while(burst.kind!=DTS_AUDIO);
  assert(burst.stream_index==2 && burst.size==2048 && burst.pts_ns>=0);
  assert(!memcmp(burst.data,"\x72\xf8\x1f\x4e\x0b\x00",6));
  assert(!memcmp(burst.data+8,"\xfe\x7f\x01\x80",4));
  const unsigned char *last=burst.data+burst.size-1;
  assert(*last==0 && nv_dts_core_burst(burst.data+8,9,(unsigned char[NV_DTS_CORE_BURST_MAX]){0})==0);
  check(e,dts_engine_receiver_core(e,probe_no,0,1));
  assert(!e->passthrough && !strcmp(e->info.audio_codec,"aac") && e->info.audio_stream==2);
  dts_engine_destroy(e);

  /* Full-rate DTS-I occupies the complete DTS-I period and leaves no room
   * for the IEC preamble. The receiver route must stay conversion from the
   * start; the half-rate track beside it remains valid PCM carrier input. */
  e=dts_engine_create();dts_engine_dv(e,0);
  check(e,dts_engine_open(e,argv[3],HEADERS,2,0,0));
  check(e,dts_engine_receiver_core(e,probe_yes,0,0));
  assert(e->receiver_core && !e->receiver_fit && !e->passthrough && !strcmp(e->info.audio_codec,"aac"));
  assert(e->info.audio_stream==2);
  check(e,dts_engine_audio(e,1,0,0));
  check(e,dts_engine_receiver_core(e,probe_yes,0,0));
  assert(e->receiver_core && e->receiver_fit && e->passthrough && !strcmp(e->info.audio_codec,NV_DTS_CORE_PCM));
  do { assert(dts_engine_next(e,&burst)>0); } while(burst.kind!=DTS_AUDIO);
  assert(burst.stream_index==1 && burst.size==2048 && !memcmp(burst.data,"\x72\xf8\x1f\x4e\x0b\x00",6));
  /* The same per-packet check applies when the user changes tracks after the
   * probe: full-rate falls back to conversion, half-rate becomes PCM again. */
  check(e,dts_engine_audio(e,2,0,0));
  assert(e->receiver_core && !e->receiver_fit && !e->passthrough && !strcmp(e->info.audio_codec,"aac"));
  check(e,dts_engine_audio(e,1,0,0));
  assert(e->receiver_core && e->receiver_fit && e->passthrough && !strcmp(e->info.audio_codec,NV_DTS_CORE_PCM));
  dts_engine_destroy(e);

  /* A positive output probe is route state even when playback starts on
   * 44.1 kHz DTS. Switching to the compatible 48 kHz track activates the
   * carrier without requiring a second probe or a native reload first. */
  e=dts_engine_create();dts_engine_dv(e,0);
  check(e,dts_engine_open(e,argv[3],HEADERS,3,0,0));
  check(e,dts_engine_receiver_core(e,probe_yes,0,0));
  assert(e->receiver_core && !e->receiver_fit && !e->passthrough && !strcmp(e->info.audio_codec,"aac"));
  check(e,dts_engine_audio(e,1,0,0));
  assert(e->receiver_core && e->receiver_fit && e->passthrough && !strcmp(e->info.audio_codec,NV_DTS_CORE_PCM));
  dts_engine_destroy(e);

  /* The scan uses the same target cut as playback. Before 0.99 s this file
   * has half-rate packets, but the frames that actually reach the receiver
   * after the resume point become full-rate and must keep conversion. */
  e=dts_engine_create();dts_engine_dv(e,0);
  check(e,dts_engine_open(e,argv[4],HEADERS,1,0,0.99));
  check(e,dts_engine_receiver_core(e,probe_yes,0,0.99));
  assert(e->receiver_core && !e->receiver_fit && !e->passthrough && !strcmp(e->info.audio_codec,"aac"));
  dts_engine_destroy(e);
  e=dts_engine_create();dts_engine_dv(e,0);
  check(e,dts_engine_open(e,argv[4],HEADERS,1,0,0.5));
  check(e,dts_engine_receiver_core(e,probe_yes,0,0.5));
  assert(e->receiver_core && e->receiver_fit && e->passthrough && !strcmp(e->info.audio_codec,NV_DTS_CORE_PCM));
  do { assert(dts_engine_next(e,&burst)>0); } while(burst.kind!=DTS_AUDIO);
  assert(burst.stream_index==1 && burst.size==2048 && burst.pts_ns+burst.duration_ns>(int64_t)(0.5*1e9));
  dts_engine_destroy(e);

  /* A live switch happens after the worker already read ahead. The scan must
   * rewind to the switch target before judging packets: this file is full-rate
   * there, even though the demux cursor is already in the later half-rate part. */
  e=dts_engine_create();dts_engine_dv(e,0);
  check(e,dts_engine_open(e,argv[5],HEADERS,2,0,0));
  check(e,dts_engine_receiver_core(e,probe_yes,0,0));
  assert(e->receiver_core && !e->receiver_fit && !e->passthrough && !strcmp(e->info.audio_codec,"aac"));
  int64_t ahead_ns=0;int read_ahead=0;
  while(read_ahead<350 && ahead_ns<(int64_t)(2.3*1e9) && dts_engine_next(e,&burst)>0) {
    if(burst.pts_ns>ahead_ns) ahead_ns=burst.pts_ns;
    read_ahead++;
  }
  assert(ahead_ns>=(int64_t)(2.3*1e9));
  check(e,dts_engine_audio(e,1,0,0.5));
  assert(e->receiver_core && !e->receiver_fit && !e->passthrough && !strcmp(e->info.audio_codec,"aac"));
  do { assert(dts_engine_next(e,&burst)>0); } while(burst.kind!=DTS_AUDIO);
  assert(burst.stream_index==1 && burst.pts_ns+burst.duration_ns>(int64_t)(0.5*1e9));
  dts_engine_destroy(e);
  /* Combined B+C: track reuse keeps B's session audio route snapshot. */
  e=dts_engine_create();dts_engine_dv(e,1);dts_engine_audio_route(e,0,0,NV_DTS_ROUTE_NATIVE);
  check(e,dts_engine_open(e,argv[1],HEADERS,1,0,0));
  assert(e->passthrough && !strcmp(e->info.audio_codec,"dts")); /* native DTS */
  fmt=e->fmt;
  check(e,dts_engine_audio(e,2,0,0.5));
  assert(e->fmt==fmt && e->passthrough && !strcmp(e->info.audio_codec,"dts"));
  drain(e,argv[2],20,0.5,2);
  check(e,dts_engine_audio(e,3,0,0));
  assert(e->passthrough && !strcmp(e->info.audio_codec,"ac3"));
  dts_engine_destroy(e);
  e=dts_engine_create();dts_engine_dv(e,1);dts_engine_audio_route(e,0,0,1); /* DTS Off */
  check(e,dts_engine_open(e,argv[1],HEADERS,3,0,0));
  assert(dts_engine_audio(e,1,0,0)<0 && e->info.audio_stream==3); /* DTS refused */
  check(e,dts_engine_audio(e,4,0,0));
  assert(e->passthrough && !strcmp(e->info.audio_codec,"eac3"));
  dts_engine_destroy(e);
  e=dts_engine_create();dts_engine_dv(e,1);dts_engine_audio_route(e,0,2,0); /* fixed AC-3 */
  check(e,dts_engine_open(e,argv[1],HEADERS,1,0,0));
  assert(!e->passthrough && !strcmp(e->info.audio_codec,"ac3") && e->info.channels==6);
  check(e,dts_engine_audio(e,4,0,0));
  assert(!e->passthrough && !strcmp(e->info.audio_codec,"ac3") && e->info.channels==6);
  dts_engine_destroy(e);
  puts("Real FFmpeg: seek/track/EOF reuse, cached bytes, DTS/AAC and AC3/EAC3 transitions, cancel and validation passed.");
  return 0;
}
