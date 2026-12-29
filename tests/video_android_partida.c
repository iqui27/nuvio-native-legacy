// Backend real, sem aparelho, servidor ou requisição de rede.
#define NV_ANDROID 1
#define NV_ANDROID_AUDIO_DELAY_EXPERIMENT 1
#include <SDL2/SDL.h>
void *SDL_AndroidGetJNIEnv(void);
void *SDL_AndroidGetActivity(void);
#include "../src/video_android.c"
#include <assert.h>

int main(void) {
  const char *origem = "https://media.example:8888";
  int kbps[] = {40000, 40000, 40000, 40000, 40000, 40000, 40000, 40000, 40000, 40000};
  assert(!video_android_preparo_permitido());
  Java_space_nuvio_nativelegacy_NvPlayer_nativePreparoRede(NULL, NULL, JNI_TRUE);
  assert(video_android_preparo_permitido());
  Java_space_nuvio_nativelegacy_NvPlayer_nativePreparoRede(NULL, NULL, JNI_FALSE);
  assert(!video_android_preparo_permitido());

  streamfit_rede(7);
  assert(streamfit_diagnostico(7, origem, kbps, 10, 1000) == 10);
  assert(!partidaKbps(7, origem, 1100));
  assert(streamfit_passiva(7, origem, kbps, 9, 2000) == 9);
  assert(!partidaKbps(7, origem, 2100));
  assert(streamfit_passiva(7, origem, kbps, 10, 3000) == 10);
  assert(partidaKbps(7, origem, 3100) == 40000);
  assert(!partidaKbps(0, origem, 3100));
  assert(!partidaKbps(8, origem, 3100));
  assert(!partidaKbps(7, "https://media.example", 3100));
  assert(!partidaKbps(7, "https://media.example:8888/x", 3100));
  assert(!partidaKbps(7, "https://outra.example:8888", 3100));
  assert(!partidaKbps(7, origem, 2999));
  assert(partidaKbps(7, origem, 123000) == 40000);
  assert(!partidaKbps(7, origem, 123001));
  streamfit_rede(8);
  assert(!partidaKbps(7, origem, 3100));
  puts("Android: veto de rede e margem passiva recente por origem OK");
  return 0;
}
