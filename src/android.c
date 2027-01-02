// Ponte do nucleo com o Android. Ver android.h.
#ifdef NV_ANDROID
#include "rede.h"
#include "android.h"
#include "queda.h"
#include "tvhome.h"
#include "ajustes.h"
#include "perfis.h"
#include "admin.h"
#include "perfilinfantil.h"
#include "sessao.h"
#include "proximo.h"
#include "cwordem.h"
#include "jsw.h"
#include <time.h>
#include <SDL2/SDL.h>
#include <android/log.h>
#include <jni.h>
#include <pthread.h>
#include <sys/resource.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <poll.h>
#include <android/api-level.h>
#include "nvbackend.h"
#include "streams.h"
#include "video.h"
#include "usbvideos.h"

#define AND_TAG "nuvio"

static void interfaceBool(const char *nome, int ativa) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act;
  jclass cls;
  jmethodID metodo;
  if (!env) return;
  act = (jobject)SDL_AndroidGetActivity();
  if (!act) return;
  cls = (*env)->GetObjectClass(env, act);
  if (cls) {
    metodo = (*env)->GetMethodID(env, cls, nome, "(Z)V");
    if (metodo) (*env)->CallVoidMethod(env, act, metodo, ativa ? JNI_TRUE : JNI_FALSE);
    (*env)->DeleteLocalRef(env, cls);
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  (*env)->DeleteLocalRef(env, act);
}

void android_interface_modo(int mobile) { interfaceBool("interfaceModo", mobile); }
int android_interface_mobile_auto(void) {
  const char *modo = getenv("NUVIO_INTERFACE_AUTO");
  return modo && !strcmp(modo, "1");
}

void android_baixar_registro(const char *arquivo, const char *sucesso, const char *falha) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act;
  jclass cls;
  jstring ja = NULL, js = NULL, jf = NULL;
  if (!env) return;
  act = (jobject)SDL_AndroidGetActivity();
  if (!act) return;
  cls = (*env)->GetObjectClass(env, act);
  if (cls) {
    jmethodID m = (*env)->GetMethodID(env, cls, "baixarRegistro",
                                    "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    if (m) {
      ja = (*env)->NewStringUTF(env, arquivo ? arquivo : "");
      if (ja && !(*env)->ExceptionCheck(env)) js = (*env)->NewStringUTF(env, sucesso);
      if (js && !(*env)->ExceptionCheck(env)) jf = (*env)->NewStringUTF(env, falha);
      if (jf && !(*env)->ExceptionCheck(env)) (*env)->CallVoidMethod(env, act, m, ja, js, jf);
    }
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (ja) (*env)->DeleteLocalRef(env, ja);
  if (js) (*env)->DeleteLocalRef(env, js);
  if (jf) (*env)->DeleteLocalRef(env, jf);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
}

JNIEXPORT void JNICALL
Java_space_nuvio_nativelegacy_NuvioActivity_nativeCheckpoint(JNIEnv *env, jobject act) {
  (void)env; (void)act;
  SDL_Event e = {0};
  e.type = SDL_APP_WILLENTERBACKGROUND;
  SDL_PushEvent(&e);
}

// O ajuste de taxa do video troca o modo do painel sem novo surfaceChanged: a
// atividade avisa por DisplayListener.
static SDL_atomic_t taxaTela;
int android_taxa_tela(void) { return SDL_AtomicGet(&taxaTela); }
JNIEXPORT void JNICALL
Java_space_nuvio_nativelegacy_NuvioActivity_nativeTaxaTela(JNIEnv *env, jobject act, jfloat hz) {
  (void)env; (void)act;
  SDL_AtomicSet(&taxaTela, hz >= 1.0f && hz <= 1000.0f ? (int)(hz + 0.5f) : 0);
}

#ifdef NV_TOUCH_UI
static SDL_atomic_t toqueCancelEvento;

void android_player_tela_cheia(int ativa) { interfaceBool("orientarPlayer", ativa); }

int android_toque_cancelado(const SDL_Event *e) {
  int tipo = SDL_AtomicGet(&toqueCancelEvento);
  return tipo > 0 && e->type == (Uint32)tipo;
}

JNIEXPORT void JNICALL
Java_space_nuvio_nativelegacy_NuvioActivity_nativeToqueCancelou(JNIEnv *env, jobject act) {
  SDL_Event e;
  int tipo;
  (void)env; (void)act;
  if (!SDL_WasInit(SDL_INIT_EVENTS)) return;
  // Chamado apenas pelo fio da interface Android; o fio SDL so le o tipo.
  tipo = SDL_AtomicGet(&toqueCancelEvento);
  if (!tipo) {
    Uint32 novo = SDL_RegisterEvents(1);
    tipo = novo == (Uint32)-1 ? -1 : (int)novo;
    SDL_AtomicSet(&toqueCancelEvento, tipo);
  }
  if (tipo <= 0) return;
  SDL_zero(e); e.type = (Uint32)tipo;
  SDL_PushEvent(&e);
}
#endif

