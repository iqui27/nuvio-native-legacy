// Player do Android TV. Quem toca e o Media3 ExoPlayer (NvPlayer.kt), numa
// SurfaceView ATRAS da SDLSurface do app; aqui fica so o estado que o resto do
// app le (video.h) e as chamadas ao Kotlin por JNI. Mesmo desenho do
// video_tpk.c (host .NET): o Kotlin avisa o que acontece pelos natives
// Java_space_nuvio_nativelegacy_NvPlayer_* de qualquer fio, o app le o estado
// no fio dele; por isso os campos sao volatile e nada aqui bloqueia.
//
// DIFERENCAS EM RELACAO AO .tpk
//  * Recorte de fonte de verdade (video_recorte_fonte = 1): o Kotlin posiciona
//    a SurfaceView por layout, entao um retangulo MAIOR que a tela e com origem
//    NEGATIVA e valido e o pai recorta o excedente. No Tizen 9 o ROI fora da
//    painel apagava o plano (#188/#195); aqui nao existe esse limite.
//  * O furo so abre com imagem: video_pronto() so fica 1 depois do evento 8
//    (onRenderedFirstFrame). player.c ja abre o furo quando player_com_video()
//    (comVideo && video_pronto()) e nao precisa mudar. Sem quadro nenhum
//    (so audio) o furo abre 3 s depois de tocar, como o .tpk faz.
//  * HDR/Dolby Vision/Atmos vem do Format das faixas (nativeHdr).
//  * Audio sem decoder: evento 9 (extensao do contrato), nao erro.
//
// Faixas: o Kotlin manda a lista depois que o player as conhece (nativeFaixa e
// nativeFaixasFim) e o app escolhe por escolher(tipo, idx). Legenda EMBUTIDA de
// texto: o Kotlin entrega os cues (nativeLegenda) e o app desenha. Legenda
// EXTERNA (OpenSubtitles/addon) nem passa por aqui: legenda.c baixa e desenha.
//
// ASS/SSA EMBUTIDA (NV_ASS_LIBASS, 25/11/2026): o mesmo motor do .tpk. A sonda
// do cabecalho do MKV (sondaMkv, abaixo) da a cada legenda do Media3 o CodecID
// e o ordinal do arquivo (faixasmkv_aplicar); faixas.c manda a ASS ao overlay
// do app (o texto do Media3 fica desligado) e o mkvass colhe os eventos do
// arquivo para o libass. SRT/WebVTT seguem pelos cues do Media3
// (nativeLegenda). Relogio da legenda: cada nativePos e carimbado aqui
// (video_relogio_amostra) e, com o libass desenhando, o Kotlin le a posicao a cada
// 40 ms (escolher(3, 1)). currentPosition vale tambem com tunneling, quando o
// VideoFrameMetadataListener nao dispara (o mesmo cuidado do NuvioTV).
//
// TODO: capitulos do MKV para video_creditos; passthrough fino de AC3/EAC3
// por AudioCapabilities.
#ifdef NV_ANDROID
#include "marco.h"
#include "nv_ticks.h"
#include "streams.h"
#include "juntos.h"
#include "video.h"
#include "trailer.h"
#include "player.h"
#include "mediaurl.h"
#include "ajustes.h"
#include "barraspretas.h"
#include "xtream.h"
#include "capmkv.h"
#include "audioinfo.h"
#include "video_reconexao.h"
#include "farolprodutor.h"
#include "idioma.h"
#include "linguas.h"
#include "audioescolha.h"
#include "streamfitpassiva.h"
#include "legsync.h"
#include "legenda.h"
#include "addons.h"
#include "rede.h"
#include <stdlib.h>
#include "cacheboost.h"
#include "modonoite.h"
#include "tex_cache.h"
#include "velocidade.h"
#include "redefit.h"
#include "tbqueima.h"   // TorBox burn-in (owner 26/11/2026)
#include "tbrelogio.h"
#include "mkvass.h"
#include <SDL2/SDL.h>
#include <jni.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <stdint.h>
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>
#ifdef NV_ASS_LIBASS
#include "mkv.h"
#include "mkvass.h"
#include "faixasmkv.h"
#include "assrender.h"
#include "video_dvretry.h"   // nv_url_e_mp4
#endif

// --- ponte JNI ---------------------------------------------------------------
#define NV_CLASSE "space/nuvio/nativelegacy/NvPlayer"

static jclass    gCls;      // GlobalRef: FindClass de fio do SDL nao acha classe do app
static jmethodID mAbrir, mParar, mPausar, mBuscar, mVolume, mJanela, mEscolher;
static jmethodID mAbrirPosicao, mJanelaPronta, mLimitedConnections;
static jmethodID mMudo;
// 2.0.3 (opcional): abrirRetomada(url, cab, inicioMs, fracao, geracao). So o
// percentual conhecido (retomada da conta, sem registro local): o Kotlin
// aplica fracao/10000 da duracao do CONTAINER antes do primeiro quadro.
static jmethodID mAbrirRetomada, mAbrirPausada;
static jmethodID mPreparar, mPrepararProximo, mPrepararEstado, mCancelarPreparo, mAbrirPreparada;
static jmethodID mPararMantendoPreparo;
static unsigned preparoAdotar;
// F07 (optional, like abrirPosicao): cache(mb) and ganho(pct). A shell without
// them simply has no seek cache and no boost.
static jmethodID mCache, mGanho, mBuffer, mKbps, mNormalizar;
// 2.1 night mode (optional too): noite(nivel), modonoite.h.
static jmethodID mNoite;
// Warm resume (#492, optional too): titulo(id) and descartarGuardado().
static jmethodID mTitulo, mDescartar, mMorno, mQuadro;
// #202 (opcional, como os de cima): velocidade(centesimos). Casca sem ele =
// sem a linha da velocidade.
static jmethodID mVelocidade;
// Reserva por audio da sincronia de legenda (06/11, opcional): casca sem
// estes metodos = plataforma sem audio (o plano so tem a faixa embutida).
static jmethodID mAudioSyncArmar, mAudioSyncAssumir, mAudioSyncParar;
static void ligarReservaAudio(void);

