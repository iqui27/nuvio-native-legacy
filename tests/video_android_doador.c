// The Android side of "audio from another version" (src/video_android.c) over the
// real src/audioext.c, with the fake JNI of the cache test: when the automatic
// match runs, and that a request replaced in the middle of one leaves nothing waiting.
#define NV_TESTE_AUDIOEXT_REAL
#define main cacheboost_regression
#include "video_android_cacheboost.c"
#undef main

static int nCasar, nPedido, nParar;
static jmethodID JNICALL metodoDoador(JNIEnv *e, jclass c, const char *nome, const char *sig) {
  if (!strcmp(nome, "outroAudio")) return (jmethodID)(uintptr_t)21;
  if (!strcmp(nome, "doadorCasar")) return (jmethodID)(uintptr_t)22;
  if (!strcmp(nome, "doadorCasarParar")) return (jmethodID)(uintptr_t)23;
  return metodo(e, c, nome, sig);
}
static void JNICALL chamarDoador(JNIEnv *e, jclass c, jmethodID m, ...) {
  (void)e; (void)c;
  nPedido += (uintptr_t)m == 21; nCasar += (uintptr_t)m == 22; nParar += (uintptr_t)m == 23;
}
static void evento(int ger, int ev, const char *t) {
  DoaEvento *e = &doaFila[(doaIni + doaN++) % DOA_FILA];
  e->ger = ger; e->evento = ev; e->a = 0;
  snprintf(e->texto, sizeof e->texto, "%s", t);
  doadorBombear(10.0);
}

int main(void) {
  jni.NewGlobalRef = global; jni.GetStaticMethodID = metodoDoador;
  jni.NewString = texto; jni.DeleteLocalRef = apagar;
  jni.ExceptionCheck = temExcecao; jni.ExceptionClear = limparExcecao;
  jni.CallStaticVoidMethod = chamarDoador;
  Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar(&env, (jclass)(uintptr_t)3);
  extAutoTeste = 1;
  audioext_alvo("tt1");
  cacheboost_sessao(); cacheboost_backend_cache(512);
  assert(video_tocar_posicao("https://example.invalid/a.mkv", 0));
  assert(nPedido == 0);                       // no mark: the file alone

  audioext_escolher("https://example.invalid/b.mkv", "", "B", "pt");
  doadorBombear(10.0);
  assert(nPedido == 1 && audioext_carregando());
  evento(doaGer, DOA_TOCANDO, "");
  assert(audioext_tocando() && nCasar == 1);  // matched once by itself
  evento(doaGer, DOA_CASOU, "1;3200;1;0;0;3200;90");
  assert(audioext_offset_ms() == 3200);

  // Set by hand, then a reconnection and another track: the sync stays.
  audioext_offset_definir(3300);
  assert(abrirSessao(10000, 0));
  assert(nPedido == 2);
  evento(doaGer, DOA_TOCANDO, "");
  audioext_escolher_faixa(1);
  doadorBombear(10.0);
  evento(doaGer, DOA_TOCANDO, "");
  assert(nPedido == 3 && nCasar == 1 && audioext_offset_ms() == 3300);

  // Another version picked in the middle of a match: nothing is left scanning,
  // the old one's answers are ignored and the new one is matched.
  audioext_dopasuj_pedir();
  doadorBombear(10.0);
  assert(nCasar == 2 && audioext_dopasuj_ativo());
  int velha = doaGer;
  audioext_escolher("https://example.invalid/c.mkv", "", "C", "pt");
  doadorBombear(10.0);
  assert(!audioext_dopasuj_ativo() && nParar == 1);
  evento(velha, DOA_CASOU, "1;900;1;0;0");
  evento(velha, DOA_TOCANDO, "");
  assert(audioext_offset_ms() == 0 && !audioext_tocando());
  evento(doaGer, DOA_TOCANDO, "");
  assert(nCasar == 3);

  // It fails: this file's own audio, and the mark goes.
  char f[160];
  evento(doaGer, DOA_FALHOU, "HTTP 404");
  assert(!audioext_tocando() && !audioext_tem_marca() && audioext_falha_consumir(f, sizeof f) && !strcmp(f, "HTTP 404"));
  puts("video_android_doador: ok");
  return 0;
}