// A linha de modelo que o host .tpk escreve (tizen-tpk/Program.cs, LogaTv):
//   [tv] modelo=<modelo> host=<host> dotnet=<...> tela=<WxH>
// Aqui o "host" e o Android e nao ha .NET. NUVIO_TV_INFO vem do NuvioActivity:
//   "<MANUFACTURER> <MODEL>|<SDK_INT>|<RELEASE>|<versionName>"
// A tela ainda nao existe neste ponto (o SDL nem iniciou); a linha `janela=` do
// main.c ja diz o drawable.
static void logaTv(void) {
  char info[256], *campo[4] = { "", "", "", "" }, *p = info;
  const char *e = getenv("NUVIO_TV_INFO");
  int n = 0;
  snprintf(info, sizeof info, "%s", e ? e : "");
  campo[n++] = p;
  while (*p && n < 4) { if (*p == '|') { *p = 0; campo[n++] = p + 1; } p++; }
  printf("[tv] modelo=%s host=android-%s dotnet=- tela=- sdk=%s app=%s\n",
         campo[0][0] ? campo[0] : "?", campo[2][0] ? campo[2] : "?",
         campo[1][0] ? campo[1] : "?", campo[3][0] ? campo[3] : "?");
  e = getenv("NUVIO_DECODERS");
  if (e && e[0]) printf("[tv] decoders de video: %s\n", e);
  // Motivo da morte do processo anterior (ApplicationExitInfo, NuvioActivity).
  e = getenv("NUVIO_SAIDA_ANTERIOR");
  if (e && e[0]) printf("[android] saida anterior: %s\n", e);
  // E, se foi crash nativo no Android 12+, onde: o resumo do tombstone, ja em
  // linhas "[queda] ..." (Tombstone.kt).
  e = getenv("NUVIO_QUEDA_ANDROID");
  if (e && e[0]) printf("%s\n", e);
  fflush(stdout);
}

// ESPELHO NO LOGCAT. stdout e stderr (o mesmo descritor do arquivo de log, ver
// main.c) passam a entrar num pipe; um fio le o pipe e grava os mesmos bytes no
// arquivo (descritor guardado antes) e, linha a linha, no logcat. O arquivo
// continua inteiro: e ele que o painel de log e o "Enviar registro" leem.
static int fdArquivo = -1, fdLeitura = -1;

static void *espelho(void *arg) {
  char buf[2048], linha[1100];
  size_t nl = 0;
  ssize_t n;
  (void)arg;
  while ((n = read(fdLeitura, buf, sizeof buf)) > 0) {
    ssize_t i;
    if (fdArquivo >= 0) {
      /* Keep a bounded current log even during days of idle diagnostics. */
      off_t at = lseek(fdArquivo, 0, SEEK_CUR);
      if (at >= 0 && at + n > (2L << 20)) {
        ftruncate(fdArquivo, 0); lseek(fdArquivo, 0, SEEK_SET);
      }
      ssize_t off = 0; while (off < n) { ssize_t w = write(fdArquivo, buf + off, (size_t)(n - off)); if (w <= 0) break; off += w; }
    }
    for (i = 0; i < n; i++) {
      if (buf[i] == '\n' || nl + 1 >= sizeof linha) {
        linha[nl] = 0;
        if (nl) __android_log_write(ANDROID_LOG_INFO, AND_TAG, linha);
        nl = 0;
        if (buf[i] != '\n') linha[nl++] = buf[i];
      } else linha[nl++] = buf[i];
    }
  }
  return NULL;
}

static void espelharNoLogcat(void) {
  int p[2];
  pthread_t t;
  fflush(stdout); fflush(stderr);
  if (pipe(p) != 0) return;
  fdArquivo = dup(STDOUT_FILENO);   // o arquivo de log (ou /dev/null)
  fdLeitura = p[0];
  if (pthread_create(&t, NULL, espelho, NULL) != 0) {
    close(p[0]); close(p[1]); if (fdArquivo >= 0) close(fdArquivo); fdArquivo = -1;
    return;
  }
  pthread_detach(t);
  dup2(p[1], STDOUT_FILENO);
  dup2(p[1], STDERR_FILENO);
  close(p[1]);
  setvbuf(stdout, NULL, _IOLBF, 0);
}

// RELATOR DE QUEDA NATIVA para Android < 12 (#318, queda.h). Changhong AI
// PONT (Android 11, MStar): "crash-nativo status=11" ao tocar, e o log acaba
// sem dizer onde; o tombstone do ApplicationExitInfo (Tombstone.kt) so existe
// do 12 em diante. No 12+ fica desligado: o tombstone ja diz, e melhor.
// No tratador, depois do relato: o que ainda esta no pipe do espelho vai para
// o arquivo de log (as ultimas linhas antes da queda se perdiam ali) e uma
// linha marca o momento. So poll/read/write.
static void drenarNaQueda(void) {
  static char b[4096];
  static const char marca[] = "[queda] sinal fatal: relato gravado, sai no log da proxima abertura\n";
  int k;
  if (fdLeitura < 0 || fdArquivo < 0) return;
  for (k = 0; k < 64; k++) {
    struct pollfd p;
    ssize_t n, off = 0;
    p.fd = fdLeitura; p.events = POLLIN; p.revents = 0;
    if (poll(&p, 1, 0) <= 0 || !(p.revents & POLLIN)) break;
    n = read(fdLeitura, b, sizeof b);
    if (n <= 0) break;
    while (off < n) { ssize_t w = write(fdArquivo, b + off, (size_t)(n - off)); if (w <= 0) break; off += w; }
  }
  if (write(fdArquivo, marca, sizeof marca - 1) < 0) { /* sem rastro e so isso */ }
}

static void armarRelatorDeQueda(void) {
  const char *d = getenv("NUVIO_CACHE");
  char arq[600];
  int api = android_get_device_api_level();
  if (!d || !d[0]) return;
  snprintf(arq, sizeof arq, "%s/queda-nativa.txt", d);
  queda_relatar(arq);   // da sessao anterior, se ela caiu com o relator armado
  if (api > 0 && api < 31) {
    queda_armar_encadeado(arq, drenarNaQueda);
    printf("[queda] relator nativo armado (Android api %d, encadeado a ART/debuggerd)\n", api);
  }
  fflush(stdout);
}

