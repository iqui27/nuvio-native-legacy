// Prova red/green da TASK-195: leak de JNI globalref quando a casca e velha.
// Cenario (documentado no proprio video_android.c): uma casca anterior do
// NvPlayer sem os metodos novos. nativeIniciar nao resolve, gCls fica NULL e
// cada uso posterior cai no plano B (garantirPonte), que tentava de novo —
// criando outra globalref e descartando-a sem DeleteGlobalRef. No ART a
// globalref e raiz de GC: cada operacao de video vazava uma para sempre.
//
// O shim conta NewGlobalRef/DeleteGlobalRef. RED: saldo cresce por retentativa.
// GREEN: saldo zero. O harness dirige SO os caminhos de inicializacao da ponte
// — o pipeline de reproducao nao e exercido aqui.
#define NV_ANDROID 1
#include <SDL2/SDL.h>
void *SDL_AndroidGetJNIEnv(void);
void *SDL_AndroidGetActivity(void);
#define NV_TICKS_H
#include <stdint.h>
static uint64_t nv_ticks64(void);
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "../src/video_android.c"
#include "video_android_reserva_stub.h"

static struct JNINativeInterface_ jni;
static const struct JNINativeInterface_ *env = &jni;

static int nNewGlobal, nDelGlobal, nNewLocal, nDelLocal;
static int cascaVelha = 1;   // 1 = metodos centrais ausentes (casca velha)

static jobject  nvNewGlobalRef(JNIEnv *e, jobject o) { (void)e; nNewGlobal++; return o; }
static void     nvDeleteGlobalRef(JNIEnv *e, jobject o) { (void)e; (void)o; nDelGlobal++; }
static void     nvDeleteLocalRef(JNIEnv *e, jobject o) { (void)e; (void)o; nDelLocal++; }
static jstring  nvNewStringUTF(JNIEnv *e, const char *s) { (void)e; (void)s; nNewLocal++; return (jstring)(uintptr_t)0x91; }
static jclass   nvGetObjectClass(JNIEnv *e, jobject o) { (void)e; (void)o; nNewLocal++; return (jclass)(uintptr_t)0x92; }
static jboolean nvExceptionCheck(JNIEnv *e) { (void)e; return 0; }
static void     nvExceptionClear(JNIEnv *e) { (void)e; }
static jmethodID nvGetMethodID(JNIEnv *e, jclass c, const char *n, const char *s) {
  (void)e; (void)c; (void)n; (void)s; return (jmethodID)(uintptr_t)0x93;
}
static jmethodID nvGetStaticMethodID(JNIEnv *e, jclass c, const char *n, const char *s) {
  (void)e; (void)c; (void)s;
  if (!cascaVelha) return (jmethodID)(uintptr_t)0x94;
  // casca velha: so os metodos centrais faltam; os opcionais ate existiriam,
  // mas resolverMetodosEm falha no conjunto central e a ponte nao sobe.
  if (!strcmp(n, "abrir") || !strcmp(n, "parar") || !strcmp(n, "pausar") ||
      !strcmp(n, "buscar") || !strcmp(n, "volume") || !strcmp(n, "janela") ||
      !strcmp(n, "escolher")) return NULL;
  return (jmethodID)(uintptr_t)0x94;
}
static jobject nvCallObjectMethod(JNIEnv *e, jobject o, jmethodID m, ...) {
  (void)e; (void)o; (void)m; nNewLocal++; return (jobject)(uintptr_t)0x95;
}

static uint64_t nv_ticks64(void) { return 1000; }
void *SDL_AndroidGetJNIEnv(void) { return (void *)&env; }
void *SDL_AndroidGetActivity(void) { return (void *)(uintptr_t)0x99; }
Uint32 SDL_GetTicks(void) { return 1000; }
// mutex SDL: o ensaio e mono-fio — o shim e semanticamente suficiente e evita
// ligar a dylib SDL2 (que trava pre-main sob ASan no macOS: NSAlert em dllinit).
SDL_mutex *SDL_CreateMutex(void) { return (SDL_mutex *)(uintptr_t)0x77; }
int SDL_LockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_UnlockMutex(SDL_mutex *m) { (void)m; return 0; }
void SDL_DestroyMutex(SDL_mutex *m) { (void)m; }

int main(void) {
  jni.NewGlobalRef = nvNewGlobalRef;
  jni.DeleteGlobalRef = nvDeleteGlobalRef;
  jni.DeleteLocalRef = nvDeleteLocalRef;
  jni.NewStringUTF = nvNewStringUTF;
  jni.GetObjectClass = nvGetObjectClass;
  jni.ExceptionCheck = nvExceptionCheck;
  jni.ExceptionClear = nvExceptionClear;
  jni.GetMethodID = nvGetMethodID;
  jni.GetStaticMethodID = nvGetStaticMethodID;
  jni.CallObjectMethod = nvCallObjectMethod;

  // 1) casca velha: nativeIniciar nao resolve — nenhuma globalref pode ficar
  int base0 = nNewGlobal - nDelGlobal;
  Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar((JNIEnv)&env, (jclass)(uintptr_t)0x90);
  int saldoAposInit = nNewGlobal - nDelGlobal - base0;
  printf("apos nativeIniciar com casca velha: new=%d del=%d saldo=%d\n",
         nNewGlobal, nDelGlobal, saldoAposInit);
  if (saldoAposInit != 0) {
    fprintf(stderr, "RED: globalref vazada ja no nativeIniciar (saldo %d)\n", saldoAposInit);
    return 1;
  }

  // 2) retentativas do plano B (cada uso de video com a ponte morta):
  //    o saldo TEM que continuar zero — antes da correcao crescia 1 por retry
  int vazou = 0;
  for (int i = 0; i < 50; i++) {
    int antes = nNewGlobal - nDelGlobal;
    JNIEnv *got = ambiente();
    (void)got;
    if (nNewGlobal - nDelGlobal != antes) vazou++;
  }
  printf("plano B: %d retentativas, saldo final new=%d del=%d\n", 50, nNewGlobal, nDelGlobal);
  if (vazou || nNewGlobal != nDelGlobal) {
    fprintf(stderr, "RED: %d retentativas vazaram globalref (saldo %d)\n", vazou, nNewGlobal - nDelGlobal);
    return 1;
  }

  // 3) local refs: contagem apenas informativa — com tokens constantes do
  // shim nao ha como distinguir delete-por-seguranca de delete real; a higiene
  // delas foi verificada por leitura (par criado/apagado em garantirPonte).
  printf("local refs (informativo): new=%d del=%d\n", nNewLocal, nDelLocal);

  // 4) casca nova: a ponte sobe e fica — uma globalref retida de proposito
  cascaVelha = 0;
  Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar((JNIEnv)&env, (jclass)(uintptr_t)0x90);
  if (nNewGlobal - nDelGlobal != 1) {
    fprintf(stderr, "casca nova devia reter exatamente 1 globalref (saldo %d)\n", nNewGlobal - nDelGlobal);
    return 1;
  }
  // segunda chamada (re-inicio): nao pode criar outra nem vazar
  Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar((JNIEnv)&env, (jclass)(uintptr_t)0x90);
  if (nNewGlobal - nDelGlobal != 1) {
    fprintf(stderr, "re-inicio vazou globalref (saldo %d)\n", nNewGlobal - nDelGlobal);
    return 1;
  }
  puts("video_android_gref195: PASS — zero leak no init casca velha, plano B e re-inicio");
  return 0;
}
