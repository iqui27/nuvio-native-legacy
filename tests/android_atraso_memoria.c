// Backend real com a JNI da bancada de cache. Cada chamada roda em processo novo.
#define main cacheboost_main
#include "video_android_cacheboost.c"
#undef main
#include "perfis.h"
#include "../src/atrasoaudio.inc"

static int perfilTeste = 1;
int perfis_ativo(void) { return perfilTeste; }

char *dados_ler_bytes_ate(const char *nome, size_t max, size_t *tam, DadosLerEstado *estado) {
  assert(!tam && max == ATRASOS_BYTES);
  FILE *f = fopen(nome, "r");
  *estado = f ? DADOS_LER_OK : DADOS_LER_AUSENTE;
  if (!f) return NULL;
  char *buf = calloc(4096, 1);
  assert(buf && fread(buf, 1, 4095, f) < 4095);
  fclose(f);
  return buf;
}

int dados_gravar(const char *nome, const char *buf) {
  FILE *f = fopen(nome, "w");
  assert(f && fputs(buf, f) >= 0);
  return fclose(f) == 0;
}

static void escolher(int indice, int esperado) {
  registro[0] = 0;
  video_escolher_audio(indice);
  assert(!strcmp(registro, indice ? "E0:7;" : "E0:3;"));
  atrasoSincronizar("tt123");
  assert(audioQuadro() == esperado);
}

static void ajustar(int ms) {
  video_audio_atraso_definir(ms);
  atrasoGuardar("tt123", ms);
  assert(audioQuadro() == ms);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  jni.NewGlobalRef = global;
  jni.GetStaticMethodID = metodo;
  jni.ExceptionCheck = temExcecao;
  jni.ExceptionClear = limparExcecao;
  jni.CallStaticVoidMethod = chamar;
  Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar(&env, (jclass)(uintptr_t)3);
  playerSessao = 1;
  audioSessao(1);
  audioPcm(1);
  nAudio = 2;
  faixaAudio[0].numero = 3;
  faixaAudio[1].numero = 7;
  atrasoReiniciar(0);
  if (!strcmp(argv[1], "gravar")) {
    escolher(0, 0);
    ajustar(200);
    escolher(1, 0);
    ajustar(-150);
    audioext_tocando_definir(1);
    listaDoador = 1;
    publicarFaixaAtraso();
    atrasoSincronizar("tt123");
    assert(audioQuadro() == 0);
    ajustar(100);
    audioSessao(1);
    atrasoReiniciar(1);
    assert(!audioQuadro());
    audioPcm(1);
    atrasoSincronizar("tt123");
    assert(audioQuadro() == 100);
    // A lista própria chega tarde, enquanto o doador ainda toca.
    listaDoador = 0;
    publicarFaixaAtraso();
    atrasoSincronizar("tt123");
    int depois = audioQuadro();

    // Na próxima abertura a faixa própria chega antes do doador.
    audioext_tocando_definir(0);
    audioSessao(1);
    atrasoReiniciar(1);
    audioPcm(1);
    escolher(1, -150);
    audioext_tocando_definir(1);
    listaDoador = 1;
    publicarFaixaAtraso();
    atrasoSincronizar("tt123");
    int antes = audioQuadro();
    fprintf(stderr, "Faixa própria antes/depois do doador: %d/%d ms (esperado 100/100)\n", antes, depois);
    assert(antes == 100 && depois == 100);
    audioext_tocando_definir(0);
    listaDoador = 0;
    escolher(1, -150);
    perfilTeste = 2;
    escolher(1, 0);
    ajustar(5000);
  } else {
    escolher(0, 200);
    Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaModo(&env, NULL, 1, JNI_FALSE, JNI_FALSE, JNI_FALSE);
    escolher(1, 0);
    audioPcm(1);
    atrasoSincronizar("tt123");
    assert(audioQuadro() == -150);
    ajustar(0);
    atrasoReiniciar(0);
    escolher(1, 0);
    escolher(0, 200);
    atrasoSincronizar("tt456");
    assert(audioQuadro() == 0);
    strcpy(faixaAudio[0].idioma, "it");
    escolher(0, 0);
    perfilTeste = 2;
    escolher(1, 5000);
    atrasoReiniciar(0);
    atrasoSincronizar("");
    assert(audioQuadro() == 0);
  }
  puts("android_atraso_memoria PASS");
}