// LEGENDAS ASS (libass hybrid, como no .tpk). Antes de qualquer fio do app:
//  - os fios de evento do libass seguem os CPUs que o app pode usar
//    (assrender_fios_ambiente);
//  - armv7 (TVs de 32 bits, como a TCL do dono) = TV lenta (dono 25/11/2026):
//    as regras de TV lenta do .tpk (resolucao 50 % nas cenas pesadas, pedido
//    adiante pelo pico) e o modo de desempenho do mpvNova
//    (LIBASS_EXPERIMENTAL_EDGES=1: no teste do NuvioTV num Android TV armv7,
//    85 -> 48 ms por quadro na mediana; muda alguns pixels), e o modo de
//    resolucao padrao Low auto (o do Tizen 4/5). arm64 fica com a saida exata
//    e High auto. Um valor posto a mao (teste) ou salvo na folha vence.
#ifdef NV_ASS_LIBASS
#include "assrender.h"
#include "assperf.h"
#endif
static void assAmbiente(void) {
#ifdef NV_ASS_LIBASS
  assrender_fios_ambiente();
#if defined(__arm__)
  setenv("LIBASS_EXPERIMENTAL_EDGES", "1", 0);
  assperf_tv_lenta_definir(1);
  assperf_tizen_definir(4);   // default render mode Low auto, as Tizen 4/5 (a saved choice wins)
#else
  assperf_tizen_definir(7);   // High auto: arm64 keeps full quality
#endif
  printf("[ass] android: abi=%s, tv lenta=%d, modo de desempenho=%s, fios de evento=%s\n",
#if defined(__aarch64__)
         "arm64-v8a",
#elif defined(__arm__)
         "armeabi-v7a",
#else
         "outra",
#endif
         assperf_tv_lenta(), getenv("LIBASS_EXPERIMENTAL_EDGES") ? getenv("LIBASS_EXPERIMENTAL_EDGES") : "0",
         getenv("LIBASS_RENDER_THREADS") ? getenv("LIBASS_RENDER_THREADS") : "padrao do libass");
  fflush(stdout);
#endif
}

void android_iniciar(void) {
  // Mesma pilha para os fios criados pelo SDL (SDL_CreateThread).
  SDL_SetHint(SDL_HINT_THREAD_STACK_SIZE, "8388608");
  __android_log_write(ANDROID_LOG_INFO, AND_TAG, "nucleo C iniciando");
  // O Voltar chega como SDLK_AC_BACK ao app; sem isto o SDL fecha a Activity.
  SDL_SetHint("SDL_ANDROID_TRAP_BACK_BUTTON", "1");
  espelharNoLogcat();
  logaTv();
  armarRelatorDeQueda();
  assAmbiente();
  stream_cdn_lembrar = video_android_destino_lembrar;
}

// SUPERFICIE 4K. A TCL Smart TV Pro (Android 14) tem painel 3840x2160 mas poe
// os apps numa tela LOGICA de 1920x1080 (`wm size` override): a interface de
// todo app e desenhada em 1080p e ampliada. O plano de video nao passa por isso
// (o 4K do filme sai nitido). Uma superficie com buffer fixo de 3840x2160 e
// composta pelo SurfaceFlinger no espaco FISICO; se o plano de graficos da TV
// aceitar, a UI sai em 4K de verdade. O que a TV concedeu aparece na linha
// `janela=... drawable=...` do main.c.
#include "androidcache.h"
// VIDEOS DO PENDRIVE (usbvideos.h). Chamadas tambem pelo fio que le a lista.
static int usbJava(const char *nome, const char *assinatura, char *out, size_t n) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
  jclass cls;
  jmethodID m;
  int r = 0;
  if (out && n) out[0] = 0;
  if (!act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, nome, assinatura) : NULL;
  if (m && out) {
    jstring s = (jstring)(*env)->CallObjectMethod(env, act, m);
    const char *c = s && !(*env)->ExceptionCheck(env) ? (*env)->GetStringUTFChars(env, s, NULL) : NULL;
    // Caminho que nao cabe nao se corta: seria outro lugar.
    if (c && c[0] && strlen(c) < n) { memcpy(out, c, strlen(c) + 1); r = 1; }
    if (c) (*env)->ReleaseStringUTFChars(env, s, c);
    if (s) (*env)->DeleteLocalRef(env, s);
  } else if (m) {
    r = assinatura[2] == 'I' ? (int)(*env)->CallIntMethod(env, act, m) : (*env)->CallBooleanMethod(env, act, m) == JNI_TRUE;
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); r = 0; }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}
int android_usb_raiz(char *out, size_t n) { return usbJava("usbRaiz", "()Ljava/lang/String;", out, n); }
int android_usb_permissao(void) { return usbJava("usbPermissao", "()I", NULL, 0); }
int android_usb_pedir(void) { return usbJava("usbPedir", "()Z", NULL, 0); }
int android_usb_pedindo(void) { return usbJava("usbPedindo", "()Z", NULL, 0); }
JNIEXPORT void JNICALL
Java_space_nuvio_nativelegacy_NuvioActivity_nativeUsbSaiu(JNIEnv *env, jobject act, jstring raiz) {
  const char *c = raiz ? (*env)->GetStringUTFChars(env, raiz, NULL) : NULL;
  (void)act;
  if (!c) return;
  usbvideos_retirado(c);
  (*env)->ReleaseStringUTFChars(env, raiz, c);
}

void android_limpar_cache(void) {
  nv_android_cache_clear();
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  if (!env || !act) return;
  jclass cls = (*env)->GetObjectClass(env, act);
  jmethodID m = cls ? (*env)->GetMethodID(env, cls, "limparCache", "()V") : NULL;
  if (m) (*env)->CallVoidMethod(env, act, m);
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  if (fdArquivo >= 0) { ftruncate(fdArquivo, 0); lseek(fdArquivo, 0, SEEK_SET); }
}

int android_hdr_interface(int ativa) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  if (!env || !act) return 0;
  jclass cls = (*env)->GetObjectClass(env, act);
  jmethodID m = cls ? (*env)->GetMethodID(env, cls, "pedirHdrInterface", "(Z)Z") : NULL;
  int ok = m && (*env)->CallBooleanMethod(env, act, m, ativa ? JNI_TRUE : JNI_FALSE);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return ok;
}

