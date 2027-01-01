// F07 over the REAL Android backend (src/video_android.c) with a fake JNI:
// the player arms the next open with its cache limit, the limit crosses JNI
// only when it changes and BEFORE the open, a trailer (never armed) goes out
// with the cache off and at 100%, a player session re-applies its volume
// after each Kotlin open (source change / reconnection), the gain is not
// re-sent when unchanged, and the Kotlin reports land in cacheboost.
#define NV_ANDROID 1
#define NV_ANDROID_AUDIO_DELAY_EXPERIMENT 1   // as in the APK (tools/android.sh)
#include <SDL2/SDL.h>
void *SDL_AndroidGetJNIEnv(void);
void *SDL_AndroidGetActivity(void);
// Sample stamps come from nv_ticks64 since a877c0f7c; drive it from the fake clock.
#define NV_TICKS_H
#include <stdint.h>
static uint64_t nv_ticks64(void);
#include "../src/video_android.c"
// capmkv.c (capitulos do MKV) nao faz parte deste teste.
int juntos_precarregando(void) { return 0; }
int player_eh_canal(void) { return 0; }
int stream_kbps_atual(void) { return 0; }
const Stream *stream_fonte_reproducao(const char *u, const char *c) { (void)u; (void)c; return NULL; }
int stream_kbps(const Stream *s) { (void)s; return 0; }
int xtream_url_limitada(const char *u) { (void)u; return 0; }
int xtream_conexoes_limitadas(void) { return 0; }
int xtream_conta_ler(XtreamConta *c) { memset(c, 0, sizeof *c); return 0; }
void capmkv_iniciar(const char *u) { (void)u; }
void capmkv_zerar(void) {}
double capmkv_creditos(double d) { (void)d; return 0.0; }
#include "../src/cacheboost.c"
#ifdef LEGSYNC_AUDIO_TRECHOS
#include "video_android_reserva_stub.h"
#else
#include "../src/audsync.c"   // F06 nativeAudioEstado feeds the boost state too
#endif
#include "../src/velocidade.c" // #202 speed
#include <assert.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

static struct JNINativeInterface_ jni;
static const struct JNINativeInterface_ *env = &jni;
static unsigned relogio = 100;
static int semEnv;
void *SDL_AndroidGetJNIEnv(void) { return semEnv ? NULL : &env; }
void *SDL_AndroidGetActivity(void) { return NULL; }
Uint32 SDL_GetTicks(void) { return relogio; }
Uint64 SDL_GetTicks64(void) { return relogio; }
static uint64_t nv_ticks64(void) { return relogio; }
// Mutexes reais (pthread) em vez de ponteiro falso: video_parar passou a
// limpar legTexto sob travaLeg, entao o fixture precisa de Lock/Unlock de
// verdade para o que o produto exercita (JNI de legenda/posicao pode correr
// em paralelo com o fio principal no replay do harness).
SDL_mutex *SDL_CreateMutex(void) {
  pthread_mutex_t *m = malloc(sizeof *m);
  if (m) pthread_mutex_init(m, NULL);
  return (SDL_mutex *)m;
}
int SDL_LockMutex(SDL_mutex *m) { return m ? pthread_mutex_lock((pthread_mutex_t *)m) : -1; }
int SDL_UnlockMutex(SDL_mutex *m) { return m ? pthread_mutex_unlock((pthread_mutex_t *)m) : -1; }
void SDL_DestroyMutex(SDL_mutex *m) {
  if (!m) return;
  pthread_mutex_destroy((pthread_mutex_t *)m);
  free(m);
}
void marco(const char *s) { (void)s; }
const char *ling_audio(void) { return ""; }
const char *ling_audio_preferido(void) { return ""; }
int ajustes_audio_normalizar(void) { return 0; }
static int presetManual;
int ajustes_buffer_preset(void) { return presetManual; }
static int tunneling;
int ajustes_tunneling(void) { return tunneling; }
#ifndef NV_TESTE_AUDIOEXT_REAL
// Selecting a track from the title must never enter the donor path.
void audioext_definir_faixa(int stream) { (void)stream; abort(); }
void audioext_lembrar_faixa_serie(const AudioExtFaixa *f) { (void)f; abort(); }
#endif
static int pressao = -1;   // last tex_pressao_reproducao() value
void tex_pressao_reproducao(int l) { pressao = l; }