static int resolverMetodos(JNIEnv *env) {
  mAbrir    = (*env)->GetStaticMethodID(env, gCls, "abrir", "(Ljava/lang/String;Ljava/lang/String;)V");
  mParar    = (*env)->GetStaticMethodID(env, gCls, "parar", "()V");
  mPausar   = (*env)->GetStaticMethodID(env, gCls, "pausar", "(I)V");
  mBuscar   = (*env)->GetStaticMethodID(env, gCls, "buscar", "(I)V");
  mVolume   = (*env)->GetStaticMethodID(env, gCls, "volume", "(I)V");
  mJanela   = (*env)->GetStaticMethodID(env, gCls, "janela", "(IIIII)V");
  mJanelaPronta = (*env)->GetStaticMethodID(env, gCls, "janelaPronta", "()Z");
  mEscolher = (*env)->GetStaticMethodID(env, gCls, "escolher", "(II)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return 0; }
  mLimitedConnections = (*env)->GetStaticMethodID(env, gCls, "limitedConnections", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mLimitedConnections = NULL; }
  // Opcional (legenda temporaria): casca sem ele = mudo desconhecido.
  mMudo = (*env)->GetStaticMethodID(env, gCls, "mudo", "()I");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mMudo = NULL; }
  // Opcional: uma casca anterior ainda abre normalmente e recebe o seek
  // depois da duracao. A ausencia deste metodo nao derruba a ponte inteira.
  mAbrirPosicao = (*env)->GetStaticMethodID(env, gCls, "abrirPosicao", "(Ljava/lang/String;Ljava/lang/String;II)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirPosicao = NULL; }
  mAbrirRetomada = (*env)->GetStaticMethodID(env, gCls, "abrirRetomada", "(Ljava/lang/String;Ljava/lang/String;III)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirRetomada = NULL; }
  mCache = (*env)->GetStaticMethodID(env, gCls, "cache", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mCache = NULL; }
  mTitulo = (*env)->GetStaticMethodID(env, gCls, "cacheTitle", "(Ljava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mTitulo = NULL; }
  mDescartar = (*env)->GetStaticMethodID(env, gCls, "descartarGuardado", "()V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDescartar = NULL; }
  mMorno = (*env)->GetStaticMethodID(env, gCls, "morno", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mMorno = NULL; }
  mQuadro = (*env)->GetStaticMethodID(env, gCls, "quadro", "(I)I");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mQuadro = NULL; }
  mBuffer = (*env)->GetStaticMethodID(env, gCls, "buffer", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mBuffer = NULL; }
  mKbps = (*env)->GetStaticMethodID(env, gCls, "kbps", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mKbps = NULL; }
  mNormalizar = (*env)->GetStaticMethodID(env, gCls, "normalizar", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mNormalizar = NULL; }
  mGanho = (*env)->GetStaticMethodID(env, gCls, "ganho", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mGanho = NULL; }
  mNoite = (*env)->GetStaticMethodID(env, gCls, "noite", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mNoite = NULL; }
  mVelocidade = (*env)->GetStaticMethodID(env, gCls, "velocidade", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mVelocidade = NULL; }
  mPreparar = (*env)->GetStaticMethodID(env, gCls, "preparar", "(Ljava/lang/String;Ljava/lang/String;IIIIILjava/lang/String;I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPreparar = NULL; }
  mPrepararProximo = (*env)->GetStaticMethodID(env, gCls, "prepararProximo", "(Ljava/lang/String;Ljava/lang/String;IIIIILjava/lang/String;I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPrepararProximo = NULL; }
  mPrepararEstado = (*env)->GetStaticMethodID(env, gCls, "prepararEstado", "(I)I");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPrepararEstado = NULL; }
  mCancelarPreparo = (*env)->GetStaticMethodID(env, gCls, "cancelarPreparo", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mCancelarPreparo = NULL; }
  mAbrirPreparada = (*env)->GetStaticMethodID(env, gCls, "abrirPreparada", "(Ljava/lang/String;Ljava/lang/String;IIIILjava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirPreparada = NULL; }
  mAbrirPausada = (*env)->GetStaticMethodID(env, gCls, "abrirPausada", "(Ljava/lang/String;Ljava/lang/String;IIIILjava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirPausada = NULL; }
  mPararMantendoPreparo = (*env)->GetStaticMethodID(env, gCls, "pararMantendoPreparo", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPararMantendoPreparo = NULL; }
  mAudioSyncArmar = (*env)->GetStaticMethodID(env, gCls, "audioSyncArmar", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAudioSyncArmar = NULL; }
  mAudioSyncAssumir = (*env)->GetStaticMethodID(env, gCls, "audioSyncAssumir",
                                                "(Ljava/lang/String;Ljava/lang/String;[J[J[Ljava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAudioSyncAssumir = NULL; }
  mAudioSyncParar = (*env)->GetStaticMethodID(env, gCls, "audioSyncParar", "()V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAudioSyncParar = NULL; }
  ligarReservaAudio();
  return mAbrir && mParar && mPausar && mBuscar && mVolume && mJanela && mEscolher;
}

// Chamado pelo Kotlin (NvPlayer.iniciar), no fio principal, que ve a classe do
// app. Guarda a classe e os jmethodID para os fios do SDL usarem depois.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar(JNIEnv *env, jclass cls) {
  if (!gCls) gCls = (*env)->NewGlobalRef(env, cls);
  if (!resolverMetodos(env)) { gCls = NULL; printf("[video] android: metodos do NvPlayer nao achados\n"); }
  else printf("[video] android: ponte do NvPlayer pronta\n");
  fflush(stdout);
}

// --- formato na entrada do AudioSink (SaidaAudioSink.kt) ---------------------
// 0 nenhum, 1 PCM, 2 bitstream (passthrough/offload). Ate 06/11 isto tambem
// ligava a sincronia por audio em C (audsync.c, apagado); hoje so decide o
// reforco de volume (F07): com bitstream o processador nao ve amostras.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioEstado(JNIEnv *env, jclass cls, jint fmt) {
  (void)env; (void)cls;
  { static int ultimoGanho = -1;
    int g = fmt == 1 ? CB_GANHO_PCM : fmt == 2 ? CB_GANHO_PASSTHROUGH : CB_GANHO_DESCONHECIDO;
    cacheboost_ganho_relato(g);
    if (g != ultimoGanho && g != CB_GANHO_DESCONHECIDO) {
      printf("[video] android audio: %s\n", g == CB_GANHO_PASSTHROUGH ? "passthrough (sem reforco)" : "PCM (reforco disponivel)");
      fflush(stdout);
    }
    ultimoGanho = g; }
}

// Plano B se o Kotlin nao chamou nativeIniciar antes do primeiro uso (lib
// carregada depois do iniciar): o ClassLoader da Activity enxerga a classe.
static int garantirPonte(JNIEnv *env) {
  jobject act;
  jclass cAct, cLoader, achada;
  jmethodID mGet, mLoad;
  jobject loader;
  jstring nome;
  if (gCls) return 1;
  act = (jobject)SDL_AndroidGetActivity();
  if (!act) return 0;
  cAct = (*env)->GetObjectClass(env, act);
  mGet = (*env)->GetMethodID(env, cAct, "getClassLoader", "()Ljava/lang/ClassLoader;");
  loader = mGet ? (*env)->CallObjectMethod(env, act, mGet) : NULL;
  cLoader = loader ? (*env)->GetObjectClass(env, loader) : NULL;
  mLoad = cLoader ? (*env)->GetMethodID(env, cLoader, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;") : NULL;
  nome = (*env)->NewStringUTF(env, "space.nuvio.nativelegacy.NvPlayer");
  achada = (mLoad && nome) ? (jclass)(*env)->CallObjectMethod(env, loader, mLoad, nome) : NULL;
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); achada = NULL; }
  if (achada) { gCls = (*env)->NewGlobalRef(env, achada); if (!resolverMetodos(env)) gCls = NULL; }
  if (nome) (*env)->DeleteLocalRef(env, nome);
  if (achada) (*env)->DeleteLocalRef(env, achada);
  if (cLoader) (*env)->DeleteLocalRef(env, cLoader);
  if (loader) (*env)->DeleteLocalRef(env, loader);
  (*env)->DeleteLocalRef(env, cAct);
  (*env)->DeleteLocalRef(env, act);
  return gCls != NULL;
}

// UTF-8 -> jstring (UTF-16). O NewStringUTF do JNI e UTF-8 MODIFICADO e erra
// em tudo fora do BMP; cabecalhos e URLs raramente passam disso, mas o custo e
// pequeno.
static jstring paraJString(JNIEnv *env, const char *s) {
  jchar buf[NV_MEDIA_URL_MAX];
  int n = 0;
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  while (*p && n < NV_MEDIA_URL_MAX - 2) {
    unsigned c = *p++, extra = 0;
    if (c >= 0xF0) { c &= 0x07; extra = 3; }
    else if (c >= 0xE0) { c &= 0x0F; extra = 2; }
    else if (c >= 0xC0) { c &= 0x1F; extra = 1; }
    else if (c >= 0x80) c = 0xFFFD;
    while (extra-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    if (c >= 0x10000) { c -= 0x10000; buf[n++] = (jchar)(0xD800 + (c >> 10)); buf[n++] = (jchar)(0xDC00 + (c & 0x3FF)); }
    else buf[n++] = (jchar)c;
  }
  return (*env)->NewString(env, buf, n);
}

// jstring (UTF-16) -> UTF-8 de verdade em dst (GetStringUTFChars daria CESU-8
// para emoji, que o SDL_ttf nao le).
static void deJString(JNIEnv *env, jstring js, char *dst, size_t tam) {
  const jchar *u;
  jsize n, i;
  size_t o = 0;
  if (tam == 0) return;
  dst[0] = 0;
  if (!js) return;
  u = (*env)->GetStringChars(env, js, NULL);
  if (!u) return;
  n = (*env)->GetStringLength(env, js);
  for (i = 0; i < n && o + 5 < tam; i++) {
    unsigned c = u[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000) {
      c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00); i++;
    }
    if (c < 0x80) dst[o++] = (char)c;
    else if (c < 0x800) { dst[o++] = (char)(0xC0 | (c >> 6)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
    else if (c < 0x10000) { dst[o++] = (char)(0xE0 | (c >> 12)); dst[o++] = (char)(0x80 | ((c >> 6) & 0x3F)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
    else { dst[o++] = (char)(0xF0 | (c >> 18)); dst[o++] = (char)(0x80 | ((c >> 12) & 0x3F));
           dst[o++] = (char)(0x80 | ((c >> 6) & 0x3F)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
  }
  dst[o] = 0;
  (*env)->ReleaseStringChars(env, js, u);
}

// Env do fio que chama (o SDL ja anexa o fio do app) ou NULL sem ponte.
static JNIEnv *ambiente(void) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  if (!env || !garantirPonte(env)) return NULL;
  return env;
}
static void fimChamada(JNIEnv *env) {
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); printf("[video] android: excecao no NvPlayer\n"); fflush(stdout); }
}
static void kSemArg(jmethodID m) {
  JNIEnv *env = ambiente();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, gCls, m);
  fimChamada(env);
}
static void kInt(jmethodID m, int v) {
  JNIEnv *env = ambiente();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, gCls, m, (jint)v);
  fimChamada(env);
}

static int precarregarVideo(const char *url, const char *cab, double segundos,
                            double pct, int buffer, int cacheMb, unsigned token,
                            const char *idiomaAudio, int kbps, int proximo) {
  JNIEnv *env;
  jmethodID metodo;
  jstring u, c, a;
  int inicioMs, fracao, ok;
  if (!url || !*url || !token || token > INT_MAX || xtream_url_limitada(url)) return 0;
  env = ambiente();
  metodo = proximo ? mPrepararProximo : mPreparar;
  if (!env || !metodo || !mPrepararEstado || !mCancelarPreparo || !mAbrirPreparada) return 0;
  inicioMs = isfinite(segundos) && segundos > 0.0 && segundos <= INT_MAX / 1000.0
               ? (int)(segundos * 1000.0) : 0;
  fracao = !inicioMs && isfinite(pct) && pct > 0.0 && pct < 100.0
               ? (int)(pct * 100.0 + 0.5) : 0;
  u = paraJString(env, nv_media_url(url));
  c = u && !(*env)->ExceptionCheck(env) ? paraJString(env, cab ? cab : "") : NULL;
  a = c && !(*env)->ExceptionCheck(env) ? paraJString(env, idiomaAudio ? idiomaAudio : "") : NULL;
  if (!u || !c || !a) {
    if (u) (*env)->DeleteLocalRef(env, u);
    if (c) (*env)->DeleteLocalRef(env, c);
    if (a) (*env)->DeleteLocalRef(env, a);
    fimChamada(env); return 0;
  }
  (*env)->CallStaticVoidMethod(env, gCls, metodo, u, c, (jint)inicioMs,
      (jint)fracao, (jint)token, (jint)buffer, (jint)cacheMb, a, (jint)kbps);
  ok = !(*env)->ExceptionCheck(env);
  (*env)->DeleteLocalRef(env, u); (*env)->DeleteLocalRef(env, c);
  (*env)->DeleteLocalRef(env, a);
  fimChamada(env);
  return ok;
}
int video_precarregar(const char *url, const char *cab, double segundos,
                     double pct, int buffer, int cacheMb, unsigned token, const char *idiomaAudio, int kbps) {
  return precarregarVideo(url, cab, segundos, pct, buffer, cacheMb, token, idiomaAudio, kbps, 0);
}
int video_precarregar_proximo(const char *url, const char *cab, double segundos,
                             double pct, int buffer, int cacheMb, unsigned token, const char *idiomaAudio, int kbps) {
  return precarregarVideo(url, cab, segundos, pct, buffer, cacheMb, token, idiomaAudio, kbps, 1);
}
int video_precarregar_estado(unsigned token) {
  JNIEnv *env = ambiente();
  int estado;
  if (!env || !mPrepararEstado || !token || token > INT_MAX) return 0;
  estado = (*env)->CallStaticIntMethod(env, gCls, mPrepararEstado, (jint)token);
  if ((*env)->ExceptionCheck(env)) { fimChamada(env); return 0; }
  return estado >= -1 && estado <= 2 ? estado : 0;
}
void video_precarregar_cancelar(unsigned token) {
  JNIEnv *env;
  if (!token || preparoAdotar == token) preparoAdotar = 0;
  env = ambiente();
  if (env && mCancelarPreparo)
    (*env)->CallStaticVoidMethod(env, gCls, mCancelarPreparo, (jint)token);
  if (env) fimChamada(env);
}
void video_precarregar_adotar(unsigned token) { preparoAdotar = token <= INT_MAX ? token : 0; }

// --- RESERVA POR AUDIO DA SINCRONIA DE LEGENDA (06/11; legsync.h) -----------
// A sincronia por audio do NuvioTV-Reshaped mora na casca (ReservaAudio.kt).
// legsync chama estas tres no fio do player, fora do proprio lock; o Kotlin so
// posta ao fio principal. As falas da legenda vao prontas: o C ja baixou e leu.
static void raArmar(int dadosMoveis) {
  JNIEnv *env = ambiente();
  if (!env || !mAudioSyncArmar) return;
  (*env)->CallStaticVoidMethod(env, gCls, mAudioSyncArmar, (jint)(dadosMoveis ? 1 : 0));
  fimChamada(env);
}

// UTF-8 longo -> jstring (paraJString tem teto de URL).
static jstring jstringLongo(JNIEnv *env, const char *s) {
  size_t n = s ? strlen(s) : 0, k = 0;
  jchar *buf = malloc((n + 1) * sizeof *buf);
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  jstring r;
  if (!buf) return NULL;
  while (*p) {
    unsigned c = *p++, extra = 0;
    if (c >= 0xF0) { c &= 0x07; extra = 3; }
    else if (c >= 0xE0) { c &= 0x0F; extra = 2; }
    else if (c >= 0xC0) { c &= 0x1F; extra = 1; }
    else if (c >= 0x80) c = 0xFFFD;
    while (extra-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    if (c >= 0x10000) { c -= 0x10000; buf[k++] = (jchar)(0xD800 + (c >> 10)); buf[k++] = (jchar)(0xDC00 + (c & 0x3FF)); }
    else buf[k++] = (jchar)c;
  }
  r = (*env)->NewString(env, buf, (jsize)k);
  free(buf);
  return r;
}

static void raAssumir(const char *chave, const char *idioma, const LegendaDocumento *doc) {
  JNIEnv *env = ambiente();
  const LegendaCue *v;
  int n = 0, i;
  jlongArray ini = NULL, fim = NULL;
  jobjectArray txt = NULL;
  jclass cStr;
  jstring jc = NULL, ji = NULL;
  if (!env || !mAudioSyncAssumir || !doc) return;
  v = legenda_documento_dados(doc, &n);
  if (n < 0) n = 0;
  cStr = (*env)->FindClass(env, "java/lang/String");
  ini = (*env)->NewLongArray(env, n);
  fim = (*env)->NewLongArray(env, n);
  txt = cStr ? (*env)->NewObjectArray(env, n, cStr, NULL) : NULL;
  jc = jstringLongo(env, chave); ji = paraJString(env, idioma ? idioma : "");
  if (ini && fim && txt && jc && ji) {
    jlong *a = malloc((size_t)(n ? n : 1) * sizeof *a), *b = malloc((size_t)(n ? n : 1) * sizeof *b);
    if (a && b) {
      for (i = 0; i < n; i++) {
        jstring t = jstringLongo(env, v[i].texto);
        a[i] = (jlong)llround(v[i].inicio * 1000.0); b[i] = (jlong)llround(v[i].fim * 1000.0);
        if (t) { (*env)->SetObjectArrayElement(env, txt, i, t); (*env)->DeleteLocalRef(env, t); }
      }
      (*env)->SetLongArrayRegion(env, ini, 0, n, a);
      (*env)->SetLongArrayRegion(env, fim, 0, n, b);
      (*env)->CallStaticVoidMethod(env, gCls, mAudioSyncAssumir, jc, ji, ini, fim, txt);
    }
    free(a); free(b);
  }
  fimChamada(env);
  if (jc) (*env)->DeleteLocalRef(env, jc);
  if (ji) (*env)->DeleteLocalRef(env, ji);
  if (ini) (*env)->DeleteLocalRef(env, ini);
  if (fim) (*env)->DeleteLocalRef(env, fim);
  if (txt) (*env)->DeleteLocalRef(env, txt);
  if (cStr) (*env)->DeleteLocalRef(env, cStr);
}

static void raParar(void) {
  JNIEnv *env = ambiente();
  if (!env || !mAudioSyncParar) return;
  (*env)->CallStaticVoidMethod(env, gCls, mAudioSyncParar);
  fimChamada(env);
}

static const LegSyncAudio reservaAudio = { raArmar, raAssumir, raParar };
static void ligarReservaAudio(void) {
  legsync_audio_backend(mAudioSyncArmar && mAudioSyncAssumir && mAudioSyncParar ? &reservaAudio : NULL);
}

// Do Kotlin (fio principal, a cada mudanca do mapa).
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncModelo(JNIEnv *env, jclass cls,
    jstring chave, jlongArray de, jdoubleArray escala, jdoubleArray desloc, jboolean estimado) {
  char k[1024];
  LegSyncAudioTrecho t[LEGSYNC_AUDIO_TRECHOS];
  jsize n, i;
  (void)cls;
  deJString(env, chave, k, sizeof k);
  n = de ? (*env)->GetArrayLength(env, de) : 0;
  if (escala && (*env)->GetArrayLength(env, escala) < n) n = (*env)->GetArrayLength(env, escala);
  if (desloc && (*env)->GetArrayLength(env, desloc) < n) n = (*env)->GetArrayLength(env, desloc);
  if (!escala || !desloc) n = 0;
  if (n > LEGSYNC_AUDIO_TRECHOS) n = LEGSYNC_AUDIO_TRECHOS;
  for (i = 0; i < n; i++) {
    jlong d; jdouble e, s;
    (*env)->GetLongArrayRegion(env, de, i, 1, &d);
    (*env)->GetDoubleArrayRegion(env, escala, i, 1, &e);
    (*env)->GetDoubleArrayRegion(env, desloc, i, 1, &s);
    t[i].deMs = (long long)d; t[i].escala = (double)e; t[i].deslocMs = (double)s;
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return; }
  legsync_audio_modelo(k, t, (int)n, estimado ? 1 : 0);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncFalhou(JNIEnv *env, jclass cls,
    jstring chave, jstring motivo) {
  char k[1024], m[128];
  (void)cls;
  deJString(env, chave, k, sizeof k); deJString(env, motivo, m, sizeof m);
  legsync_audio_falhou(k, m);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncTrocar(JNIEnv *env, jclass cls,
    jstring chave, jstring url) {
  char k[1024], u[1024];
  (void)cls;
  deJString(env, chave, k, sizeof k); deJString(env, url, u, sizeof u);
  legsync_audio_trocar(k, u);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncLog(JNIEnv *env, jclass cls, jstring texto) {
  char t[2048];   // [quadro] lines carry the panel's whole mode list
  (void)cls;
  deJString(env, texto, t, sizeof t);
  printf("%s\n", t);
  fflush(stdout);
}

// Separadores das listas que voltam ao Kotlin (ReservaAudio.kt): registro
// 0x1E, campo 0x1F; tirados do texto, que nunca os tem de proposito.
static void raJuntar(char **buf, size_t *n, size_t *cap, const char *s, int limpar) {
  size_t k = strlen(s ? s : "");
  if (*n + k + 2 > *cap) {
    size_t novo = (*cap ? *cap * 2 : 4096); char *b;
    while (novo < *n + k + 2) novo *= 2;
    b = realloc(*buf, novo);
    if (!b) return;
    *buf = b; *cap = novo;
  }
  for (size_t i = 0; i < k; i++) {
    char c = s[i];
    if (limpar && (c == 0x1E || c == 0x1F)) c = ' ';
    (*buf)[(*n)++] = c;
  }
  (*buf)[*n] = 0;
}

// As legendas dos add-ons desta sessao (candidatas da troca): url, idioma, nome.
JNIEXPORT jstring JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncCandidatas(JNIEnv *env, jclass cls) {
  Legenda *v = malloc(sizeof *v * LEG_MAX);
  char *buf = NULL; size_t n = 0, cap = 0;
  int nv, i;
  jstring r;
  (void)cls;
  if (!v) return NULL;
  nv = addons_legendas_copiar(v, LEG_MAX, NULL, NULL);
  for (i = 0; i < nv; i++) {
    if (!v[i].url[0]) continue;
    if (n) raJuntar(&buf, &n, &cap, "\x1e", 0);
    raJuntar(&buf, &n, &cap, v[i].url, 1); raJuntar(&buf, &n, &cap, "\x1f", 0);
    raJuntar(&buf, &n, &cap, legenda_idioma(v[i].idioma, v[i].arquivo), 1); raJuntar(&buf, &n, &cap, "\x1f", 0);
    raJuntar(&buf, &n, &cap, v[i].provedor[0] ? v[i].provedor : v[i].rotulo, 1);
  }
  free(v);
  r = jstringLongo(env, buf ? buf : "");
  free(buf);
  return r;
}

// Baixa e le uma legenda pelo caminho de sempre (rede, charset, SRT/ASS/VTT):
// "inicioMs 0x1F fimMs 0x1F texto" por registro. Bloqueante: so dos fios do
// controlador Kotlin, nunca do principal.
JNIEXPORT jstring JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncFalas(JNIEnv *env, jclass cls, jstring url) {
  char u[1024], num[48];
  long nb = 0;
  char *bruto, *buf = NULL; size_t n = 0, cap = 0;
  LegendaDocumentoInfo info;
  LegendaDocumento *doc;
  const LegendaCue *v;
  int nc = 0, i;
  jstring r;
  (void)cls;
  deJString(env, url, u, sizeof u);
  if (!u[0]) return NULL;
  bruto = rede_baixar_bin(u, 20, &nb);
  if (!bruto) return NULL;
  memset(&info, 0, sizeof info);
  info.flags = LEGENDA_DOC_COMPLETO;
  doc = legenda_documento_bytes(bruto, nb, &info);
  free(bruto);
  if (!doc) return NULL;
  v = legenda_documento_dados(doc, &nc);
  for (i = 0; i < nc; i++) {
    if (n) raJuntar(&buf, &n, &cap, "\x1e", 0);
    snprintf(num, sizeof num, "%lld\x1f%lld\x1f", (long long)llround(v[i].inicio * 1000.0), (long long)llround(v[i].fim * 1000.0));
    raJuntar(&buf, &n, &cap, num, 0);
    raJuntar(&buf, &n, &cap, v[i].texto, 1);
  }
  legenda_documento_liberar(doc);
  r = buf ? jstringLongo(env, buf) : NULL;
  free(buf);
  return r;
}

// --- estado ------------------------------------------------------------------
#define MAX_FAIXAS NV_FAIXA_MAX
static VideoFaixa faixaAudio[MAX_FAIXAS], faixaLeg[MAX_FAIXAS];
static volatile int nAudio, nLeg, audioAtual, legAtual = -1;
static SDL_mutex *travaLeg;
static char legTexto[1024];
static Uint32 legAte;

static char urlAtual[NV_MEDIA_URL_MAX];
static char cabecalhos[2048];
// ULTIMA JANELA ENTREGUE ao Kotlin (dedupe de reenvio; ver janelaSeMudou, la
// embaixo, onde a regra vive junto das funcoes que enviam).
static int envX, envY, envW, envH, envEnc, temEnv;
// prontoLoad = o player preparou (evento 1); primeiroQuadro = evento 8.
// video_pronto() so e 1 com imagem (ver o cabecalho).
static _Atomic int superficieEstavel;
static int ativo;
static _Atomic int prontoLoad, primeiroQuadro, falhou, terminou, tocando, largura, altura;
static _Atomic int conflito, semDecoderAudio;
// PAUSA CONFIRMADA (player_suspender): o pedido daqui e o evento 3 do Kotlin
// DEPOIS dele. O evento chega do fio principal ~3 ms depois (medido na TCL,
// 02/10); um evento 2 (tocando) no meio desfaz a confirmacao.
static _Atomic int pausaPedida, pausaVista;
static _Atomic int durMs, bufferando, posMs, posNativoMs;
static pthread_mutex_t travaAmostraJ = PTHREAD_MUTEX_INITIALIZER;
static int posAmostraMs;
static Uint64 posAmostraEm;
// VELOCIDADE (#202, video.h): o ExoPlayer novo de cada abertura nasce em 1x
// (velEnviada = 100 no abrirSessao) e o video_bombear reaplica o pedido assim
// que ele esta pronto. setPlaybackSpeed aceita qualquer valor positivo; com o
// audio em PASSTHROUGH (bitstream ao receptor) eu acho que o sink nao consegue
// mudar o tempo e o Media3 segue em 1x, sem erro — nao provado em TV.
static volatile int velPedida = 100, velEnviada = 100, velRecusada;
static _Atomic Uint32 bufferDesde, tocandoDesde;
static Uint32 liveRequestDesde;
static int liveRequestIniciado;
extern int player_eh_canal(void);

static volatile const char *hdrAtual = "none";
static volatile int dvAtual, atmosAtual;
static unsigned sessao;
// Signed position and buffer edge are sampled together in the same live window.
// Protected by travaRetomada and scoped to the current open generation.
static jlong livePosMs, liveBufferFimMs;
static int liveProgressoValido, liveBufferValido;
static int sampleBytes = -1, samplePeakBytes = -1;
static unsigned liveSegmentoMs; // protected by travaRetomada; reset on each open
static Uint32 liveRecuperandoAte; // protected by travaRetomada, with the open generation
// F07: the player arms the next video_tocar with its cache limit
// (cacheboost_backend_cache); trailers never arm, so they stay uncached and
// at 100%. `cacheSessao` survives the reconnection reopens of that video.
static int bufferPreset, bufferEnviado;
// Playback StreamFit (redefit.h): declared kbps of this open (0 = trailer or
// unknown), sent sticky to Kotlin for the buffer size; last seek/track switch
// so their BUFFERING is not counted as a rebuffer. State under travaStats.
static int redeKbps, kbpsEnviado = -1;
static int fonteKbpsSessao; // pinned at source open, retained across reconnects
static volatile Uint32 acaoMs;
static int cacheArmado = -1, cacheSessao, cacheEnviado, playerSessao;
// Warm resume (#492): id of the title the player armed for the next open, the
// one of this open (empty for trailers/channels) and the one Kotlin has.
static char tituloArmado[96], tituloSessao[96], tituloEnviado[96];
static int ganhoEnviado = CB_VOL_NORMAL;
static int retomadaInicialEstado = -1;
static pthread_mutex_t travaRetomada = PTHREAD_MUTEX_INITIALIZER;

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLive(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return player_eh_canal() != 0;
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLiveRequest(JNIEnv *env, jclass cls, jint geracao) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && (unsigned)geracao == sessao) {
    liveRequestDesde = SDL_GetTicks();
    liveRequestIniciado = 1;
    bufferDesde = liveRequestDesde;
  }
  pthread_mutex_unlock(&travaRetomada);
}
unsigned video_live_pedido_ms(void) {
  pthread_mutex_lock(&travaRetomada);
  unsigned ms = liveRequestIniciado ? SDL_GetTicks() - liveRequestDesde : 0;
  pthread_mutex_unlock(&travaRetomada);
  return ms;
}
#define ANDROID_FURO_PRAZO_MS 3000u   // sem quadro (so audio): abre 3 s depois de tocar

typedef struct {
  unsigned geracao;
  int identificado;
  int cod;
  int isVideo;
  char txt[64];
} AndroidErroSnapshot;

// RECONEXAO (video_reconexao.h): igual ao .tpk. O evento 5 so ANOTA; a
// decisao e o recarregar sao do video_bombear.
static NvReconexao recon;
static int reconProxima, reconPermitida, reconIniciou;
static int reconErroPend, reconErroCod, reconErroVideo;
static int reconAudio = -1, reconLeg = -1;
static volatile int reconFaixasPend;
static int reconBuscarMs = -1;
static int reconPausado;
static int recarregarPausa = -1, recarregarPosMs;
static char erroTxt[64];
static unsigned reconErroGeracao;
static int reconErroIdentificado;
static AndroidErroSnapshot consErro;
// Ordem de trava: travaRetomada (externa) -> travaErro (interna).
// Pendente (reconErro*/erroTxt) e consumido (consErro) sao isolados sob a
// mesma trava: um evento pendente nunca altera o snapshot ja consumido.
static pthread_mutex_t travaErro = PTHREAD_MUTEX_INITIALIZER;

static int erroPublicarSeAtualEx(unsigned geracao, int exigirGeracao, int identificado,
                                 int cod, int isVideo, const char *txt) {
  int aceito = 0;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && sessao != 0 && (!exigirGeracao || (geracao != 0 && geracao == sessao))) {
    pthread_mutex_lock(&travaErro);
    if (identificado || !(reconErroPend && reconErroIdentificado && reconErroGeracao == sessao)) {
      reconErroGeracao = sessao;
      reconErroIdentificado = identificado ? 1 : 0;
      reconErroCod = cod;
      reconErroVideo = isVideo ? 1 : 0;
      if (txt) snprintf(erroTxt, sizeof erroTxt, "%s", txt);
      else erroTxt[0] = 0;
      reconErroPend = 1;
      tocando = 0;
      aceito = 1;
    }
    pthread_mutex_unlock(&travaErro);
  }
  pthread_mutex_unlock(&travaRetomada);
  return aceito;
}

static int erroPublicarSeAtual(unsigned geracao, int cod, int isVideo, const char *txt) {
  return erroPublicarSeAtualEx(geracao, 1, 1, cod, isVideo, txt);
}

static int erroPublicarAtual(int cod, int isVideo, const char *txt) {
  return erroPublicarSeAtualEx(0, 0, 1, cod, isVideo, txt);
}

static int erroPublicarLegado(int cod, int isVideo, const char *txt) {
  return erroPublicarSeAtualEx(0, 0, 0, cod, isVideo, txt);
}

static int erroTomar(int *cod, char *txt, size_t txtTam) {
  int pend = 0;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  if (reconErroPend) {
    if (ativo && reconErroGeracao != 0 && reconErroGeracao == sessao) {
      consErro.geracao = reconErroGeracao;
      consErro.identificado = reconErroIdentificado;
      consErro.cod = reconErroCod;
      consErro.isVideo = reconErroVideo;
      snprintf(consErro.txt, sizeof consErro.txt, "%s", erroTxt);
      *cod = reconErroCod;
      if (txt && txtTam) snprintf(txt, txtTam, "%s", erroTxt);
      pend = 1;
    }
    reconErroGeracao = 0;
    reconErroIdentificado = 0;
    reconErroCod = 0;
    reconErroVideo = 0;
    erroTxt[0] = 0;
    reconErroPend = 0;
  }
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return pend;
}

static int erroPendente(void) {
  int pend;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  pend = reconErroPend && ativo && reconErroGeracao != 0 && reconErroGeracao == sessao;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return pend;
}
// TorBox burn-in reopen landing (tbq_host_reabrir): the point video_pos holds
// until the new player plays (-1 none).
static double tbqSegura = -1;

// Media3 I/O failures, including HTTP rejection and premature EOF. Recovery
// is bounded; the app can renew the addon URL after reopening fails.
static int erroDeRede(int cod) { return (cod >= 2000 && cod <= 2002) ||
                                      (cod >= 2004 && cod <= 2006) || cod == 2008; }

void video_escolher_audio(int i);

// A ORDEM DO AUDIO (audioescolha.h), como no video_tpk.c; sem regra que
// decida, fica a do arquivo.
static void escolherAudioPreferido(void) {
  AudioCand c[MAX_FAIXAS];
  int i, o, k;
  if (nAudio < 2) return;
  for (i = 0; i < nAudio; i++) {
    c[i].idioma = faixaAudio[i].idioma; c[i].codec = faixaAudio[i].codec; c[i].rotulo = faixaAudio[i].rotulo;
    c[i].canais = faixaAudio[i].canais;
    // O FFmpeg do player decodifica DTS/TrueHD: aqui nao ha o limite da LG e
    // da Samsung, entao DTS/TrueHD concorre igual (dts = 0): no idioma vale a
    // primeira faixa do arquivo, seja qual for o codec (dono, 15/10).
    c[i].dts = 0; c[i].pode = 1; c[i].numero = faixaAudio[i].numero;
  }
  k = audioesc_escolher(c, nAudio, &o);
  if (k < 0 || k == audioAtual) return;
  printf("[video] audio pela ordem (%s): %s (faixa %d de %d)\n", audioesc_origem_nome(o), faixaAudio[k].rotulo, k + 1, nAudio);
  video_escolher_audio(k);
}

// SONDA DO MKV (so com libass). mkvEstado: 0 nada a fazer, 1 procurando, 2 fio
// na rede, 3 lido (ou desistiu). faixasNovas = o cabecalho ainda nao foi
// aplicado a lista do Media3 (video_bombear aplica). travaFaixasMkv: a lista
// e escrita pelo fio do Kotlin (nativeFaixasFim) e pelo fio do app (aplicar).
#ifdef NV_ASS_LIBASS
static MkvFaixa mkvFx[MKV_MAX_FAIXAS];
static volatile int mkvN, mkvEstado, faixasNovas, mkvSondarJa, mkvNaoMkv;
static volatile unsigned mkvGeracao;
static Uint32 mkvOlhou;
static pthread_mutex_t travaFaixasMkv = PTHREAD_MUTEX_INITIALIZER;
static void sondaZerar(const char *u, int limitada);
#endif
// RELOGIO DA LEGENDA (video_relogio_amostra): a posicao de cada nativePos com a
// hora (CLOCK_MONOTONIC, s) em que chegou. A chamada JNI e sincrona com a
// leitura do currentPosition no Kotlin: a incerteza e de microssegundos.
static pthread_mutex_t travaAmostra = PTHREAD_MUTEX_INITIALIZER;
static struct { double pos, carimbo; unsigned seq; int valido; } amostra;
static unsigned amostraSeq;
static struct { int n; } leituras;   // nativePos/nativeRelogio desde o ultimo [ass] 10s
static double monoAgora(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}
static void amostraZerar(void) {
  pthread_mutex_lock(&travaAmostra); amostra.valido = 0; pthread_mutex_unlock(&travaAmostra);
}
static void amostraGuardar(int ms) {
  double agora = monoAgora();
  pthread_mutex_lock(&travaAmostra);
  amostra.pos = ms / 1000.0; amostra.carimbo = agora; amostra.valido = 1;
  amostra.seq = ++amostraSeq ? amostraSeq : ++amostraSeq;
  leituras.n++;
  pthread_mutex_unlock(&travaAmostra);
}

// --- natives (Kotlin -> C) ----------------------------------------------------
// Fio principal do Kotlin, depois que o player conhece as faixas: uma chamada
// por faixa (tipo 0 = audio, 1 = legenda) e no fim nativeFaixasFim. O contador
// so sobe no fim, com a lista inteira escrita.
static VideoFaixa novasA[MAX_FAIXAS], novasL[MAX_FAIXAS];
static int nNovasA, nNovasL;

// `flags` (#287): bit 0 = SELECTION_FLAG_FORCED, bit 1 = ROLE_FLAG_DESCRIBES_
// MUSIC_AND_SOUND (SDH); `nome` = Format.label (o Name da faixa do MKV).
// `mime`/`canais` (#293): codec e canais da faixa de audio.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFaixa(JNIEnv *env, jclass cls, jint tipo, jint idx, jstring lingua,
                                                                       jint flags, jstring nome, jstring mime, jint canais) {
  VideoFaixa *f;
  char l[16], nm[48], mm[24], ai[40];
  (void)cls;
  deJString(env, lingua, l, sizeof l);
  deJString(env, nome, nm, sizeof nm);
  if (tipo == 0) { if (nNovasA >= MAX_FAIXAS) return; f = &novasA[nNovasA++]; }
  else           { if (nNovasL >= MAX_FAIXAS) return; f = &novasL[nNovasL++]; }
  memset(f, 0, sizeof *f);
  f->numero = idx;
  f->ordinalMkv = tipo ? idx : -1;
  if (strcmp(l, "und") && strcmp(l, "unknown") && strcmp(l, "zxx")) snprintf(f->idioma, sizeof f->idioma, "%s", l);
  if (f->idioma[0]) snprintf(f->rotulo, sizeof f->rotulo, "%s", i18n(ling_nome(f->idioma)));
  else snprintf(f->rotulo, sizeof f->rotulo, "%s %d", i18n(tipo ? "Legenda" : "Áudio"),
                tipo ? nNovasL : nNovasA);
  if (tipo) {
    const char *r;
    // O nome de exibicao nao passa pelo buffer curto usado pela classificacao.
    // deJString preserva UTF-8 completo, inclusive emoji, ate o limite do campo.
    deJString(env, nome, f->nome, sizeof f->nome);
    f->tipoLeg = ling_tipo_legenda(nm, flags & 1, (flags & 2) != 0);
    f->letreiro = f->tipoLeg == LING_LEG_FORCADA || f->tipoLeg == LING_LEG_LETREIROS;
    r = ling_tipo_legenda_rotulo(f->tipoLeg);
    if (r) {
      size_t k = strlen(f->rotulo);
      snprintf(f->rotulo + k, sizeof f->rotulo - k, "  \xc2\xb7  %s", i18n(r));
    }
  } else {
    // #293: codec (mime do Format) e canais; a linha de baixo da folha de Audio
    // vira "E-AC-3 5.1 Atmos". Mime desconhecido: rotulo como estava.
    deJString(env, mime, mm, sizeof mm);
    snprintf(f->codec, sizeof f->codec, "%s", mm);
    f->canais = canais;
    if (audioinfo_texto(mm, canais, 0, ai, sizeof ai))
    { char base[sizeof f->rotulo];
      snprintf(base, sizeof base, "%s", f->rotulo);
      snprintf(f->rotulo, sizeof f->rotulo, "%s  \xc2\xb7  %s", base, ai); }
  }
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFaixasFim(JNIEnv *env, jclass cls, jint selAudio, jint selLeg) {
  // Lista de legendas VAZIA mandada com a de audio ja existente = releitura so
  // do audio (HLS que publica as faixas depois de tocar): a legenda que o app
  // ja escolheu fica.
  int releitura = (nAudio || nLeg) && !nNovasL && nLeg;
  (void)env; (void)cls; (void)selLeg;
  memcpy(faixaAudio, novasA, (size_t)nNovasA * sizeof *novasA);   // so as preenchidas
  audioAtual = selAudio >= 0 ? selAudio : 0;
  if (!releitura) {
#ifdef NV_ASS_LIBASS
    pthread_mutex_lock(&travaFaixasMkv);
#endif
    memcpy(faixaLeg, novasL, (size_t)nNovasL * sizeof *novasL);
    legAtual = -1;   // o Kotlin sobe com legenda desligada; quem liga e o app (faixas.c)
    nLeg = nNovasL;
#ifdef NV_ASS_LIBASS
    faixasNovas = 1;   // video_bombear reaplica o cabecalho do MKV, se ja lido
    pthread_mutex_unlock(&travaFaixasMkv);
#endif
  }
  nAudio = nNovasA;
  nNovasA = nNovasL = 0;
  printf("[video] faixas: %d audio, %d legenda\n", nAudio, nLeg);
  fflush(stdout);
  // TorBox's burned stream: the menus keep the file's tracks (tbqueima.h).
  if (tbq_ativo()) { reconFaixasPend = 0; return; }
  // Recarregar de reconexao: devolve as faixas que a pessoa tinha.
  if (reconFaixasPend) {
    if (!releitura && reconLeg >= -1 && reconLeg < nLeg) video_escolher_legenda(reconLeg);
    if (nAudio > 0) {
      reconFaixasPend = 0;
      if (reconAudio >= 0 && reconAudio < nAudio) video_escolher_audio(reconAudio);
    }
    printf("[video] reconexao: faixas devolvidas (audio %d, legenda %d)\n", reconAudio, reconLeg);
    fflush(stdout);
    return;
  }
  escolherAudioPreferido();
}

// Texto da legenda embutida em vigor, valido por `durMs` (estimada no Kotlin:
// o Media3 nao diz quando o cue acaba, so quando o proximo grupo chega).
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLegenda(JNIEnv *env, jclass cls, jstring texto, jint dur) {
  char buf[sizeof legTexto];
  (void)cls;
  if (!travaLeg) return;
  deJString(env, texto, buf, sizeof buf);
  SDL_LockMutex(travaLeg);
  memcpy(legTexto, buf, sizeof legTexto);
  legAte = SDL_GetTicks() + (Uint32)(dur > 0 ? dur : 3000);
  SDL_UnlockMutex(travaLeg);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativePos(JNIEnv *env, jclass cls,
    jlong ms, jlong fimMs, jboolean live, jint memoria, jint geracao) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && (unsigned)geracao == sessao) {
    /* Media3 TIME_UNSET is not a playback position. */
    int conhecida = ms > (jlong)(INT64_MIN + 1);
    posMs = posNativoMs = !conhecida || ms < 0 ? 0 : ms > INT_MAX ? INT_MAX : (int)ms;
    pthread_mutex_lock(&travaAmostraJ);
    posAmostraMs = posMs; posAmostraEm = nv_ticks64();
    pthread_mutex_unlock(&travaAmostraJ);
    if (conhecida && !live) amostraGuardar(posNativoMs);   // the subtitle clock (2.0.9)
    liveProgressoValido = live && conhecida;
    livePosMs = conhecida ? ms : 0;
    liveBufferValido = liveProgressoValido && fimMs > (jlong)(INT64_MIN + 1) && fimMs >= ms;
    liveBufferFimMs = liveBufferValido ? fimMs : 0;
    /* Sample allocator only: excludes decoder, textures and retained free blocks. */
    sampleBytes = memoria >= 0 ? memoria : -1;
    if (sampleBytes > samplePeakBytes) samplePeakBytes = sampleBytes;
  }
  pthread_mutex_unlock(&travaRetomada);
}

// Relogio rapido da legenda (40 ms, so com o libass desenhando; ligado por
// escolher(3, 1) em video_bombear): so a posicao, sem o resto do tique.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeRelogio(JNIEnv *env, jclass cls,
    jlong ms, jint geracao) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && !liveProgressoValido && (unsigned)geracao == sessao && ms >= 0 && ms <= INT_MAX) {
    posMs = posNativoMs = (int)ms;
    amostraGuardar(posNativoMs);
  }
  pthread_mutex_unlock(&travaRetomada);
}

// ESTATISTICAS AO VIVO (video.h, VideoStats): o Kotlin manda 1x/s, do fio
// principal, o que ele CONTA — bytes do socket (ParaleloDataSource), buffer
// (bufferedPosition), conexoes abertas, 1o byte, host final e quadros
// (AnalyticsListener). A trava e curta: o app copia no quadro dele.
static pthread_mutex_t travaStats = PTHREAD_MUTEX_INITIALIZER;
static VideoStats statsAndroid;
static VideoInfo infoAndroid;
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeInfo(JNIEnv *env, jclass cls,
    jstring codec, jstring container, jfloat fps, jint kbps) {
  VideoInfo info = {0}; (void)cls;
  deJString(env, codec, info.codec, sizeof info.codec);
  deJString(env, container, info.container, sizeof info.container);
  info.fps = fps > 0 ? fps : 0; info.kbps = kbps > 0 ? kbps : 0;
  pthread_mutex_lock(&travaStats); infoAndroid = info; pthread_mutex_unlock(&travaStats);
}
void video_informacoes(VideoInfo *s) {
  int a = video_ativo();
  pthread_mutex_lock(&travaStats);
  *s = a ? infoAndroid : (VideoInfo){0};
  pthread_mutex_unlock(&travaStats);
}
static RedeFit redeFit;
static int statsValido, redeMinMs = -1, redeMaxMs = -1, redeMaxMb = -1;
static double redeMbps = -1;
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeStats(JNIEnv *env, jclass cls,
    jlong bytes, jint bufferMs, jint alvoMs, jint conexoes, jint poolConexoes, jint primeiroByteMs,
    jlong perdidos, jlong quadros, jstring host, jint minMs, jint alvoMb, jint carregando) {
  char h[96];
  double mbps = -1;
  int sinal;
  int memoria, pico;
  (void)cls;
  pthread_mutex_lock(&travaRetomada);
  memoria = sampleBytes; pico = samplePeakBytes;
  pthread_mutex_unlock(&travaRetomada);
  deJString(env, host, h, sizeof h);
  pthread_mutex_lock(&travaStats);
  video_stats_vazio(&statsAndroid);
  statsAndroid.bytes = bytes >= 0 ? (long long)bytes : -1;
  statsAndroid.bufferSeg = bufferMs >= 0 ? bufferMs / 1000.0 : -1.0;
  statsAndroid.bufferAlvoSeg = alvoMs > 0 ? alvoMs / 1000.0 : 0.0;
  statsAndroid.conexoes = conexoes;
  statsAndroid.poolConexoes = poolConexoes;
  statsAndroid.primeiroByteMs = primeiroByteMs;
  statsAndroid.quadrosPerdidos = perdidos;
  statsAndroid.quadros = quadros;
  snprintf(statsAndroid.host, sizeof statsAndroid.host, "%s", h);
  statsValido = 1;
  sinal = redeFit.sinal;
  redeMinMs = minMs; redeMaxMs = alvoMs; redeMaxMb = alvoMb;
  if (redefit_segundo(&redeFit, bytes, carregando, redeKbps, (int)bufferMs, &mbps)) {
    redeMbps = mbps;
    /* English, numbers only: never URL, host or token. */
    printf("[rede] mbps=%.1f loading_s=%d/%d buffer_ms=%d declared_kbps=%d min_ms=%d max_ms=%d max_mb=%d sample_allocated_bytes=%d sample_peak_bytes=%d rebuffers=%d short=%d\n",
           mbps, redeFit.cargaUlt, REDEFIT_JANELA_S, (int)bufferMs, redeKbps, (int)minMs, (int)alvoMs,
           (int)alvoMb, memoria, pico, redeFit.rebufs, redeFit.baixas);
  }
  if (redeFit.sinal && !sinal)
    printf("[stream_fit] playback flagged reason=throughput mbps=%.1f declared_kbps=%d\n", mbps, redeKbps);
  pthread_mutex_unlock(&travaStats);
  fflush(stdout);
}
// 1 = this open's source cannot keep up (app.c tentarProximaFonteVOD).
int video_rede_lenta(void) {
  int s;
  pthread_mutex_lock(&travaStats); s = redeFit.sinal; pthread_mutex_unlock(&travaStats);
  return s;
}
void video_estatisticas(VideoStats *s) {
  int a = video_ativo();
  pthread_mutex_lock(&travaStats);
  if (statsValido && a) *s = statsAndroid;
  else video_stats_vazio(s);
  pthread_mutex_unlock(&travaStats);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeRetomada(JNIEnv *env, jclass cls, jint geracao, jint aceita) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if ((unsigned)geracao == sessao) retomadaInicialEstado = aceita ? 1 : -1;
  pthread_mutex_unlock(&travaRetomada);
}
int video_retomada_inicial_estado(void) {
  int estado;
  pthread_mutex_lock(&travaRetomada);
  estado = retomadaInicialEstado;
  pthread_mutex_unlock(&travaRetomada);
  return estado;
}
static unsigned novaRetomada(int estado, int novoAtivo, int *estavaAtivo) {
  unsigned geracao;
  pthread_mutex_lock(&travaRetomada);
  if (estavaAtivo) *estavaAtivo = ativo;
  ativo = novoAtivo ? 1 : 0;
  if (++sessao == 0) sessao++;
  geracao = sessao; retomadaInicialEstado = estado; liveRecuperandoAte = 0; liveSegmentoMs = 0;
  liveRequestDesde = 0; liveRequestIniciado = 0;
  posMs = posNativoMs = 0;
  livePosMs = liveBufferFimMs = 0; liveProgressoValido = liveBufferValido = 0;
  sampleBytes = samplePeakBytes = -1;
  pthread_mutex_lock(&travaErro);
  reconErroPend = 0; reconErroCod = 0; reconErroVideo = 0;
  reconErroGeracao = 0; reconErroIdentificado = 0; erroTxt[0] = 0;
  memset(&consErro, 0, sizeof consErro);
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return geracao;
}
// StreamFit (F03): the session the Kotlin player received with its open; the
// passive telemetry gate (streamfitpassiva.c) only accepts this generation.
unsigned video_android_sessao(void) {
  unsigned g;
  pthread_mutex_lock(&travaRetomada);
  g = sessao;
  pthread_mutex_unlock(&travaRetomada);
  return g;
}
static void estadoRetomada(int estado) {
  pthread_mutex_lock(&travaRetomada);
  retomadaInicialEstado = estado;
  pthread_mutex_unlock(&travaRetomada);
}

// Capacidade da TELA (Display.getHdrCapabilities), lida no onCreate: so o
// formato preferido entre resolucoes iguais depende dela (streams.c).
// -1 = o aparelho nao informou (lista vazia): desconhecido nao penaliza.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeTela(JNIEnv *env, jclass cls, jint hdr, jint dv) {
  (void)env; (void)cls;
  stream_definir_tela(hdr, dv);
  printf("[video] android tela hdr=%d dv=%d\n", (int)hdr, (int)dv);
  fflush(stdout);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioCap(JNIEnv *env, jclass cls,
    jint truehd, jint dts, jint dtshd, jint eac3, jint ac3) {
  (void)env; (void)cls;
  stream_definir_audio_capacidades(truehd,dts,dtshd,eac3,ac3);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeDecoder4k(JNIEnv *env, jclass cls,
                                                                                  jint hevc, jint avc, jint vp9, jint av1) {
  (void)env; (void)cls;
  stream_definir_decoder4k(hevc, avc, vp9, av1);
  printf("[tv] decoder 4K: hevc=%d avc=%d vp9=%d av1=%d\n", (int)hevc, (int)avc, (int)vp9, (int)av1);
  fflush(stdout);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeErroTexto(JNIEnv *env, jclass cls, jstring texto) {
  char t[512];
  (void)cls;
  deJString(env, texto, t, sizeof t);
  printf("[video] android erro: %s\n", t);
  fflush(stdout);
}

// #345: keep audio diagnostics in the uploaded app log, not only logcat.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioLog(JNIEnv *env, jclass cls, jstring texto) {
  char t[512];
  (void)cls;
  deJString(env, texto, t, sizeof t);
  printf("[video] android audio: %s\n", t);
  fflush(stdout);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeHdr(JNIEnv *env, jclass cls, jstring hdr, jint dv, jint atmos) {
  char h[24];
  (void)cls;
  deJString(env, hdr, h, sizeof h);
  // So literais: video_hdr() devolve o ponteiro cru ao fio do app.
  hdrAtual = !strcmp(h, "HDR10") ? "HDR10" : !strcmp(h, "HLG") ? "HLG" :
             !strcmp(h, "DolbyVision") ? "DolbyVision" : "none";
  dvAtual = dv != 0;
  atmosAtual = atmos != 0;
  printf("[video] android hdr=%s dv=%d atmos=%d\n", (const char *)hdrAtual, dvAtual, atmosAtual);
  fflush(stdout);
}

// F07: what the Kotlin player did with the seek cache in this open. Kotlin
// main thread; cacheboost locks. (The audio output state for the boost comes
// from F06's nativeAudioEstado, below: one detection for both features.)
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeCache(JNIEnv *env, jclass cls, jint estado, jint pedidoMb, jint limiteMb, jint usadoMb) {
  static int ultimo = -1;
  (void)env; (void)cls;
  cacheboost_cache_relato(estado, pedidoMb, limiteMb, usadoMb);
  if (estado != ultimo) {
    ultimo = estado;
    printf("[video] android cache: estado %d, pedido %d MB, limite %d MB\n", (int)estado, (int)pedidoMb, (int)limiteMb);
    fflush(stdout);
  }
}

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeStereoDownmix(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return ajustes_android_estereo();
}

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeTunneling(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return ajustes_tunneling();
}

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeBarrasPretas(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return barraspretas_ativo();
}

// #641: 1 = match the panel refresh rate to the video frame rate.
// Never for a trailer (2.0.9, owner 27/11/2026): the display switch (a black screen of 1-2 s on many TVs) is for a
// movie or an episode. A trailer is open and this player session has not opened a video of its own (player_tem_video).
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAfr(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  if (trailer_aberto() && !player_tem_video()) return 0;
  return ajustes_afr();
}

JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLimitedStatus(JNIEnv *env, jclass cls) {
  XtreamConta c;
  (void)env; (void)cls;
  if (!xtream_conexoes_limitadas()) return 0;
  xtream_conta_ler(&c);
  return c.http == 403 || c.http == 458 || c.http == 509 ? c.http :
      c.valido && c.maxConexoes > 0 && c.conexoes >= c.maxConexoes ? 458 : 0;
}

enum { EV_PRONTO = 1, EV_TOCANDO = 2, EV_PAUSADO = 3, EV_FIM = 4, EV_ERRO = 5,
       EV_TAMANHO = 6, EV_BUFFER = 7, EV_PRIMEIRO_QUADRO = 8, EV_AUDIO_SEM_DECODER = 9,
       EV_SUPERFICIE_ESTAVEL = 10, EV_LIVE_RECOVERY = 11, EV_LIVE_SEGMENT = 12 };

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeErro(JNIEnv *env, jclass cls, jint geracao, jint cod, jint tipo) {
  char t[64];
  (void)env; (void)cls;
  if (geracao <= 0) return;
  snprintf(t, sizeof t, "%d player error:%d", (int)cod, (int)tipo);
  if (!erroPublicarSeAtual((unsigned)geracao, (int)cod, tipo == 2, t)) {
    printf("[video] android: erro obsoleto descartado gen=%d cod=%d (%d)\n",
           (int)geracao, (int)cod, (int)tipo);
    fflush(stdout);
    return;
  }
  farolprod_erro(FP_ANDROID, t, (int)cod, (int)tipo);
  printf("[video] android: erro do player %d (%d) gen=%d\n", (int)cod, (int)tipo, (int)geracao);
  fflush(stdout);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeEvento(JNIEnv *env, jclass cls, jint tipo, jint a, jint b) {
  (void)env; (void)cls;
  switch (tipo) {
    case EV_PRONTO:  if (!prontoLoad) marco("video: pronto (android)"); durMs = a; prontoLoad = 1; break;
    case EV_TOCANDO: tocando = 1; bufferando = 0; pausaVista = 0; if (!tocandoDesde) tocandoDesde = SDL_GetTicks() | 1; break;
    case EV_PAUSADO: tocando = 0; if (pausaPedida) pausaVista = 1; break;
    case EV_FIM:     terminou = 1; tocando = 0; break;
    // Sem `falhou` aqui: o video_bombear decide entre reconectar e desistir.
    case EV_ERRO:    { char t[64];
                     snprintf(t, sizeof t, "%d player error:%d", a, b);
                     if (erroPublicarLegado(a, b == 2 /* Media3 C.TRACK_TYPE_VIDEO */, t)) {
                       farolprod_erro(FP_ANDROID, t, a, b);
                       printf("[video] android: erro do player %d (%d)\n", a, b);
                     } } break;
    case EV_TAMANHO: largura = a; altura = b; break;
    case EV_BUFFER:
      if (a < 100) {
        pthread_mutex_lock(&travaStats);
        int antes = redeFit.sinal;
        if (!bufferando && prontoLoad && tocandoDesde && SDL_GetTicks() - acaoMs > 3000u)
          redefit_rebuffer(&redeFit, SDL_GetTicks());
        printf("[rede] buffering mbps=%.1f loading_s=%d/%d buffer_ms=%d declared_kbps=%d min_ms=%d max_ms=%d max_mb=%d rebuffers=%d\n",
               redeMbps, redeFit.cargaUlt, REDEFIT_JANELA_S,
               statsValido ? (int)(statsAndroid.bufferSeg * 1000.0) : -1,
               redeKbps, redeMinMs, redeMaxMs, redeMaxMb, redeFit.rebufs);
        if (redeFit.sinal && !antes)
          printf("[stream_fit] playback flagged reason=rebuffer rebuffers=%d declared_kbps=%d\n",
                 redeFit.rebufs, redeKbps);
        pthread_mutex_unlock(&travaStats);
        fflush(stdout);
      }
      if (a < 100 && !bufferando) {
        bufferando = 1; bufferDesde = SDL_GetTicks();
      }
      else if (a >= 100) bufferando = 0;
      break;
    case EV_PRIMEIRO_QUADRO: marco("video: primeiro quadro (android)"); primeiroQuadro = 1; break;
    case EV_SUPERFICIE_ESTAVEL: superficieEstavel = 1; break;
    case EV_AUDIO_SEM_DECODER: semDecoderAudio = 1;
                     farolprod_erro(FP_ANDROID, "audio no decoder", 0, 0); break;
    case EV_LIVE_SEGMENT:
      pthread_mutex_lock(&travaRetomada);
      if (ativo && (unsigned)b == sessao) liveSegmentoMs = a > 60000 ? 60000u : a > 0 ? (unsigned)a : 0u;
      pthread_mutex_unlock(&travaRetomada);
      break;
    case EV_LIVE_RECOVERY:
      pthread_mutex_lock(&travaRetomada);
      if (ativo && (unsigned)b == sessao) {
        unsigned prazo = a > 60000 ? 60000 : a > 0 ? (unsigned)a : 0;
        liveRecuperandoAte = prazo ? SDL_GetTicks() + prazo : 0;
        if (prazo && !liveRecuperandoAte) liveRecuperandoAte = 1;
      }
      pthread_mutex_unlock(&travaRetomada);
      break;
    default: break;
  }
  if (tipo != EV_BUFFER) { printf("[video] android evento %d (%d, %d)\n", tipo, a, b); fflush(stdout); }
}

// --- video.h (C -> Kotlin) -----------------------------------------------------
int  video_iniciar(void) {
  JNIEnv *env;
  if (!travaLeg) travaLeg = SDL_CreateMutex();
  // PGS (owner 25/11/2026): Media3 hands bitmap cues that nativeLegenda never
  // reads; the app decodes and draws them (imgsub), as on the .tpk and LG.
  mkvass_aceitar_imagem(1);
  env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  return env && garantirPonte(env);
}
int  video_iniciar_auto(void) { return video_iniciar(); }
int  video_registro_negado(void) { return 0; }

// Abre urlAtual no Kotlin. Serve a fonte nova e ao recarregar da reconexao.
static int abrirSessao(int inicioMs, int fracao) {
  unsigned preparado = preparoAdotar;
  preparoAdotar = 0;
  JNIEnv *env;
  superficieEstavel = 0; prontoLoad = primeiroQuadro = falhou = terminou = tocando = 0;
  velEnviada = 100;
  largura = altura = durMs = 0; bufferando = 1; bufferDesde = SDL_GetTicks();
  pthread_mutex_lock(&travaAmostraJ);
  posAmostraMs = 0; posAmostraEm = nv_ticks64();
  pthread_mutex_unlock(&travaAmostraJ);
  tocandoDesde = 0; semDecoderAudio = 0;
  pausaVista = 0;
  pausaPedida = juntos_precarregando();
  hdrAtual = "none"; dvAtual = atmosAtual = 0;
  pthread_mutex_lock(&travaStats); statsValido = 0;
  memset(&infoAndroid, 0, sizeof infoAndroid);
  redeMbps = -1; redeMinMs = redeMaxMs = redeMaxMb = -1;
  memset(&redeFit, 0, sizeof redeFit); redeKbps = playerSessao ? fonteKbpsSessao : 0;
  pthread_mutex_unlock(&travaStats);
  nAudio = nLeg = 0; audioAtual = 0; legAtual = -1; legAte = 0;
  nNovasA = nNovasL = 0;
  temEnv = 0;   // a SurfaceView nova ainda nao recebeu janela nenhuma
  if (!travaLeg) travaLeg = SDL_CreateMutex();
  unsigned geracao = novaRetomada(-1, 1, NULL);
  env = ambiente();
  if (!env) { falhou = 1; printf("[video] android: NvPlayer indisponivel\n"); fflush(stdout); return 0; }
  // F07: the cache limit is sticky in Kotlin (read at each open), so it only
  // crosses JNI when it changes. Posted before the open on the same main
  // thread queue, it is in place when the open runs.
  // #338: buffer MiB (0 = Auto), sticky in Kotlin like the cache limit.
  if(mNormalizar)(*env)->CallStaticVoidMethod(env,gCls,mNormalizar,(jint)ajustes_audio_normalizar());
  if (mBuffer && bufferPreset != bufferEnviado) {
    (*env)->CallStaticVoidMethod(env, gCls, mBuffer, (jint)bufferPreset);
    fimChamada(env);
    bufferEnviado = bufferPreset;
  }
  if (mKbps && redeKbps != kbpsEnviado) {
    (*env)->CallStaticVoidMethod(env, gCls, mKbps, (jint)redeKbps);
    fimChamada(env);
    kbpsEnviado = redeKbps;
  }
  if (mCache && cacheSessao != cacheEnviado) {
    (*env)->CallStaticVoidMethod(env, gCls, mCache, (jint)cacheSessao);
    fimChamada(env);
    cacheEnviado = cacheSessao;
  }
  if (mTitulo && strcmp(tituloSessao, tituloEnviado)) {
    jstring t = paraJString(env, tituloSessao);
    if (t) {
      (*env)->CallStaticVoidMethod(env, gCls, mTitulo, t);
      (*env)->DeleteLocalRef(env, t);
      fimChamada(env);
      snprintf(tituloEnviado, sizeof tituloEnviado, "%s", tituloSessao);
    }
  }
  {
    // TorBox burn-in (tbqueima.h): the player reads TorBox's playlist (its
    // token is in the URL, no add-on headers); urlAtual stays the original.
    const char *tbu = tbq_url_player();
    jstring u = paraJString(env, tbu ? tbu : nv_media_url(urlAtual));
    jstring c = u && !(*env)->ExceptionCheck(env) ? paraJString(env, tbu ? "" : cabecalhos) : NULL;
    if (!u || !c) {
      if (u) (*env)->DeleteLocalRef(env, u);
      if (c) (*env)->DeleteLocalRef(env, c);
      fimChamada(env);
      if (preparado) video_precarregar_cancelar(preparado);
      falhou = 1; return 0;
    }
    // abrirPosicao also when starting at 0: it is how the Kotlin side learns
    // this session's generation (StreamFit passive telemetry). At 0 the
    // resume state stays -1, exactly as the plain abrir path left it.
    // New shells receive initial pause atomically with the URL. Older shells
    // retain the existing queued pause fallback from player.c.
    if (pausaPedida && mAbrirPausada) {
      jstring a = paraJString(env, ling_audio_preferido());
      if (!a) {
        (*env)->DeleteLocalRef(env, u); (*env)->DeleteLocalRef(env, c);
        fimChamada(env);
        if (preparado) video_precarregar_cancelar(preparado);
        falhou = 1; return 0;
      }
      if (inicioMs > 0 || fracao > 0) estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirPausada, u, c,
          (jint)inicioMs, (jint)fracao, (jint)geracao, (jint)preparado, a);
      (*env)->DeleteLocalRef(env, a);
    } else if (preparado && mAbrirPreparada) {
      jstring a = paraJString(env, ling_audio_preferido());
      if (!a) {
        (*env)->DeleteLocalRef(env, u); (*env)->DeleteLocalRef(env, c);
        fimChamada(env);
        video_precarregar_cancelar(preparado);
        falhou = 1; return 0;
      }
      if (inicioMs > 0 || fracao > 0) estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirPreparada, u, c,
          (jint)inicioMs, (jint)fracao, (jint)geracao, (jint)preparado, a);
      (*env)->DeleteLocalRef(env, a);
      if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        estadoRetomada(-1);
        (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
      }
    } else if (inicioMs <= 0 && fracao > 0 && mAbrirRetomada) {
      estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirRetomada, u, c, (jint)0, (jint)fracao, (jint)geracao);
      if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        estadoRetomada(-1);
        printf("[video] retomada: abrirRetomada recusado, abre do inicio e o player busca depois\n");
        fflush(stdout);
        (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
      }
    } else if (mAbrirPosicao) {
      if (fracao > 0 && inicioMs <= 0) {
        printf("[video] retomada: casca sem abrirRetomada, o player busca depois do pronto\n");
        fflush(stdout);
      }
      if (inicioMs > 0) estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirPosicao, u, c, (jint)inicioMs, (jint)geracao);
      if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        estadoRetomada(-1);
        (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
      }
    } else (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
    (*env)->DeleteLocalRef(env, u);
    (*env)->DeleteLocalRef(env, c);
  }
  int chamadaFalhou = (*env)->ExceptionCheck(env);
  fimChamada(env);
  if (chamadaFalhou) { falhou = 1; return 0; }
  // Every Kotlin open starts at 100%: a player session re-applies its volume
  // (source change, reconnection) after the open in the same queue.
  ganhoEnviado = CB_VOL_NORMAL;
  // Numero medido na TV TCL de 2,4 GB: 217 MB de textura + 96 MB de buffer +
  // paralelo/preparo levaram o app a ~575 MB de PSS e o lmkd matou. So o
  // player em tela cheia esconde a arte da home; trailers (home/detalhe) nao.
  // Ligado so depois de abrir: falha no meio nao deixa o teto preso.
  tex_pressao_reproducao(playerSessao);
  if (playerSessao && cacheboost_volume() != CB_VOL_NORMAL) cacheboost_backend_ganho(cacheboost_volume());
  return 1;
}

int video_tocar_retomada(const char *u, double segundos, double pct) {
  static int limitedEnviado;
  int limited = xtream_url_limitada(u);
  if (mLimitedConnections && limited != limitedEnviado) {
    kInt(mLimitedConnections, limited); limitedEnviado = limited;
  }
  if (limited && !mLimitedConnections) return 0; // Older shells cannot enforce this policy.
  int inicioMs = isfinite(segundos) && segundos > 0.0 && segundos <= INT_MAX / 1000.0
    ? (int)(segundos * 1000.0) : 0;
  // Centesimos de ponto percentual; segundos exatos vencem (abrirPosicao).
  int fracao = !inicioMs && isfinite(pct) && pct > 0.0 && pct < 100.0
    ? (int)(pct * 100.0 + 0.5) : 0;
  tbq_tocar(); tbqSegura = -1;
  snprintf(urlAtual, sizeof urlAtual, "%s", u ? u : "");
#ifdef NV_ASS_LIBASS
  sondaZerar(urlAtual, limited);
#endif
  amostraZerar();
  nv_recon_zerar(&recon);
  reconPermitida = reconProxima; reconProxima = 0;
  // Canal ao vivo (player.c: !ehCanal()) ou Xtream limitado: sem leitura
  // lateral de capitulos, como no .tpk — conexao a mais no provedor de IPTV
  // pode derrubar a sessao, e canal nao tem capitulo para mostrar.
  if (limited || player_eh_canal()) capmkv_zerar(); else capmkv_iniciar(urlAtual);
  reconIniciou = 0;
  reconAudio = reconLeg = -1; reconFaixasPend = 0; reconBuscarMs = -1; reconPausado = 0;
  recarregarPausa = -1;
  playerSessao = cacheArmado >= 0;
  // Saved-link resume intentionally has no sheet index. Use its URL-scoped
  // source metadata rather than treating that real source as unknown bitrate.
  // Pin this value for reconnects: a background source refresh can replace the
  // sheet list while the same playback session is still using this URL.
  const Stream *fonte = stream_fonte_reproducao(urlAtual, cabecalhos);
  fonteKbpsSessao = playerSessao ? stream_kbps(fonte) : 0;
  cacheSessao = cacheArmado > 0 ? cacheArmado : 0;
  cacheArmado = -1;
  snprintf(tituloSessao, sizeof tituloSessao, "%s", playerSessao ? tituloArmado : "");
  tituloArmado[0] = 0;
  return abrirSessao(inicioMs, fracao);
}
int video_tocar_posicao(const char *u, double segundos) { return video_tocar_retomada(u, segundos, 0.0); }

void cacheboost_backend_buffer(int mb) { bufferPreset = mb >= 0 && mb <= 256 ? mb : 0; }
void cacheboost_backend_cache(int mb) { cacheArmado = mb > 0 ? mb : 0; }
void cacheboost_backend_titulo(const char *id) { snprintf(tituloArmado, sizeof tituloArmado, "%s", id ? id : ""); }
void cacheboost_backend_descartar(void) { if (mDescartar) kSemArg(mDescartar); }
void cacheboost_backend_morno(int ligado) { if (mMorno) kInt(mMorno, ligado); }
int cacheboost_backend_quadro(int acao) {
  JNIEnv *env = ambiente(); int r = 0;
  if (env && mQuadro) { r = (*env)->CallStaticIntMethod(env, gCls, mQuadro, acao); fimChamada(env); }
  return r;
}
// The level lives in the Kotlin processor and is read per buffer; it needs no
// open session (like cache(mb), it is armed before video_tocar).
void modonoite_backend_nivel(int nivel) {
  static int enviado = -1;
  if (!mNoite || nivel == enviado) return;
  enviado = nivel;
  kInt(mNoite, nivel);
}
void cacheboost_backend_ganho(int pct) {
  if (pct < CB_VOL_MIN) pct = CB_VOL_MIN;
  if (pct > CB_VOL_MAX) pct = CB_VOL_MAX;
  if (!mGanho || !video_ativo() || pct == ganhoEnviado) return;
  ganhoEnviado = pct;
  kInt(mGanho, pct);
}
int video_tocar(const char *u) { return video_tocar_posicao(u, 0.0); }
// Trailerio: MP4 or HLS. NvPlayer.itemMidia picks HLS from the ".m3u8" that
// trailerio.c requires at the end of an HLS path; MP4 goes progressive.
int video_tocar_trailerio(const char *url, int hls) {
  video_definir_cabecalhos(NULL);
  video_definir_dv(0);
  video_definir_mp4(!hls);
  return video_tocar(url);
}

void video_definir_reconexao(int sim) { reconProxima = sim ? 1 : 0; }
int video_recarregar(void) {
  int alvo = posNativoMs, pausado = pausaPedida;
  if (!video_ativo() || !prontoLoad || !urlAtual[0] || falhou || terminou ||
      erroPendente() || video_reconectando() || recarregarPausa >= 0 ||
      alvo < 0 || !ambiente()) return 0;
  reconAudio = audioAtual; reconLeg = legAtual; reconFaixasPend = 1;
  reconBuscarMs = -1;
  recarregarPosMs = alvo;
  if (!abrirSessao(alvo, 0)) {
    recarregarPausa = -1;
    if (recon.tentativa) recon.esgotou = 1;
    return 0;
  }
  recarregarPausa = pausado;
  // As duas chamadas entram na mesma fila do Kotlin: a pausa pertence ao
  // player novo, antes do prepare completar, sem alterar o audio preferido.
  if (pausado) video_pausar(1);
  return 1;
}
int  video_reconectando(void) {
  return nv_recon_ativa(&recon) && (recon.pendente || !prontoLoad) ? recon.tentativa : 0;
}

// TorBox burn-in (tbqueima.h): the player reopens at `alvo` on TorBox's
// playlist (burned) or the original; `audio` = the file track to pick there.
void tbq_host_reabrir(double alvo, int audio) {
  int ms = isfinite(alvo) && alvo > 1.0 && alvo <= INT_MAX / 1000.0 ? (int)(alvo * 1000.0) : 0;
  int pausado = pausaPedida;   // abrirSessao clears it: the new player pauses again
  nv_recon_zerar(&recon);
  reconErroPend = 0; reconBuscarMs = -1; recarregarPausa = -1;
  reconAudio = audio; reconLeg = -1; reconFaixasPend = audio >= 0;
  // The file's text tracks are the app's while burned (faixas.c FX_TEXTO_OVERLAY).
  mkvass_aceitar_texto(tbq_ativo());
  tbqSegura = alvo > 0 ? alvo : 0;
  if (!ambiente() || !abrirSessao(ms, 0)) { tbqSegura = -1; reconErroCod = -1; reconErroPend = 1; return; }
  if (pausado) video_pausar(1);
}

#ifdef NV_ASS_LIBASS
typedef struct { char url[NV_MEDIA_URL_MAX]; unsigned geracao; } PedidoMkv;

static void guardarMkv(const MkvFaixa *fx, int n) {
  int i;
  pthread_mutex_lock(&travaFaixasMkv);
  memcpy(mkvFx, fx, (size_t)n * sizeof *fx);
  mkvN = n;
  faixasNovas = 1;
  pthread_mutex_unlock(&travaFaixasMkv);
  for (i = 0; i < n; i++)
    if (fx[i].tipo == 17)   // legenda (MKV_LEG de faixasmkv.c)
      printf("[mkv] faixa num=%d legenda codec=%s idioma=%s nome=%s forcada=%d\n", fx[i].numero, fx[i].codec,
             fx[i].idioma[0] ? fx[i].idioma : "-", fx[i].nome[0] ? fx[i].nome : "-", fx[i].forcado);
  fflush(stdout);
}

static void *fioMkv(void *arg) {
  PedidoMkv *p = arg;
  MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
  int n;
  rede_lateral(1);   // #385: leitura LATERAL ao video, como no .tpk
  n = fx ? mkv_faixas(p->url, fx, MKV_MAX_FAIXAS) : 0;
  if (p->geracao == mkvGeracao) {
    printf("[mkv] sonda pela rede: %d faixa(s)\n", n);
    fflush(stdout);
    if (n > 0) guardarMkv(fx, n);
    else mkvNaoMkv = 1;
    mkvEstado = 3;
  }
  free(fx); free(p);
  return NULL;
}

// Nova fonte: so VOD por http(s) que pode ser MKV. Ao vivo, HLS/DASH e .mp4
// nao tem TrackEntry; Xtream limitado nao recebe conexao lateral.
static void sondaZerar(const char *u, int limitada) {
  const char *b = u ? u : "";
  int pode = !limitada && (!strncmp(b, "http://", 7) || !strncmp(b, "https://", 8)) &&
             !strstr(b, ".m3u8") && !strstr(b, ".mpd") && !nv_url_e_mp4(b);
  mkvGeracao++;
  pthread_mutex_lock(&travaFaixasMkv);
  mkvN = 0; faixasNovas = 0;
  pthread_mutex_unlock(&travaFaixasMkv);
  mkvSondarJa = 0; mkvOlhou = 0;
  mkvNaoMkv = !pode;
  mkvEstado = pode ? 1 : 0;
}

// Como o sondaMkv do .tpk, sem a conversao: primeiro o trecho que a pre-busca
// do mkvass ja trouxe (sem rede); senao um Range proprio com o video andando
// (5 s), ou ja quando a folha de legendas pede.
static void sondaMkv(double pos) {
  Uint32 t = SDL_GetTicks();
  if (!ativo) return;
  if (mkvEstado == 1 && urlAtual[0] && t - mkvOlhou >= 500) {
    unsigned char *cab = NULL; long cabN = 0;
    mkvOlhou = t;
    if (liveProgressoValido) { mkvNaoMkv = 1; mkvEstado = 3; return; }
    if (mkvass_cabecalho(urlAtual, NULL, NULL) && mkvass_cabecalho(urlAtual, &cab, &cabN)) {
      MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
      int n = fx ? mkv_faixas_do_trecho(cab, cabN, fx, MKV_MAX_FAIXAS, NULL, 0, NULL) : 0;
      printf("[mkv] sonda pelo trecho da pre-busca (%ld bytes, sem rede): %d faixa(s)\n", cabN, n);
      fflush(stdout);
      if (n > 0) { guardarMkv(fx, n); mkvEstado = 3; }
      free(fx); free(cab);
    }
    if (mkvEstado == 1 && prontoLoad && (pos >= 5.0 || mkvSondarJa)) {
      PedidoMkv *p = malloc(sizeof *p);
      pthread_t fio;
      mkvEstado = 3;
      if (p) {
        snprintf(p->url, sizeof p->url, "%s", urlAtual);
        p->geracao = mkvGeracao;
        mkvEstado = 2;
        if (pthread_create(&fio, NULL, fioMkv, p) == 0) pthread_detach(fio);
        else { free(p); mkvEstado = 3; }
      }
    }
  }
  if (faixasNovas && mkvN > 0 && nLeg > 0) {
    int m;
    pthread_mutex_lock(&travaFaixasMkv);
    faixasNovas = 0;
    // So as legendas: o rotulo do audio (codec e canais do Format) ja e o do Media3.
    m = faixasmkv_aplicar(NULL, 0, faixaLeg, nLeg, mkvFx, mkvN);
    pthread_mutex_unlock(&travaFaixasMkv);
    { int i, ass = 0;
      for (i = 0; i < nLeg; i++) if (faixasmkv_overlay(faixaLeg[i].codec, 0) && faixaLeg[i].ordinalMkv >= 0) ass++;
      printf("[mkv] %d rotulo(s) de legenda vindos do cabecalho; %d ASS/SSA para o libass\n", m, ass); }
    fflush(stdout);
  }
}

// libass desenhando: o Kotlin le a posicao a cada 40 ms (escolher(3, 1)).
static void relogioRapido(void) {
  static int enviado = -1;
  static unsigned sessaoEnviada;
  int quer = ativo && prontoLoad && assrender_ativo();
  if (sessaoEnviada != sessao) { sessaoEnviada = sessao; enviado = -1; }   // a corrida do Kotlin e por sessao
  if (quer == enviado || !mEscolher) return;
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)3, (jint)quer);
    fimChamada(env);
  }
  enviado = quer;
  printf("[ass] relogio da legenda: %s\n", quer ? "40 ms (libass desenhando)" : "250 ms");
  fflush(stdout);
}
#endif

void video_bombear(void) {
  double pos = video_pos();
  int rate = video_taxa_efetiva();
  int eraRecarga = recarregarPausa >= 0;
  if (tbqSegura >= 0 && (!ativo || falhou || (prontoLoad && (tocando || posMs > 0)))) tbqSegura = -1;
  { TbqVista v;
    v.ativo = ativo && !falhou && !terminou; v.pronto = video_pronto(); v.tocando = tocando;
    v.permitido = reconPermitida; v.trailer = !playerSessao || liveProgressoValido;
    v.pos = pos; v.dur = video_duracao();
    tbq_bombear(&v); }
#ifdef NV_ASS_LIBASS
  sondaMkv(pos);
  relogioRapido();
#endif
  if (recarregarPausa >= 0) {
    if (falhou || terminou || !video_ativo()) recarregarPausa = -1;
    else if (prontoLoad && !erroPendente() && !recon.pendente) {
      // Cascas antigas podem recusar a posicao de abertura. Nesse caso a
      // mesma sessao recebe o seek, inclusive se a pessoa estava pausada.
      if (recarregarPosMs > 0 && video_retomada_inicial_estado() < 0)
        kInt(mBuscar, recarregarPosMs);
      if (recarregarPausa) video_pausar(1);
      recarregarPausa = -1;
    }
  }
  if (mVelocidade && video_ativo() && prontoLoad && velEnviada != rate) {
    velEnviada = rate;
    kInt(mVelocidade, velEnviada);
    // So "enviado": o setPlaybackSpeed nao recusa nada, e quem prova que andou
    // e o medidor do player (VelMedidor), pela posicao contra o relogio.
    vel_log(velEnviada, "enviado ao ExoPlayer");
  }
  if (prontoLoad && pos > 0.5) reconIniciou = 1;
  if (prontoLoad && reconBuscarMs < 0) nv_recon_progresso(&recon, pos);
  // O seek do recarregar sai com o player ja tocando.
  if (reconBuscarMs >= 0 && prontoLoad &&
      (video_retomada_inicial_estado() != 0 || tocando || reconPausado)) {
    if (video_retomada_inicial_estado() != 1) kInt(mBuscar, reconBuscarMs);
    printf("[video] reconexao: retomado em %ds\n", reconBuscarMs / 1000);
    fflush(stdout);
    reconBuscarMs = -1;
  }
  if (!falhou && (!prontoLoad || reconBuscarMs >= 0 || (!pausaPedida && bufferando)) &&
      nv_recon_expirou(&recon, SDL_GetTicks())) {
    if (erroPublicarAtual(2002, 0, "2002 player error: recovery timeout"))
      farolprod_erro(FP_ANDROID, "2002 player error: recovery timeout", 2002, 0);
  }
  // A silent VOD stall also needs recovery when Media3 never emits an error.
  if (!falhou && reconPermitida && reconIniciou && !pausaPedida && !nv_recon_ativa(&recon) &&
      bufferando && SDL_GetTicks() - bufferDesde >= NV_RECON_PRAZO_MS) {
    if (erroPublicarAtual(2002, 0, "2002 player error: stalled download"))
      farolprod_erro(FP_ANDROID, "2002 player error: stalled download", 2002, 0);
  }
  // An error (or stall) on TorBox's burned stream: back to the original (2.0.9).
  if (tbq_ativo()) { int cod; if (erroTomar(&cod, NULL, 0)) { nv_recon_zerar(&recon); (void)tbq_erro_player(cod); } }
  {
    int cod;
    char txt[64];
    if (erroTomar(&cod, txt, sizeof txt)) {
      int antes = recon.tentativa;
      int rede = erroDeRede(cod);
      // Uma recusa sincrona de reabertura na reconexao ativa ja consumiu o
      // prazo e deixou falhou=1 antes de publicar -1; uma falha terminal
      // encerra a reconexao (esgotou=1 ou tentativa=0) e bloqueia rede tardia.
      if ((!falhou || (nv_recon_ativa(&recon) && !recon.pendente)) &&
          !(xtream_url_limitada(urlAtual) && (cod == 403 || cod == 458 || cod == 509)) &&
          reconPermitida && urlAtual[0] && (reconIniciou || recon.tentativa) &&
          nv_recon_erro(&recon, rede, SDL_GetTicks(),
                        eraRecarga ? recarregarPosMs / 1000.0 : pos)) {
        if (!antes && !eraRecarga) {
          reconAudio = audioAtual; reconLeg = legAtual;
          reconPausado = pausaPedida;
        }
        if (recon.tentativa != antes) {
          farolprod_recon(FP_ANDROID, txt, cod, recon.tentativa,
                          nv_recon_espera_ms(recon.tentativa));
          printf("[video] conexao caiu (%d): tentativa %d/%d, espera %us\n",
                 cod, recon.tentativa, NV_RECON_MAX,
                 nv_recon_espera_ms(recon.tentativa) / 1000u);
          fflush(stdout);
        }
        falhou = 0;
        bufferando = 0;
      } else {
        if (recon.esgotou) { printf("[video] reconexao: desistiu depois de %d tentativas\n", NV_RECON_MAX); fflush(stdout); }
        if (recon.tentativa) recon.esgotou = 1;
        falhou = 1;
      }
    }
  }
  if (falhou) recarregarPausa = -1;
  if (nv_recon_vencida(&recon, SDL_GetTicks())) {
    printf("[video] reconectando: alvo %.0fs, tentativa %d\n", recon.alvo, recon.tentativa);
    fflush(stdout);
    reconFaixasPend = 1;
    reconBuscarMs = recarregarPausa < 0 && recon.alvo > 1.0 ? (int)(recon.alvo * 1000.0) : -1;
    if (!abrirSessao(recarregarPausa >= 0 ? recarregarPosMs :
                     (int)(recon.alvo * 1000.0), 0))
      erroPublicarAtual(-1, 0, NULL);
    else if (recarregarPausa > 0) video_pausar(1);
    else if (recarregarPausa < 0 && reconPausado) {
      // abrirSessao nasce tocando. Enfileirar pause logo depois da abertura
      // conserva o estado de um seek feito pausado; o seek de retomada acima
      // aceita prontoLoad mesmo sem EV_TOCANDO.
      pausaPedida = 1; pausaVista = 0;
      kInt(mPausar, 1);
    }
  }
}
void video_parar(void) {
  int estavaAtivo = 0;
  novaRetomada(-1, 0, &estavaAtivo);
  tbq_tocar(); tbqSegura = -1;
  capmkv_zerar();   // fio de capitulos em voo nao alimenta o proximo titulo
#ifdef NV_ASS_LIBASS
  sondaZerar("", 1);   // fio da sonda em voo ve a geracao mudada e descarta
#endif
  amostraZerar();
  nv_recon_zerar(&recon);
  reconFaixasPend = 0; reconBuscarMs = -1; reconPausado = 0;
  recarregarPausa = -1;
  if (estavaAtivo) {
    // Troca de episodio: o consumidor ja destacou o proximo buffer. Soltar
    // o decoder atual nao pode cancelar esse preparo nem o token da abertura.
    JNIEnv *env = ambiente();
    if (preparoAdotar && env && mPararMantendoPreparo)
      kInt(mPararMantendoPreparo, (int)preparoAdotar);
    else { preparoAdotar = 0; kSemArg(mParar); }
  }
  prontoLoad = primeiroQuadro = tocando = 0; superficieEstavel = 0;
  pausaPedida = pausaVista = 0;
  // A faixa e a fala embutidas eram desta sessao: o proximo titulo nao herda
  // a legenda ligada nem a fala em vigor (o "O que eu perdi?" anotaria).
  legAtual = -1;
  if (travaLeg) { SDL_LockMutex(travaLeg); legTexto[0] = 0; legAte = 0; SDL_UnlockMutex(travaLeg); }
  tex_pressao_reproducao(0);
}
void video_pausar(int p) {
  pausaVista = 0; pausaPedida = p ? 1 : 0;
  if (nv_recon_ativa(&recon)) reconPausado = pausaPedida;
  if (recarregarPausa >= 0) recarregarPausa = pausaPedida;
  kInt(mPausar, pausaPedida);
}
int video_pausa_confirmada(void) {
  return pausaPedida && pausaVista && !tocando && video_ativo() && prontoLoad && primeiroQuadro &&
         !falhou && !terminou && !video_reconectando();
}

void video_volume(int pct) { kInt(mVolume, pct); }
int video_mudo(void) {
  JNIEnv *env = ambiente();
  int r;
  if (!env || !mMudo) return -1;
  r = (*env)->CallStaticIntMethod(env, gCls, mMudo);
  if ((*env)->ExceptionCheck(env)) { fimChamada(env); return -1; }
  return r;
}
void video_buscar(double s) {
  posMs = (int)(s * 1000.0);   // a barra nao pode voltar enquanto o seek corre
  amostraZerar();              // a leitura antes do seek nao e de onde o player vai
  acaoMs = SDL_GetTicks();
  // A fala em vigor era da posicao de antes: nao vale no instante novo (o
  // Kotlin tambem descarta os cues adiados, NvPlayer.buscar).
  if (travaLeg) { SDL_LockMutex(travaLeg); legTexto[0] = 0; legAte = 0; SDL_UnlockMutex(travaLeg); }
  tbq_buscar(s);   // the subtitle clock on TorBox's burned stream
  kInt(mBuscar, posMs);
  terminou = 0;
}
// `encaixa` = 1: o quadro ENCAIXA no retangulo mantendo a proporcao (tarja),
// que e o que o plano de video da LG e o LetterBox da Samsung fazem com uma
// janela lisa — o nucleo conta com isso (trailer "Original", janela antes do
// videoInfo). 0: o retangulo e exato, ja calculado com a proporcao (recorte).
// ULTIMA JANELA ENTREGUE (dedupe). O nucleo manda o retangulo de novo quando
// dois modos de aspecto coincidem no mesmo filme — Ajustar largura e Original
// num 2.39:1, por exemplo — e a cada releitura do videoInfo; o log da TCL
// (11/10) mostrou "1920x1037" pedido duas vezes seguidas. O Kotlin nao faria
// nada com o repetido (layout identico) e o dvtrace enchia de "changed" sem
// mudanca. O reaplicar do trailer chama janelaKt DIRETO, fora do dedupe: ele
// existe justamente para reenviar. abrirSessao zera — a SurfaceView de cada
// abertura comeca sem janela nenhuma e precisa receber ate o retangulo igual.
static void janelaKt(int x, int y, int w, int h, int encaixa) {
  JNIEnv *env = ambiente();
  if (!env) return;   // sem JNI nao ha entrega: o dedupe so lembra do que chegou
  envX = x; envY = y; envW = w; envH = h; envEnc = encaixa; temEnv = 1;
  (*env)->CallStaticVoidMethod(env, gCls, mJanela, (jint)x, (jint)y, (jint)w, (jint)h, (jint)encaixa);
  fimChamada(env);
}
static void janelaSeMudou(int x, int y, int w, int h, int encaixa) {
  if (temEnv && x == envX && y == envY && w == envW && h == envH && encaixa == envEnc) return;
  janelaKt(x, y, w, h, encaixa);
}
int video_janela_pronta(void) {
  JNIEnv *env = ambiente();
  if (!env || !temEnv || !mJanelaPronta) return 0;
  int pronta = (*env)->CallStaticBooleanMethod(env, gCls, mJanelaPronta);
  fimChamada(env);
  return pronta;
}
void video_janela(int x, int y, int w, int h) { janelaSeMudou(x, y, w, h, 1); }

// RECORTE DE FONTE PELO RETANGULO DE DESTINO AMPLIADO. Mesma conta do ROI do
// .tpk (video_tpk.c, #178): desenhar o recorte (sx,sy,sw,sh) dentro de
// (dx,dy,dw,dh) e o MESMO que desenhar o quadro INTEIRO num retangulo maior,
// deslocado para o pedaco desejado cair sobre o destino:
//   escala = dw/sw, dh/sh;  W,H = quadro * escala;  X,Y = d - s * escala.
// Aqui o retangulo pode sair da tela e ter origem negativa: o Kotlin aplica por
// layout na SurfaceView e o pai recorta o excedente, sem a restricao do Tizen.
static int ultX, ultY, ultW, ultH, temUlt;
void video_janela_fonte(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  double qw = largura, qh = altura, ex, ey;
  int X, Y, W, H;

  // Sem as dimensoes do quadro nao ha recorte a calcular: janela lisa (encaixa).
  if (qw < 2.0 || qh < 2.0 || sw <= 0 || sh <= 0) { temUlt = 0; video_janela(dx, dy, dw, dh); return; }
  // Quadro INTEIRO num destino que o chamador ja calculou (Original encaixado,
  // Esticar, Encaixar altura): o destino e EXATO, nao se encaixa de novo —
  // senao Esticar virava Original.
  if (sx <= 0 && sy <= 0 && sw >= (int)qw && sh >= (int)qh) { temUlt = 0; janelaSeMudou(dx, dy, dw, dh, 0); return; }

  ex = (double)dw / (double)sw;
  ey = (double)dh / (double)sh;
  W  = (int)(qw * ex + 0.5);
  H  = (int)(qh * ey + 0.5);
  X  = (int)(dx - sx * ex + (dx - sx * ex < 0 ? -0.5 : 0.5));
  Y  = (int)(dy - sy * ey + (dy - sy * ey < 0 ? -0.5 : 0.5));

  // O chamador repete a mesma janela todo quadro (preview do guia, multiview):
  // logar so a mudanca — o logcat da TV afogava (~30 linhas/s) sem informacao.
  { static int lSx = -1, lSy, lSw, lSh, lX, lY, lW, lH;
    if (sx != lSx || sy != lSy || sw != lSw || sh != lSh || X != lX || Y != lY || W != lW || H != lH) {
      lSx = sx; lSy = sy; lSw = sw; lSh = sh; lX = X; lY = Y; lW = W; lH = H;
      printf("[video] android recorte %d,%d %dx%d de %.0fx%.0f -> janela %d,%d %dx%d\n",
             sx, sy, sw, sh, qw, qh, X, Y, W, H);
      fflush(stdout);
    } }
  ultX = X; ultY = Y; ultW = W; ultH = H; temUlt = 1;
  janelaSeMudou(X, Y, W, H, 0);
}
int  video_recorte_fonte(void) { return 1; }
void video_recorte_reaplicar(void) { if (temUlt) janelaKt(ultX, ultY, ultW, ultH, 0); }
// O Kotlin escala 1920x1080 de layout para a camada real; nada a fazer aqui.
void video_escala_definir(int sw, int sh) { (void)sw; (void)sh; }

const char *video_url_atual(void) { return urlAtual; }
double video_pos(void) {
  if (tbqSegura >= 0) return tbqSegura;   // a burn-in switch still landing
  // Reopening clears native position until READY; never publish zero as the
  // resume point to the source-renewal worker during that interval.
  return recon.tentativa && (!prontoLoad || reconBuscarMs >= 0 || recon.esgotou)
         ? recon.alvo : prontoLoad ? posMs / 1000.0 : 0;
}
double video_pos_amostra(Uint64 *t) {
  double p;
  pthread_mutex_lock(&travaAmostraJ);
  p = prontoLoad ? posAmostraMs / 1000.0 : 0;
  if (t) *t = posAmostraEm;
  pthread_mutex_unlock(&travaAmostraJ);
  return p;
}
double video_duracao(void) { return durMs / 1000.0; }
// Capitulos do MKV lidos por um fio lateral (capmkv.c, 203-capitulos).
double video_creditos(void) { return capmkv_creditos(video_duracao()); }
double video_creditos_nomeado(void) { return capmkv_creditos_nomeado(); }
double video_creditos_ultimo(double dur) { return capmkv_creditos_ultimo(dur); }
int video_live_progresso(double *pos, double *fim) {
  int valido;
  pthread_mutex_lock(&travaRetomada);
  valido = ativo && liveProgressoValido;
  if (valido) {
    *pos = livePosMs / 1000.0;
    *fim = liveBufferValido ? liveBufferFimMs / 1000.0 : 0.0;
  }
  pthread_mutex_unlock(&travaRetomada);
  return valido;
}
double video_buffer_fim(void) {
  double pos, fim;
  /* Live only: preserve the existing VOD/subtitle preparation policy. */
  return video_live_progresso(&pos, &fim) && fim > 0.0 ? fim : 0.0;
}
unsigned video_live_segmento_ms(void) {
  unsigned ms;
  pthread_mutex_lock(&travaRetomada);
  ms = ativo ? liveSegmentoMs : 0;
  pthread_mutex_unlock(&travaRetomada);
  return ms;
}
int video_recuperando_live(void) {
  int recuperando;
  pthread_mutex_lock(&travaRetomada);
  recuperando = ativo && liveRecuperandoAte && (Sint32)(liveRecuperandoAte - SDL_GetTicks()) > 0;
  pthread_mutex_unlock(&travaRetomada);
  return recuperando;
}
unsigned video_bufferando_ms(void) {
  // Esperando para reconectar: o watchdog (app.c) nao troca de fonte.
  if (nv_recon_ativa(&recon)) return 0;
  return bufferando ? SDL_GetTicks() - bufferDesde : 0;
}
void video_definir_dv(int dv) { (void)dv; }
void video_definir_cabecalhos(const char *c) { snprintf(cabecalhos, sizeof cabecalhos, "%s", c ? c : ""); }
const char *video_cabecalhos(void) { return cabecalhos; }
void video_definir_mp4(int m) { (void)m; }
int  video_tocando(void) { return tocando; }
// 1 SO COM IMAGEM: e o que abre o furo (player_com_video). Fonte sem quadro
// (so audio) cai no prazo de ANDROID_FURO_PRAZO_MS depois de tocar.
int  video_pronto(void) {
  Uint32 desde;
  if (!prontoLoad) return 0;
  if (primeiroQuadro) return 1;
  desde = tocandoDesde;
  return desde && tocando && SDL_GetTicks() - desde >= ANDROID_FURO_PRAZO_MS;
}
int  video_ativo(void) {
  int a;
  pthread_mutex_lock(&travaRetomada);
  a = ativo;
  pthread_mutex_unlock(&travaRetomada);
  return a;
}
int  video_superficie_estavel(void) { return superficieEstavel; }
int  video_quadro_visto(void) { return primeiroQuadro; }
int  video_falhou(void) { return falhou; }
int  video_audio_nao_suportado(void) { return semDecoderAudio; }
int  video_seek_desistiu(void) { return 0; }
int  video_terminou(void) { return terminou; }
// Foco de audio perdido = pausa (NvPlayer); nao ha "outro app com o video".
int  video_conflito_recurso(void) { return conflito; }
const char *video_erro_texto(void) {
  static _Thread_local char copia[64];
  if (!falhou) return "";
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  if (falhou && ativo && consErro.geracao && consErro.geracao == sessao)
    snprintf(copia, sizeof copia, "%s", consErro.txt);
  else
    copia[0] = 0;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return copia;
}
int video_erro_decoder_codigo(void) {
  int cod = 0;
  if (!falhou) return 0;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  if (falhou && ativo && consErro.geracao && consErro.geracao == sessao && consErro.isVideo)
    cod = consErro.cod;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return cod;
}
int video_erro_identificado(void) {
  int id = 0;
  if (!falhou) return 0;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  id = falhou && ativo && consErro.geracao && consErro.geracao == sessao && consErro.identificado;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return id;
}
// O Media3 nao da o sinal de decoder anunciado: valem os neutros do .tpk.
int  video_decoder_anunciou(void) { return 1; }

// While burned the menus are the file's tracks (tbqueima.h).
int  video_n_audio(void) { return tbq_ativo() ? tbq_n_audio() : nAudio; }
int  video_n_legenda(void) { return tbq_ativo() ? tbq_n_legenda() : nLeg; }
const VideoFaixa *video_audio(int i) { if (tbq_ativo()) return tbq_audio(i); return (i >= 0 && i < nAudio) ? &faixaAudio[i] : 0; }
const VideoFaixa *video_legenda(int i) { if (tbq_ativo()) return tbq_legenda(i); return (i >= 0 && i < nLeg) ? &faixaLeg[i] : 0; }
int  video_legenda_ordinal_mkv(int i) { const VideoFaixa *f = video_legenda(i); return f ? f->ordinalMkv : -1; }
#ifdef NV_ASS_LIBASS
// Como o .tpk: 2 quando a fonte nao e MKV; 0 enquanto procura ou com o
// cabecalho lido e ainda nao aplicado (proximo video_bombear).
int  video_mkv_sondado(void) {
  if (!urlAtual[0] || mkvNaoMkv) return 2;
  if (mkvEstado == 1 || mkvEstado == 2) return 0;
  if (faixasNovas && mkvN > 0 && nLeg > 0) return 0;
  return 1;
}
void video_sondar_mkv_agora(void) { if (mkvEstado == 1) mkvSondarJa = 1; }
// Match frame rate (NvPlayer.taxaPendente): Media3 never fills Format.frameRate
// for MKV, so the player asks for the video track's DefaultDuration that this
// probe read. >0 fps; 0 still probing; -1 none (not MKV, or no DefaultDuration).
// pedirJa (first frame seen): start the network probe now instead of at 5 s.
JNIEXPORT jfloat JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFpsContentor(JNIEnv *env, jclass cls, jboolean pedirJa) {
  double fps = 0;
  int i, video = 0;
  (void)env; (void)cls;
  if (!urlAtual[0] || mkvNaoMkv) return -1.0f;
  pthread_mutex_lock(&travaFaixasMkv);
  for (i = 0; i < mkvN; i++)
    if (mkvFx[i].tipo == 1) {
      video = 1;
      if (mkvFx[i].quadroNs > 0) fps = 1e9 / (double)mkvFx[i].quadroNs;
      break;
    }
  pthread_mutex_unlock(&travaFaixasMkv);
  if (fps > 1.0) return (jfloat)fps;
  if (video || mkvEstado == 0 || mkvEstado == 3) return -1.0f;
  if (pedirJa && mkvEstado == 1) mkvSondarJa = 1;
  return 0.0f;
}
#else
// "Nao ha sonda": sem libass (NV_ASS_LIBASS) a sonda de MKV nao serve a nada.
int  video_mkv_sondado(void) { return 2; }
JNIEXPORT jfloat JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFpsContentor(JNIEnv *env, jclass cls, jboolean pedirJa) {
  (void)env; (void)cls; (void)pedirJa;
  return -1.0f;
}
void video_sondar_mkv_agora(void) {}
#endif
// Ver video.h (relogio da legenda). Incerteza: a chamada JNI e sincrona.
int video_relogio_amostra(double *pos, double *carimbo, double *incerteza, unsigned *seq) {
  int ok;
  if (!ativo || !prontoLoad) return 0;
  pthread_mutex_lock(&travaAmostra);
  ok = amostra.valido;
  if (ok) { *pos = amostra.pos; *carimbo = amostra.carimbo; *incerteza = 0.002; *seq = amostra.seq; }
  pthread_mutex_unlock(&travaAmostra);
  return ok;
}
// Leituras para o "[ass] 10s tv" (assrender.c): quantas posicoes chegaram
// desde a ultima chamada. Nao ha consulta lenta nem leitura descartada aqui.
void video_ass_leituras(int *n, int *fora, long *somaMs, int *maxMs) {
  pthread_mutex_lock(&travaAmostra);
  *n = leituras.n; leituras.n = 0;
  pthread_mutex_unlock(&travaAmostra);
  *fora = 0; *somaMs = 0; *maxMs = 0;
}
int  video_audio_atual(void) { return tbq_ativo() ? tbq_audio_atual() : audioAtual; }
int  video_legenda_atual(void) { return tbq_ativo() ? -1 : legAtual; }
void video_escolher_audio(int i) {
  if (tbq_escolher_audio(i) || tbq_ativo()) return;   // burned: another TorBox stream
  if (i < 0 || i >= nAudio) return;
  audioAtual = i;
  acaoMs = SDL_GetTicks();   // the switch rebuffers: not a network stall
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)0, (jint)faixaAudio[i].numero);
    fimChamada(env);
  }
}
void video_escolher_legenda(int i) {
  // TorBox's burned stream has no subtitle tracks: nothing goes to the player.
  if (tbq_ativo()) { legAtual = -1; return; }
  if (i >= nLeg) return;
  legAtual = i;
  if (travaLeg) { SDL_LockMutex(travaLeg); legTexto[0] = 0; legAte = 0; SDL_UnlockMutex(travaLeg); }
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    // -1 desliga a legenda no Kotlin.
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)1, (jint)(i >= 0 ? faixaLeg[i].numero : -1));
    fimChamada(env);
  }
}
int  video_legenda_nativa(char *d, int t) {
  if (!d || t < 2) return 0;
  d[0] = 0;
  if (!video_ativo() || legAtual < 0 || !travaLeg) return 0;
  SDL_LockMutex(travaLeg);
  if (legTexto[0] && (Sint32)(legAte - SDL_GetTicks()) > 0) snprintf(d, (size_t)t, "%s", legTexto);
  SDL_UnlockMutex(travaLeg);
  return d[0] != 0;
}
void video_legenda_externa(const char *u) { (void)u; }
// O atraso do estilo vale para a embutida: o Kotlin guarda e adia os cues
// (so atraso positivo; adiantar um cue que ainda nao chegou nao da).
void video_legenda_estilo(const VideoLegendaEstilo *e) {
  static int ultAtraso = 0x7fffffff;
  if (!e || e->atrasoMs == ultAtraso) return;
  ultAtraso = e->atrasoMs;
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)2, (jint)e->atrasoMs);
    fimChamada(env);
  }
}
int  video_tem_atmos(void) { return atmosAtual; }
int  video_tem_dolby_vision(void) { return dvAtual; }
const char *video_hdr(void) { return (const char *)hdrAtual; }
int  video_largura(void) { return largura; }
int  video_altura(void) { return altura; }
int  video_pode_forcar_sdr(void) { return 0; }
int  video_velocidade_suportada(void) { return mVelocidade != NULL && !velRecusada; }
void video_velocidade(int c) { if (!velRecusada) velPedida = (c <= 0 || c > 400) ? 100 : c; }
int  video_velocidade_atual(void) { return velRecusada ? 100 : velPedida; }
void video_velocidade_recusada(void) { velRecusada = 1; velPedida = 100; }   // o bombear manda o 100
// The Android bridge decodes to PCM at non-normal speeds, restoring encoded
// output eligibility at 1x. VelMedidor still verifies the actual media clock.
int  video_velocidade_bloqueada(void) { return 0; }
void video_forcar_sdr(void) {}
void video_encerrar(void) { video_parar(); }
#endif