void android_taxa_interface(int ativa) {
  static int atual;
  ativa = ativa ? 1 : 0;
  if (ativa == atual) return;
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  if (!env || !act) return;
  atual = ativa;
  jclass cls = (*env)->GetObjectClass(env, act);
  jmethodID m = cls ? (*env)->GetMethodID(env, cls, "taxaInterface", "(Z)V") : NULL;
  if (m) (*env)->CallVoidMethod(env, act, m, ativa ? JNI_TRUE : JNI_FALSE);
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
}

int android_pedir_superficie(int w, int h) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID m;
  int ok = 0;
  if (!env || !act) return 0;
  // Classe pela propria Activity: FindClass deste fio (o do SDL) usa o
  // carregador do sistema e nao acha classe do app.
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, "pedirSuperficie", "(II)Z") : NULL;
  if (m) ok = (*env)->CallBooleanMethod(env, act, m, (jint)w, (jint)h) ? 1 : 0;
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  printf("[4k] android: superficie %dx%d %s\n", w, h, ok ? "concedida" : "NAO veio (segue o tamanho da tela)");
  fflush(stdout);
  return ok;
}

int android_preparar_apk(const char *caminho) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  if (!env || !act || !caminho) return 0;
  jclass cls = (*env)->GetObjectClass(env, act);
  jmethodID m = cls ? (*env)->GetMethodID(env, cls, "prepararApk", "(Ljava/lang/String;)Z") : NULL;
  jstring js = (*env)->NewStringUTF(env, caminho);
  int ok = m && js && (*env)->CallBooleanMethod(env, act, m, js);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  if (js) (*env)->DeleteLocalRef(env, js);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return ok;
}

int android_instalar_apk(const char *caminho) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID m;
  jstring js;
  int r = 0;
  if (!env || !act || !caminho) return 0;
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, "instalarApk", "(Ljava/lang/String;)I") : NULL;
  js = (*env)->NewStringUTF(env, caminho);
  if (m && js) r = (int)(*env)->CallIntMethod(env, act, m, js);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); r = 0; }
  if (js) (*env)->DeleteLocalRef(env, js);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  printf("[atualizacao] android: instalador %s\n", r == 1 ? "aberto" : r == 2 ? "pede permissao" : "falhou");
  fflush(stdout);
  return r;
}

// TEXTO DO SISTEMA (sistexto.h): teclado do sistema e voz. Tudo chamado do fio
// do SDL; o NuvioActivity faz o trabalho no fio da interface e devolve o que
// aconteceu numa fila de strings que android_st_evento drena.
static int chamaBool(const char *nome, const char *assin, const char *s, int i, int temInt) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID m;
  jstring js = NULL;
  int ok = 0;
  if (!env || !act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, nome, assin) : NULL;
  if (s) js = (*env)->NewStringUTF(env, s);
  if (m) {
    if (s && temInt) ok = (*env)->CallBooleanMethod(env, act, m, js, (jint)i) ? 1 : 0;
    else if (s) ok = (*env)->CallBooleanMethod(env, act, m, js) ? 1 : 0;
    else ok = (*env)->CallBooleanMethod(env, act, m) ? 1 : 0;
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  if (js) (*env)->DeleteLocalRef(env, js);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return ok;
}

int android_st_teclado(const char *inicial, int max, const char *rotulo) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID m;
  jstring js = NULL, jr = NULL;
  int ok = 0;
  if (!env || !act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, "abrirTeclado", "(Ljava/lang/String;ILjava/lang/String;)Z") : NULL;
  js = (*env)->NewStringUTF(env, inicial ? inicial : "");
  jr = (*env)->NewStringUTF(env, rotulo ? rotulo : "");
  if (m && js && jr) ok = (*env)->CallBooleanMethod(env, act, m, js, (jint)max, jr) ? 1 : 0;
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  if (js) (*env)->DeleteLocalRef(env, js);
  if (jr) (*env)->DeleteLocalRef(env, jr);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return ok;
}
int android_st_ditar(const char *idioma) {
  return chamaBool("ditar", "(Ljava/lang/String;)Z", idioma ? idioma : "", 0, 0);
}
void android_st_fechar(void) { chamaBool("fecharEntrada", "()Z", NULL, 0, 0); }

int android_st_evento(char *dst, size_t n) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID m;
  jstring js = NULL;
  int r = 0;
  if (n) dst[0] = 0;
  if (!env || !act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, "proximoEvento", "()Ljava/lang/String;") : NULL;
  if (m) js = (jstring)(*env)->CallObjectMethod(env, act, m);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); js = NULL; }
  if (js) {
    const char *c = (*env)->GetStringUTFChars(env, js, NULL);
    if (c) { snprintf(dst, n, "%s", c); r = 1; (*env)->ReleaseStringUTFChars(env, js, c); }
    (*env)->DeleteLocalRef(env, js);
  }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}

int android_volumes_externos(char *dst, size_t n) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID m;
  jstring js = NULL;
  int r = 0;
  if (n) dst[0] = 0;
  if (!env || !act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, "volumesExternos", "()Ljava/lang/String;") : NULL;
  if (m) js = (jstring)(*env)->CallObjectMethod(env, act, m);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); js = NULL; }
  if (js) {
    const char *c = (*env)->GetStringUTFChars(env, js, NULL);
    if (c) { snprintf(dst, n, "%s", c); r = 1; (*env)->ReleaseStringUTFChars(env, js, c); }
    (*env)->DeleteLocalRef(env, js);
  }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}

int android_importar_fonte(int slot) {
  (void)slot; /* selection ownership stays in the native UI */
  return chamaBool("importarFonte", "()Z", NULL, 0, 0);
}

int android_fonte_evento(char *dst, size_t n) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls;
  jmethodID m;
  jstring js = NULL;
  int r = 0;
  if (n) dst[0] = 0;
  if (!env || !act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  m = cls ? (*env)->GetMethodID(env, cls, "proximaFonteImportada", "()Ljava/lang/String;") : NULL;
  if (m) js = (jstring)(*env)->CallObjectMethod(env, act, m);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); js = NULL; }
  if (js) {
    const char *c = (*env)->GetStringUTFChars(env, js, NULL);
    if (c) { snprintf(dst, n, "%s", c); r = 1; (*env)->ReleaseStringUTFChars(env, js, c); }
    (*env)->DeleteLocalRef(env, js);
  }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}

