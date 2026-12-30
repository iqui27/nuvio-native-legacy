/* Só o adaptador C. JNI não roda e os metadados são os do MKV sintético.
 * Os argumentos textuais desta mídia são curtos e ASCII, sem conversão. */
#include "audioinfo.h"
#include "video_faixa_rotulo.h"
#define JNIEXPORT
#define JNICALL
#define MAX_FAIXAS N
typedef int jint;
typedef void JNIEnv;
typedef void *jclass;
typedef const char *jstring;
static VideoFaixa novasA[N], novasL[N];
static int nNovasA, nNovasL;

static void deJString(JNIEnv *env, jstring s, char *dst, size_t limite) {
  (void)env;
  assert(s && limite);
  size_t i = 0;
  for (; s[i] && i + 5 < limite; ++i) {
    assert((unsigned char)s[i] < 128);
    dst[i] = s[i];
  }
  dst[i] = 0;
}
#include "nativeFaixa.inc"

static void projetarAndroid(const MkvFaixa *itens, int n) {
  nNovasA = nNovasL = 0;
  for (int i = 0; i < n; i++) {
    const MkvFaixa *m = &itens[i];
    if (m->tipo != 2 && m->tipo != 17) continue;
    int sub = m->tipo == 17;
    int flags = !!m->forcado | ((!!m->sdh) << 1);
    Java_space_nuvio_nativelegacy_NvPlayer_nativeFaixa(NULL, NULL, sub, sub ? nNovasL : nNovasA,
        m->idioma, flags, m->nome, sub ? "application/x-subrip" : "audio/ac3", m->canais, m->numero);
  }
  assert(nNovasA == quantSomBancada && nNovasL == N);
  memcpy(som, novasA, nNovasA * sizeof *som);
  memcpy(leg, novasL, sizeof novasL);
}