// Call log: 'A' open, 'C<n>' cache(n), 'G<n>' ganho(n), 'V<n>' velocidade(n), 'P' stop,
// 'T<id>;' titulo(id) (warm resume #492), 'D' descartarGuardado().
static char registro[512];
static void anota(const char *s) { strncat(registro, s, sizeof registro - strlen(registro) - 1); }
static int semCache;

static jobject JNICALL global(JNIEnv *e, jobject o) { (void)e; return o; }
static jmethodID JNICALL metodo(JNIEnv *e, jclass c, const char *nome, const char *sig) {
  (void)e; (void)c; (void)sig;
  if (!strcmp(nome, "abrir")) return (jmethodID)(uintptr_t)10;
  if (!strcmp(nome, "abrirPosicao")) return (jmethodID)(uintptr_t)11;
  if (!strcmp(nome, "parar")) return (jmethodID)(uintptr_t)12;
  if (!strcmp(nome, "cache")) return semCache ? NULL : (jmethodID)(uintptr_t)13;
  if (!strcmp(nome, "ganho")) return semCache ? NULL : (jmethodID)(uintptr_t)14;
  if (!strcmp(nome, "buffer")) return semCache ? NULL : (jmethodID)(uintptr_t)16;
  if (!strcmp(nome, "cacheTitle")) return semCache ? NULL : (jmethodID)(uintptr_t)17;
  if (!strcmp(nome, "descartarGuardado")) return semCache ? NULL : (jmethodID)(uintptr_t)18;
  if (!strcmp(nome, "escolher")) {
    assert(!strcmp(sig, "(II)V"));
    return (jmethodID)(uintptr_t)19;
  }
  if (!strcmp(nome, "velocidade")) return semCache ? NULL : (jmethodID)(uintptr_t)15;
  if (!strcmp(nome, "destinoConferido")) return semCache ? NULL : (jmethodID)(uintptr_t)20;
  if (!strcmp(nome, "preparar")) return (jmethodID)(uintptr_t)21;
  if (!strcmp(nome, "destinoEsquecer")) return semCache ? NULL : (jmethodID)(uintptr_t)22;
  return (jmethodID)(uintptr_t)1;
}
// The fake jstring is the ASCII text itself, so the call log can print it.
static jstring JNICALL texto(JNIEnv *e, const jchar *u, jsize n) {
  char *t = malloc((size_t)n + 1);
  (void)e;
  for (jsize i = 0; i < n; i++) t[i] = (char)u[i];
  t[n] = 0;
  return (jstring)t;
}
static void JNICALL apagar(JNIEnv *e, jobject o) { (void)e; free(o); }
static jboolean JNICALL temExcecao(JNIEnv *e) { (void)e; return 0; }
static void JNICALL limparExcecao(JNIEnv *e) { (void)e; }
static void JNICALL chamar(JNIEnv *e, jclass c, jmethodID m, ...) {
  char b[24];
  va_list ap;
  (void)e; (void)c;
  va_start(ap, m);
  switch ((uintptr_t)m) {
    case 10: case 11: anota("A"); break;
    case 12: anota("P"); break;
    case 13: snprintf(b, sizeof b, "C%d", va_arg(ap, jint)); anota(b); break;
    case 14: snprintf(b, sizeof b, "G%d", va_arg(ap, jint)); anota(b); break;
    case 15: snprintf(b, sizeof b, "V%d", va_arg(ap, jint)); anota(b); break;
    case 16: snprintf(b, sizeof b, "B%d", va_arg(ap, jint)); anota(b); break;
    case 17: anota("T"); anota((const char *)va_arg(ap, jstring)); anota(";"); break;
    case 18: anota("D"); break;
    case 20: anota("F"); anota((const char *)va_arg(ap, jstring)); (void)va_arg(ap, jstring);
             anota(">"); anota((const char *)va_arg(ap, jstring)); anota(";"); break;
    case 21: anota("R"); break;
    case 22: anota("E"); anota((const char *)va_arg(ap, jstring)); anota(";"); break;
    case 19: {
      jint tipo = va_arg(ap, jint);
      jint numero = va_arg(ap, jint);
      snprintf(b, sizeof b, "E%d:%d;", tipo, numero);
      anota(b);
      break;
    }
    default: break;
  }
  va_end(ap);
}