// Metodo da Activity com ate dois textos; devolve o jobject/valor pelo tipo.
static jmethodID metodo(JNIEnv *env, jobject act, jclass *cls, const char *nome, const char *assin) {
  *cls = (*env)->GetObjectClass(env, act);
  return *cls ? (*env)->GetMethodID(env, *cls, nome, assin) : NULL;
}

char *android_listar_apps(void) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls = NULL;
  jmethodID m;
  char *r = NULL;
  if (!env || !act) return NULL;
  m = metodo(env, act, &cls, "listarApps", "()Ljava/lang/String;");
  if (m) {
    jstring js = (jstring)(*env)->CallObjectMethod(env, act, m);
    if (!(*env)->ExceptionCheck(env) && js) {
      const char *c = (*env)->GetStringUTFChars(env, js, NULL);
      if (c) { r = strdup(c); (*env)->ReleaseStringUTFChars(env, js, c); }
    }
    if (js) (*env)->DeleteLocalRef(env, js);
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}

static int chamarBool(const char *nome, const char *assin, const char *a, const char *b) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls = NULL;
  jmethodID m;
  jstring ja = NULL, jb = NULL;
  int ok = 0;
  if (!env || !act) return 0;
  m = metodo(env, act, &cls, nome, assin);
  if (m && !(*env)->ExceptionCheck(env)) {
    ja = (*env)->NewStringUTF(env, a ? a : "");
    if (ja && !(*env)->ExceptionCheck(env) && b) jb = (*env)->NewStringUTF(env, b);
    if (ja && (!b || jb) && !(*env)->ExceptionCheck(env))
      ok = (b ? (*env)->CallBooleanMethod(env, act, m, ja, jb)
              : (*env)->CallBooleanMethod(env, act, m, ja)) ? 1 : 0;
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  if (ja) (*env)->DeleteLocalRef(env, ja);
  if (jb) (*env)->DeleteLocalRef(env, jb);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return ok;
}
int android_abrir_app(const char *pacote) {
  return chamarBool("abrirApp", "(Ljava/lang/String;)Z", pacote, NULL);
}
int android_abrir_externo(const char *url, const char *titulo, const char *pacote) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls = NULL;
  jmethodID m;
  jstring js[3] = { NULL, NULL, NULL };
  int ok = 0, i;
  const char *a[3] = { url, titulo ? titulo : "", pacote ? pacote : "" };
  if (!env || !act) return 0;
  m = metodo(env, act, &cls, "abrirExterno", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)Z");
  if (m && !(*env)->ExceptionCheck(env)) {
    for (i = 0; i < 3; i++) js[i] = (*env)->NewStringUTF(env, a[i]);
    if (js[0] && js[1] && js[2] && !(*env)->ExceptionCheck(env))
      ok = (*env)->CallBooleanMethod(env, act, m, js[0], js[1], js[2]) ? 1 : 0;
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); ok = 0; }
  for (i = 0; i < 3; i++) if (js[i]) (*env)->DeleteLocalRef(env, js[i]);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return ok;
}
// Players de video instalados: "pacote\tnome" por linha (NuvioActivity.listarPlayers).
char *android_listar_players(void) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = (jobject)SDL_AndroidGetActivity();
  jclass cls = NULL;
  jmethodID m;
  char *r = NULL;
  if (!env || !act) return NULL;
  m = metodo(env, act, &cls, "listarPlayers", "()Ljava/lang/String;");
  if (m) {
    jstring js = (jstring)(*env)->CallObjectMethod(env, act, m);
    if (!(*env)->ExceptionCheck(env) && js) {
      const char *c = (*env)->GetStringUTFChars(env, js, NULL);
      if (c) { r = strdup(c); (*env)->ReleaseStringUTFChars(env, js, c); }
    }
    if (js) (*env)->DeleteLocalRef(env, js);
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}
int android_abrir_loja(const char *pacote, const char *nome) {
  return chamarBool("abrirLoja", "(Ljava/lang/String;Ljava/lang/String;)Z", pacote, nome ? nome : "");
}

// Ver android.h. A resposta vem como byte[]: 4 bytes de status (big-endian) e
// 4 bytes de Retry-After em segundos e o corpo; status 0 = falha de transporte.
// teto > 0 chama a variante com teto (httpPedirTeto): o Java para de ler em
// teto + 1 bytes de corpo, e quem corta no teto exato e o rede.c.
static char *httpJni(const char *metodoJni, const char *verbo, const char *url,
                     const char *cabs, const char *corpo, int prazoMs, long teto,
                     int *status, int *retryAfter, long *n, char *erro, size_t nErro) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
  jclass cls = NULL;
  jmethodID m;
  jstring jm = NULL, ju = NULL, jc = NULL;
  jbyteArray jcorpo = NULL, jr = NULL;
  char *r = NULL;
  if (status) *status = 0;
  if (n) *n = 0;
  if (retryAfter) *retryAfter = 0;
  if (erro && nErro) snprintf(erro, nErro, "jni indisponivel");
  if (!env) return NULL;
  if (!act) {
    // A obtencao da Activity pode deixar excecao pendente; volta limpa para
    // nao vazar o erro para o proximo chamador JNI neste fio.
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    return NULL;
  }
  m = metodo(env, act, &cls, metodoJni, teto > 0
             ? "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;[BII)[B"
             : "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;[BI)[B");
  if (m && !(*env)->ExceptionCheck(env)) {
    // Cada chamada JNI so vale sem excecao pendente: um NewStringUTF que
    // estoura (OOM) invalida o proximo — cria na sequencia conferindo.
    jm = (*env)->NewStringUTF(env, verbo ? verbo : "GET");
    if (jm && !(*env)->ExceptionCheck(env))
      ju = (*env)->NewStringUTF(env, url ? url : "");
    if (ju && !(*env)->ExceptionCheck(env))
      jc = (*env)->NewStringUTF(env, cabs ? cabs : "");
    if (corpo && !(*env)->ExceptionCheck(env)) {
      jsize k = (jsize)strlen(corpo);
      jcorpo = (*env)->NewByteArray(env, k);
      if (jcorpo) (*env)->SetByteArrayRegion(env, jcorpo, 0, k, (const jbyte *)corpo);
    }
    if (jm && ju && jc && (!corpo || jcorpo) && !(*env)->ExceptionCheck(env)) {
      if (teto > 0)
        jr = (jbyteArray)(*env)->CallObjectMethod(env, act, m, jm, ju, jc, jcorpo, (jint)prazoMs,
                                                  (jint)(teto < INT_MAX - 1 ? teto : INT_MAX - 1));
      else
        jr = (jbyteArray)(*env)->CallObjectMethod(env, act, m, jm, ju, jc, jcorpo, (jint)prazoMs);
    }
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); jr = NULL; }
  if (jr) {
    jsize k = (*env)->GetArrayLength(env, jr);
    if (k >= 8) {
      unsigned char s4[8];
      int st;
      (*env)->GetByteArrayRegion(env, jr, 0, 8, (jbyte *)s4);
      st = (s4[0] << 24) | (s4[1] << 16) | (s4[2] << 8) | s4[3];
      r = (char *)malloc((size_t)(k - 8) + 1);
      if (r) {
        (*env)->GetByteArrayRegion(env, jr, 8, k - 8, (jbyte *)r);
        r[k - 8] = 0;
        if (st <= 0) {   // falha: o corpo e o motivo
          if (erro && nErro) snprintf(erro, nErro, "%s", r);
          free(r); r = NULL;
        } else {
          if (status) *status = st;
          if (retryAfter) *retryAfter = (s4[4] << 24) | (s4[5] << 16) | (s4[6] << 8) | s4[7];
          if (n) *n = (long)(k - 8);
        }
      }
    }
    (*env)->DeleteLocalRef(env, jr);
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (jm) (*env)->DeleteLocalRef(env, jm);
  if (ju) (*env)->DeleteLocalRef(env, ju);
  if (jc) (*env)->DeleteLocalRef(env, jc);
  if (jcorpo) (*env)->DeleteLocalRef(env, jcorpo);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}
char *android_http(const char *verbo, const char *url, const char *cabs,
                   const char *corpo, int prazoMs, int *status, int *retryAfter, long *n,
                   char *erro, size_t nErro) {
  return httpJni("httpPedir", verbo, url, cabs, corpo, prazoMs, 0, status, retryAfter, n,
                 erro, nErro);
}
// Ver android.h: mesma reserva, com o corpo lido no maximo ate teto + 1 bytes.
char *android_http_teto(const char *verbo, const char *url, const char *cabs,
                        const char *corpo, int prazoMs, long teto, int *status,
                        int *retryAfter, long *n, char *erro, size_t nErro) {
  if (teto <= 0) return android_http(verbo, url, cabs, corpo, prazoMs, status, retryAfter, n,
                                     erro, nErro);
  return httpJni("httpPedirTeto", verbo, url, cabs, corpo, prazoMs, teto, status, retryAfter, n,
                 erro, nErro);
}
// RESERVA VERIFICADA (F94, android.h): NuvioActivity.httpPedirSeguro faz UM
// salto por chamada — redirect desligado no Java e, num 3xx, o "corpo" e o
// Location resolvido. O salto seguinte e decidido no C (viaAndroidSeguro,
// rede.c) contra a lista oficial. Activity sem o metodo novo falha fechado.
char *android_http_seguro(const char *verbo, const char *url, const char *cabs,
                          const char *corpo, int prazoMs, int *status, int *retryAfter,
                          long *n, char *erro, size_t nErro) {
  return httpJni("httpPedirSeguro", verbo, url, cabs, corpo, prazoMs, 0, status, retryAfter, n,
                 erro, nErro);
}

// PILHA DOS FIOS. O bionic da ~1 MB a um pthread criado sem atributo; o glibc
// da LG e do Tizen da 8 MB, e o nucleo foi escrito contando com isso (vetores
// de CatItem, DiagAddon, VazCand... na pilha dos fios de descoberta e
// diagnostico). O CMake liga com --wrap=pthread_create: so as chamadas desta
// biblioteca passam por aqui. Quem ja pede tamanho (descoberta.c, mapa.c) fica
// como esta.
#define AND_PILHA_FIO (8u << 20)
// PRIORIDADE DOS FIOS. No Linux o nice vale por fio e quem nasce HERDA o de quem
// criou. MEDIDO na TCL Smart TV Pro (23/12/2026): o fio de desenho e todos os
// nossos fios de rede, disco e decodificacao rodavam com o mesmo -4, e na hora em
// que varios trabalhavam o desenho ficava sem nucleo: quadros de 80 a 118 ms sem
// uma funcao culpada. O desenho sobe ao nivel que o Android reserva para a tela
// (THREAD_PRIORITY_URGENT_DISPLAY) e os demais nascem abaixo do normal; quem quer
// outro nivel (decodificacao, gravador) pede depois de nascer.
#define AND_NICE_DESENHO (-8)
#define AND_NICE_FIO 4
void android_prioridade(int nice) { setpriority(PRIO_PROCESS, (id_t)gettid(), nice); }
void android_prioridade_desenho(void) {
  android_prioridade(AND_NICE_DESENHO);
  printf("[fios] desenho em nice %d, fundo em %d\n", getpriority(PRIO_PROCESS, (id_t)gettid()), AND_NICE_FIO);
}
typedef struct { void *(*f)(void *); int (*fSdl)(void *); void *arg; } AndFio;
static void *andFioInicio(void *p) {
  AndFio v = *(AndFio *)p;
  free(p);
  android_prioridade(AND_NICE_FIO);
  return v.f(v.arg);
}
static int andFioInicioSdl(void *p) {
  AndFio v = *(AndFio *)p;
  free(p);
  android_prioridade(AND_NICE_FIO);
  return v.fSdl(v.arg);
}
int __real_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg);
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *arg) {
  pthread_attr_t at;
  AndFio *v = malloc(sizeof *v);
  int r;
  if (v) { *v = (AndFio){ .f = f, .arg = arg }; f = andFioInicio; arg = v; }
  if (a) r = __real_pthread_create(t, a, f, arg);
  else {
    pthread_attr_init(&at);
    pthread_attr_setstacksize(&at, AND_PILHA_FIO);
    r = __real_pthread_create(t, &at, f, arg);
    pthread_attr_destroy(&at);
  }
  if (r) free(v);
  return r;
}
SDL_Thread *__real_SDL_CreateThread(SDL_ThreadFunction f, const char *nome, void *arg);
SDL_Thread *__wrap_SDL_CreateThread(SDL_ThreadFunction f, const char *nome, void *arg) {
  AndFio *v = malloc(sizeof *v);
  SDL_Thread *t;
  if (!v) return __real_SDL_CreateThread(f, nome, arg);
  *v = (AndFio){ .fSdl = f, .arg = arg };
  if (!(t = __real_SDL_CreateThread(andFioInicioSdl, nome, v))) free(v);
  return t;
}