// What Kotlin does around each open: liberar() starts a new session, then the
// new AudioTrack reports its output.
static void audioSessao(int geracao) {
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaReset(&env, NULL, geracao);
}
static void audioPcm(int geracao) {
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaModo(&env, NULL, geracao, JNI_TRUE, JNI_FALSE, JNI_FALSE);
}
static int audioQuadro(void) { return Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioAtrasoMs(&env, NULL); }

int main(void) {
  jni.NewGlobalRef = global; jni.GetStaticMethodID = metodo;
  jni.NewString = texto; jni.DeleteLocalRef = apagar;
  jni.ExceptionCheck = temExcecao; jni.ExceptionClear = limparExcecao;
  jni.CallStaticVoidMethod = chamar;
  Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar(&env, (jclass)(uintptr_t)3);
#ifdef LEGSYNC_AUDIO_TRECHOS
  assert(Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncDisponivel(&env, NULL));
  assert(backendTeste == &reservaAudio);
  mAudioSyncAssumir = NULL;
  ligarReservaAudio();
  assert(!backendTeste);
  assert(!Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncDisponivel(&env, NULL));
  assert(resolverMetodosEm(&env, (jclass)(uintptr_t)3));
#else
  assert(!Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncDisponivel(&env, NULL));
#endif

  // A trailer before any player: no cache call (0 is Kotlin's default), no gain.
  registro[0] = 0;
  assert(video_tocar("https://example.invalid/trailer.mp4"));
  assert(!strcmp(registro, "A"));
  assert(pressao == 0);   // trailer: home art stays, texture cap untouched

  // Failed open does not leave the texture cap on.
  pressao = -1; semEnv = 1;
  assert(!video_tocar("https://example.invalid/trailer.mp4"));
  semEnv = 0;
  assert(pressao == -1);

  // The address the source check followed reaches Kotlin before the open or the
  // preparation of that same URL, once.
  video_android_destino_lembrar("https://a.invalid/x", "https://cdn.invalid/1", "", 7);
  registro[0] = 0;
  assert(video_tocar("https://example.invalid/trailer.mp4") && !strcmp(registro, "A"));
  registro[0] = 0;
  assert(video_tocar("https://a.invalid/x"));
  assert(!strcmp(registro, "Fhttps://a.invalid/x>https://cdn.invalid/1;A"));
  registro[0] = 0;
  assert(video_tocar("https://a.invalid/x") && !strcmp(registro, "A"));
  Java_space_nuvio_nativelegacy_NvPlayer_nativePreparoRede(&env, NULL, JNI_TRUE);
  video_android_destino_lembrar("https://a.invalid/x", "https://cdn.invalid/2", "", 7);
  registro[0] = 0;
  assert(video_precarregar("https://a.invalid/x", "", 0, 0, 0, 0, 5, "", 0));
  assert(!strcmp(registro, "Fhttps://a.invalid/x>https://cdn.invalid/2;R"));
  Java_space_nuvio_nativelegacy_NvPlayer_nativePreparoRede(&env, NULL, JNI_FALSE);
  // The source was given up: both the pending address here and the one kept in
  // Kotlin go away, for that URL only.
  assert(video_tocar("https://a.invalid/x"));
  video_android_destino_lembrar("https://a.invalid/x", "https://cdn.invalid/3", "", 7);
  video_android_destino_lembrar("https://b.invalid/y", "https://cdn.invalid/4", "", 7);
  registro[0] = 0;
  video_android_destino_esquecer();
  assert(!strcmp(registro, "Ehttps://a.invalid/x;"));
  registro[0] = 0;
  assert(video_tocar("https://a.invalid/x") && !strcmp(registro, "A"));
  registro[0] = 0;
  assert(video_tocar("https://b.invalid/y") && !strcmp(registro, "Fhttps://b.invalid/y>https://cdn.invalid/4;A"));

  // Player session, cache 512: the limit goes BEFORE the open; volume 100 is
  // not sent.
  cacheboost_sessao();
  registro[0] = 0;
  cacheboost_backend_cache(512);
  assert(video_tocar_posicao("https://example.invalid/filme.mkv", 0));
  assert(!strcmp(registro, "C512A"));
  assert(Java_space_nuvio_nativelegacy_NvPlayer_nativePartidaPermitida(&env, NULL, sessao));
  assert(!Java_space_nuvio_nativelegacy_NvPlayer_nativePartidaPermitida(&env, NULL, sessao - 1));
  video_velocidade(200);
  assert(!Java_space_nuvio_nativelegacy_NvPlayer_nativePartidaPermitida(&env, NULL, sessao));
  video_velocidade(100);
  assert(pressao == 1);   // full-screen player caps the texture cache

  // WARM RESUME (#492): the title armed with the cache crosses JNI before the
  // open, once per change; the next open of the same title does not resend it.
  registro[0] = 0;
  cacheboost_backend_cache(512);
  cacheboost_backend_titulo("tt1:2:3");
  presetManual = 3;
  cacheboost_backend_buffer(0);  // manual reduzido pela RAM
  assert(video_tocar_posicao("https://example.invalid/filme.mkv", 0));
  assert(!Java_space_nuvio_nativelegacy_NvPlayer_nativePartidaPermitida(&env, NULL, sessao));
  presetManual = 0;
  assert(!strcmp(registro, "Ttt1:2:3;A"));
  registro[0] = 0;
  cacheboost_backend_cache(512);
  cacheboost_backend_titulo("tt1:2:3");
  assert(video_tocar_posicao("https://example.invalid/filme.mkv", 120));
  assert(!strcmp(registro, "A"));
  // Reconnection reopen keeps the title; a title armed only for a trailer
  // (never armed with cache) is ignored: the trailer sends the empty id.
  registro[0] = 0;
  assert(abrirSessao(0, 0));
  assert(!strcmp(registro, "A"));
  registro[0] = 0;
  cacheboost_backend_titulo("tt9");   // armed title without arming the cache
  assert(video_tocar("https://example.invalid/trailer-x.mp4"));
  assert(!strcmp(registro, "C0T;A"));
  assert(!tituloArmado[0] && !tituloSessao[0]);
  // Profile switch / setting off: the drop order reaches Kotlin.
  registro[0] = 0;
  cacheboost_backend_descartar();
  assert(!strcmp(registro, "D"));
  // Back to the player session the next blocks expect.
  cacheboost_sessao();
  registro[0] = 0;
  cacheboost_backend_cache(512);
  assert(video_tocar_posicao("https://example.invalid/filme.mkv", 0));
  assert(!strcmp(registro, "C512A"));

  // The person raises to 150%: sent once per change, not when unchanged.
  registro[0] = 0;
  for (int i = 0; i < 5; i++) cacheboost_backend_ganho(cacheboost_volume_passo(1));
  assert(cacheboost_volume() == 150);
  cacheboost_backend_ganho(150);
  assert(!strcmp(registro, "G110G120G130G140G150"));
  cacheboost_backend_ganho(999);   // clamped to 200
  assert(strstr(registro, "G200"));
  cacheboost_backend_ganho(150);

  // Reconnection reopen of the SAME video: no new arm, same cache (not re-sent),
  // and the volume is re-applied after the open (Kotlin starts each open at 100).
  registro[0] = 0;
  assert(abrirSessao(0, 0));
  assert(!strcmp(registro, "AG150"));

  // Source change inside the title: the player arms again (same limit, not
  // re-sent) and the volume follows the new open.
  registro[0] = 0;
  cacheboost_backend_cache(512);
  assert(video_tocar_posicao("https://example.invalid/outra-fonte.mkv", 30));
  assert(!strcmp(registro, "AG150"));

  // Live channel (player arms 0): cache off crosses JNI before the open.
  registro[0] = 0;
  cacheboost_backend_cache(0);
  assert(video_tocar("https://example.invalid/canal.ts"));
  assert(!strncmp(registro, "C0A", 3));

  // A trailer after the player: unarmed -> cache stays off, NO boost although
  // the C session volume is still 150.
  cacheboost_backend_cache(1024);
  assert(video_tocar_posicao("https://example.invalid/filme2.mkv", 0));
  registro[0] = 0;
  assert(video_tocar("https://example.invalid/trailer2.mp4"));
  assert(!strcmp(registro, "C0A"));

  // Stopped player: a late gain change does not reach Kotlin.
  video_parar();
  registro[0] = 0;
  cacheboost_backend_ganho(180);
  assert(!registro[0]);

  // Kotlin reports -> cacheboost.
  Java_space_nuvio_nativelegacy_NvPlayer_nativeCache(&env, NULL, CB_CACHE_ATIVO, 1024, 512, 40);
  assert(cacheboost_cache().estado == CB_CACHE_ATIVO && cacheboost_cache().limiteMb == 512);
  Java_space_nuvio_nativelegacy_NvPlayer_nativeCache(&env, NULL, CB_CACHE_DISCO_CHEIO, 1024, 0, 0);
  assert(cacheboost_cache_aviso() != NULL);
  cacheboost_sessao(); cacheboost_volume_passo(1); cacheboost_volume_passo(1);
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioEstado(&env, NULL, 2);   // F06 tap: bitstream
  assert(cacheboost_volume() == 100 && cacheboost_volume_teto() == 100);

  // #202 SPEED: sent once the open is ready, never twice for the same value,
  // and again after a reopen of the same playback (the new ExoPlayer is 1x).
  cacheboost_sessao();
  assert(video_velocidade_suportada());
  assert(video_tocar_posicao("https://example.invalid/rapido.mkv", 0));
  registro[0] = 0;
  video_velocidade(150);
  video_bombear();
  assert(!registro[0]);                       // not ready yet: waits
  Java_space_nuvio_nativelegacy_NvPlayer_nativeEvento(&env, NULL, 1, 60000, 0);
  video_bombear(); video_bombear();
  assert(!strcmp(registro, "V150"));
  assert(video_velocidade_atual() == 150);
  registro[0] = 0;
  video_taxa_sync(950); video_bombear();
  assert(!strcmp(registro, "V143") && video_velocidade_atual() == 150);
  registro[0] = 0;
  video_taxa_sync(1000); video_bombear();
  assert(!strcmp(registro, "V150"));
  /* Sample stamps use nv_ticks64() since a877c0f7c (old webOS SDL lacks
     SDL_GetTicks64): bracket each with the fake clock, advanced between samples. */
  Uint64 stamp, first, t0 = nv_ticks64();
  Java_space_nuvio_nativelegacy_NvPlayer_nativePos(&env, NULL, 12500, 15000, 0, 0, sessao);
  Uint64 t1 = nv_ticks64(); relogio += 20;
  assert(video_pos_amostra(&first) == 12.5 && first >= t0 && first <= t1);
  t0 = nv_ticks64();
  Java_space_nuvio_nativelegacy_NvPlayer_nativePos(&env, NULL, 12500, 15000, 0, 0, sessao);
  assert(video_pos_amostra(&stamp) == 12.5 && stamp >= t0 && stamp <= nv_ticks64() && stamp > first);
  registro[0] = 0;
  assert(abrirSessao(0, 0));                     // reconnection / same playback
  Java_space_nuvio_nativelegacy_NvPlayer_nativeEvento(&env, NULL, 1, 60000, 0);
  video_bombear();
  assert(!strcmp(registro, "AV150"));
  registro[0] = 0;
  video_velocidade(100);                      // player closes: back to 1x
  video_bombear();
  assert(!strcmp(registro, "V100"));
  registro[0] = 0;
  assert(video_tocar("https://example.invalid/trailer3.mp4"));
  Java_space_nuvio_nativelegacy_NvPlayer_nativeEvento(&env, NULL, 1, 60000, 0);
  video_bombear();
  assert(!strcmp(registro, "A"));            // the trailer is never sped up

  // Personal speed remains available: Kotlin switches passthrough to PCM.
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioEstado(&env, NULL, 2);
  assert(!video_velocidade_bloqueada());
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioEstado(&env, NULL, 1);
  assert(!video_velocidade_bloqueada());
  // The player MEASURED 1x after "ok": refused -> back to 1x in the pipeline,
  // the row gone, later requests ignored.
  video_velocidade(150); video_bombear();
  registro[0] = 0;
  video_velocidade_recusada(); video_bombear();
  assert(!strcmp(registro, "V100"));
  assert(!video_velocidade_suportada() && video_velocidade_atual() == 100);
  video_velocidade(200); video_bombear();
  assert(!strcmp(registro, "V100"));

  // #338: buffer MiB crosses before open, once per change, with invalid sizes reset.
  registro[0] = 0;
  cacheboost_backend_buffer(128);
  assert(video_tocar("https://example.invalid/buffer.mkv"));
  assert(strstr(registro, "B128") && strstr(registro, "B128") < strchr(registro, 'A'));
  registro[0] = 0;
  assert(abrirSessao(0, 0));
  assert(!strchr(registro, 'B'));
  registro[0] = 0;
  cacheboost_backend_buffer(999);
  assert(abrirSessao(0, 0));
  assert(strstr(registro, "B0"));
  { VideoStats st;
    Java_space_nuvio_nativelegacy_NvPlayer_nativeStats(&env, NULL, 1000, 25000, 150000, 2, 4, 12, 3, 100, NULL, 50000, 80, 1);
    video_estatisticas(&st);
    assert(st.bytes == 1000 && st.bufferSeg == 25 && st.bufferAlvoSeg == 150 && st.quadrosPerdidos == 3);
    assert(st.conexoes == 2 && st.poolConexoes == 4);
    assert(abrirSessao(0, 0));
    video_estatisticas(&st);
    assert(st.bytes == -1 && st.bufferSeg < 0);
  }
  // AUDIO DELAY: the value the frame release reads follows the title through a
  // reconnection and a reopening, and never reaches a trailer.
  cacheboost_backend_cache(256);
  assert(video_tocar_posicao("https://example.invalid/filme.mkv", 0));
  audioSessao(1); audioPcm(1);
  assert(video_audio_atraso_suportado() && audioQuadro() == 0);
  video_audio_atraso_definir(200);
  assert(video_audio_atraso_obter() == 200 && audioQuadro() == 200);
  // Row indices differ from the track numbers passed to NvPlayer.escolher.
  nAudio = 2;
  faixaAudio[0].numero = 3;
  faixaAudio[1].numero = 7;
  registro[0] = 0;
  video_escolher_audio(1);
  assert(video_audio_atual() == 1 && !strcmp(registro, "E0:7;"));
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaModo(&env, NULL, 1, JNI_FALSE, JNI_FALSE, JNI_FALSE);
  assert(!video_audio_atraso_suportado() && video_audio_atraso_obter() == 0 && audioQuadro() == 0);
  video_escolher_audio(0);
  assert(video_audio_atual() == 0 && !strcmp(registro, "E0:7;E0:3;"));
  assert(!video_audio_atraso_suportado() && audioQuadro() == 0);
  audioPcm(1);
  assert(video_audio_atraso_suportado() && video_audio_atraso_obter() == 200 && audioQuadro() == 200);
  assert(abrirSessao(0, 0));                  // reconnection / decoder fallback
  audioSessao(2);
  assert(!video_audio_atraso_suportado() && audioQuadro() == 0);
  audioPcm(1);                                // late callback of the old player
  assert(audioQuadro() == 0);
  audioPcm(2);
  assert(video_audio_atraso_obter() == 200 && audioQuadro() == 200);
  tunneling = 1;
  assert(!video_audio_atraso_suportado() && audioQuadro() == 0);
  tunneling = 0;
  assert(video_tocar("https://example.invalid/trailer.mp4"));
  audioSessao(3); audioPcm(3);
  assert(!video_audio_atraso_suportado() && audioQuadro() == 0);
  cacheboost_backend_cache(256);              // the same title again
  assert(video_tocar_posicao("https://example.invalid/filme.mkv", 120));
  audioSessao(4); audioPcm(4);
  assert(audioQuadro() == 200);
  video_audio_atraso_definir(0);              // new title (faixas_reiniciar), before its session
  cacheboost_backend_cache(256);
  assert(video_tocar_posicao("https://example.invalid/outro.mkv", 0));
  audioSessao(5); audioPcm(5);
  assert(video_audio_atraso_suportado() && audioQuadro() == 0);

  // A quieter session keeps its attenuation across a bitstream reconnect.
  // Only the current AudioTrack can restore the requested advance.
  video_audio_atraso_definir(-150);
  registro[0] = 0;
  cacheboost_backend_ganho(cacheboost_volume_passo(-1));
  assert(!strcmp(registro, "G90") && audioQuadro() == -150);
  registro[0] = 0;
  assert(abrirSessao(0, 0));
  assert(!strcmp(registro, "AG90"));
  audioSessao(6);
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioEstado(&env, NULL, 2);
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaModo(&env, NULL, 6, JNI_FALSE, JNI_FALSE, JNI_FALSE);
  assert(cacheboost_volume() == 90 && cacheboost_volume_teto() == 100);
  audioPcm(5);  // late output callback after the new player confirmed bitstream
  assert(!video_audio_atraso_suportado() && video_audio_atraso_obter() == 0 && audioQuadro() == 0);
  Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioEstado(&env, NULL, 1);
  assert(cacheboost_volume_teto() == CB_VOL_MAX && audioQuadro() == 0);
  audioPcm(6);
  assert(video_audio_atraso_suportado() && video_audio_atraso_obter() == -150 && audioQuadro() == -150);
  assert(cacheboost_volume() == 90);

  // An older Kotlin shell without cache()/ganho()/buffer(): open still works.
  semCache = 1;
  assert(resolverMetodosEm(&env, (jclass)(uintptr_t)3));
  registro[0] = 0;
  cacheboost_backend_cache(256);
  assert(video_tocar_posicao("https://example.invalid/legado.mkv", 0));
  cacheboost_backend_ganho(130);
  assert(!strcmp(registro, "A"));
  assert(!video_velocidade_suportada());     // no velocidade() either: no row
  puts("video Android F07: cache armed per player open, sent on change before the open, gain and speed re-applied per open, trailers untouched: PASS");
  return 0;
}