// VIGIA DO ARRANQUE (#266). TVs Android 11 (TCL 43P745, Shield, uma caixa)
// ficam com a tela preta ao abrir, e sem login nao chega log nenhum ao D1. O
// NuvioActivity (ArranqueVigia.kt) le daqui, do fio da interface, em que etapa
// o main() esta e quantos quadros ja sairam: sem quadro em N s, ou com o laco
// parado, ele mostra uma tela Android (dialogo) com a etapa, o fim do log, o
// envio do registro sem conta e a saida. Escrito so pelo fio do SDL.
static const char *volatile etapaAtual = "main";
static volatile long long quadrosFeitos;

void android_etapa(const char *nome) {
  if (nome) __atomic_store_n(&etapaAtual, nome, __ATOMIC_RELEASE);
}
void android_quadro(void) { __atomic_add_fetch(&quadrosFeitos, 1, __ATOMIC_RELAXED); }

/* SDL thread only. Coalesce progress saves and asynchronous Home refreshes. */
// Do que a fileira da TV e feita. Refazer le todo o progresso, copia os cartoes e
// monta o JSON: picos de 20 a 39 ms na TCL (23/12/2026), a cada 2 s e tambem com
// o filme tocando, quase sempre para achar o mesmo texto. O minuto cobre a estreia que chega.
typedef struct {
  int profile, minimo, concluido, proximo, idioma;
  unsigned prog, bloco, itens, eps, epsGer, futuros, minuto;
} TvHomeChave;
static TvHomeChave tvHomeChave(int profile, Uint32 now) {
  TvHomeChave k;
  memset(&k, 0, sizeof k);
  k.profile = profile; k.minimo = ajustes_cw_minimo(); k.concluido = ajustes_cw_concluido();
  k.proximo = ajustes_cw_proximo(); k.idioma = ajustes_idioma();
  k.prog = prog_revisao(); k.bloco = cat_revisao(); k.itens = cat_revisao_itens();
  k.eps = cat_versao_episodios(); k.epsGer = cat_geracao_episodios(); k.futuros = cwo_revisao();
  k.minuto = now / 60000u;
  return k;
}
static void tvHomeAtualizar(int ready, int forcar) {
  static Uint32 last;
  static int supported = -1, previousProfile = -1;
  static char *previous;
  static TvHomeChave pronta;
  static int temPronta;
  static ProgRegistro records[PROG_MAX];
  static CatItem cards[TVHOME_MAX];
  static TvHomeItem items[TVHOME_MAX];
  if (supported == 0) return;
  Uint32 now = SDL_GetTicks();
  int ativo = perfis_ativo();
  const ContaPerfil *cp = perfis_item_ativo();
  int temPin = (cp && cp->temPin) || admin_perfil_pin_definido(ativo);
  int profile = ready && sessao_logada() && ajustes_tv_home() &&
                  ajustes_cw_ligado() && !perfil_infantil_ativo() && !temPin
                  ? ativo : 0;
  if (!forcar && previousProfile == profile && now - last < 2000) return;
  last = now;
  // Lida antes dos dados: o que mudar durante a montagem refaz na proxima.
  TvHomeChave chave = tvHomeChave(profile, now);
  if (!forcar && temPronta && !memcmp(&chave, &pronta, sizeof chave)) return;
  JNIEnv *env = SDL_AndroidGetJNIEnv();
  jobject act = env ? SDL_AndroidGetActivity() : NULL;
  if (!act) return;
  jclass cls = (*env)->GetObjectClass(env, act);
  if (supported < 0 && cls) {
    jmethodID method = (*env)->GetMethodID(env, cls, "tvHomeSupported", "()Z");
    supported = method && (*env)->CallBooleanMethod(env, act, method);
  }
  if (!supported || !cls || (*env)->ExceptionCheck(env)) goto done;
  int count = profile ? prog_ler(records, PROG_MAX) : 0;
  int cardCount = profile ? cat_copiar_fileira("continue_watching", cards, TVHOME_MAX, NULL) : 0;
  if (cardCount < 0) cardCount = 0;
  int kept = 0, proximo = ajustes_cw_proximo();
  /* Resolve completed anchors and align filters with Home Continue Watching. */
  for (int i = 0; i < cardCount; i++) {
    CatItem c = cards[i];
    if (cwo_e_futuro(c.imdb)) continue;
    if (c.progresso >= ajustes_cw_concluido()) {
      if (!proximo) continue;
      int idx = cat_indice_titulo(c.imdb, cat_indice_por_imdb(c.imdb));
      ProxSugestao next;
      int nEps = 0;
      const CatEp *eps = idx >= 0 ? cat_episodios(idx, &nEps) : NULL;
      if (eps && prox_seguinte(&c, eps, nEps,
          ajustes_cw_concluido(), (long long)time(NULL) * 1000, &next)) {
        c.temporada = next.temporada; c.episodio = next.episodio; c.progresso = 0;
        snprintf(c.nomeEpisodio, sizeof c.nomeEpisodio, "%s", next.nome);
      }
    } else if (!proximo && c.progresso == 0 && !strcmp(c.tipo, "series")) {
      continue;
    }
    cards[kept++] = c;
  }
  int n = tvhome_select(records, count, cards, kept, profile,
                         ajustes_cw_minimo(), ajustes_cw_concluido(), items, TVHOME_MAX);
  Jsw w; jsw_iniciar(&w); jsw_obj_ini(&w);
  jsw_ci(&w, "profile", profile);
  jsw_chave(&w, "items"); jsw_arr_ini(&w);
  for (int i = 0; i < n; i++) {
    TvHomeItem *v = &items[i];
    jsw_obj_ini(&w);
    jsw_cs(&w, "id", v->id); jsw_cs(&w, "type", v->type);
    jsw_cs(&w, "title", v->title); jsw_cs(&w, "episodeTitle", v->episodeTitle);
    jsw_cs(&w, "poster", v->poster); jsw_cs(&w, "backdrop", v->backdrop);
    jsw_ci(&w, "season", v->season); jsw_ci(&w, "episode", v->episode);
    jsw_cb(&w, "next", v->next); jsw_ci(&w, "position", v->positionMs);
    jsw_ci(&w, "duration", v->durationMs); jsw_ci(&w, "watched", v->watchedMs);
    jsw_obj_fim(&w);
  }
  jsw_arr_fim(&w); jsw_obj_fim(&w);
  const char *json = jsw_texto_final(&w);
  if (json && (!previous || strcmp(previous, json))) {
    jmethodID method = (*env)->GetMethodID(env, cls, "tvHomePublish", "(Ljava/lang/String;)V");
    jstring text = (*env)->NewStringUTF(env, json);
    if (method && text) {
      (*env)->CallVoidMethod(env, act, method, text);
      if (!(*env)->ExceptionCheck(env)) {
        free(previous); previous = strdup(json); previousProfile = profile;
      }
    }
    if (text) (*env)->DeleteLocalRef(env, text);
  }
  // Publicada (agora ou antes): so volta aqui quando algo mudar. Falhou, tenta de novo.
  if (json && previous && !strcmp(previous, json)) { pronta = chave; temPronta = 1; }
  jsw_livre(&w);
done:
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
}

void android_tv_home(int ready) { tvHomeAtualizar(ready, 0); }
void android_tv_home_agora(int ready) { tvHomeAtualizar(ready, 1); }

JNIEXPORT jstring JNICALL
Java_space_nuvio_nativelegacy_NuvioActivity_nativeEtapa(JNIEnv *env, jobject act) {
  (void)act;
  return (*env)->NewStringUTF(env, __atomic_load_n(&etapaAtual, __ATOMIC_ACQUIRE));
}
JNIEXPORT jlong JNICALL
Java_space_nuvio_nativelegacy_NuvioActivity_nativeQuadros(JNIEnv *env, jobject act) {
  (void)env; (void)act;
  return (jlong)__atomic_load_n(&quadrosFeitos, __ATOMIC_RELAXED);
}
#ifndef NV_REC_URL
#define NV_REC_URL ""
#endif
// Base do worker de registro (env.sh), para o envio do registro sem conta.
JNIEXPORT jstring JNICALL
Java_space_nuvio_nativelegacy_NuvioActivity_nativeRecUrl(JNIEnv *env, jobject act) {
  (void)act;
  char rec[400];
  nv_rec_url_copiar(rec, sizeof rec);
  return (*env)->NewStringUTF(env, rec);
}

// SHARED CONNECTION PAUSE (27/11/2026): MediaHttpBudget (Kotlin) reads and feeds rede.c's #385 table, so the
// player, the hardware thumbnails and the C side readers leave a debrid node that refused a connection alone
// together. The URL is only parsed for its host here; it is never logged.
JNIEXPORT jlong JNICALL
Java_space_nuvio_nativelegacy_MediaHttpBudget_calmaFaltaNativa(JNIEnv *env, jclass cls, jstring u) {
  const char *s = u ? (*env)->GetStringUTFChars(env, u, NULL) : NULL;
  unsigned long r = s ? rede_calma_falta(s) : 0;
  (void)cls;
  if (s) (*env)->ReleaseStringUTFChars(env, u, s);
  return (jlong)r;
}
JNIEXPORT jlong JNICALL
Java_space_nuvio_nativelegacy_MediaHttpBudget_calmaRecusouNativa(JNIEnv *env, jclass cls, jstring u, jint erro) {
  const char *s = u ? (*env)->GetStringUTFChars(env, u, NULL) : NULL;
  unsigned long r = s ? rede_calma_recusou(s, (int)erro) : 0;
  (void)cls;
  if (s) (*env)->ReleaseStringUTFChars(env, u, s);
  return (jlong)r;
}
JNIEXPORT void JNICALL
Java_space_nuvio_nativelegacy_MediaHttpBudget_calmaAtendeuNativa(JNIEnv *env, jclass cls, jstring u) {
  const char *s = u ? (*env)->GetStringUTFChars(env, u, NULL) : NULL;
  (void)cls;
  if (s) { rede_calma_atendeu(s); (*env)->ReleaseStringUTFChars(env, u, s); }
}

#endif // NV_ANDROID
