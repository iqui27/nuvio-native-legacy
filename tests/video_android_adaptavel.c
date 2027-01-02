// O lado do player da qualidade adaptavel, no src/video_android.c real com a
// JNI falsa do teste de cache e um controlador de mentira: qual endereco abre,
// o relogio, as faixas e o que a troca preserva. O main do teste de cache roda
// antes, com a opcao compilada e a versao menor parada: nada muda.
#define NV_QUALIDADE_ADAPTAVEL 2
#define main cacheboost_regressao
#include "video_android_cacheboost.c"
// A ordem do audio (audioescolha.c) nao esta em prova: fica a faixa do player.
int audioesc_escolher(const AudioCand *c, int n, int *origem) { (void)c; (void)n; if (origem) *origem = 0; return -1; }
const char *audioesc_origem_nome(int origem) { (void)origem; return ""; }
#undef main

static int ativaTeste, corrTeste, errosMenor, voltou, voltouAudio, voltouLeg; static double buscou = -1;
static const QaHost *host; static QaVista vista;
void qa_ligar(const QaHost *h, int modo) { host = h; assert(modo == 2); }
void qa_abrir(const Stream *s, const char *u, const char *c) { (void)s; (void)u; (void)c; ativaTeste = corrTeste = 0; }
void qa_bombear(const QaVista *v) { vista = *v; }
int qa_ativa(void) { return ativaTeste; }
const char *qa_url_player(void) { return ativaTeste ? "https://entrega.invalid/m.m3u8" : NULL; }
int qa_kbps(void) { return 4500; }
int qa_correcao_ms(void) { return ativaTeste ? corrTeste : 0; }
static int recomeca;
int qa_buscou(double a) { buscou = a; if (recomeca) { corrTeste = 400000; host->abrir(500, a, 0, -1, -1); } return recomeca; }
void qa_reconectar(double a) { if (ativaTeste) buscou = a; }
int qa_erro_menor(int semNet) { errosMenor++; (void)semNet; ativaTeste = 0; return 1; }
void qa_voltar(int a, int l) { voltou++; voltouAudio = a; voltouLeg = l; }
int juntos_ativo(void) { return 0; }
unsigned player_precarregar_novo_token(void) { return 77; }
static int offline; int rede_saude_offline(void) { return offline; }
unsigned redesonda_respostas(void) { return 0; }

static char aUrl[300], aCab[200]; static int aMs, aToken, bMs, segurou = -1, pUrlOk, pMs, estadoPrep = 2;
static jmethodID JNICALL metodoQa(JNIEnv *e, jclass c, const char *n, const char *sig) {
  if (!strcmp(n, "segurarCarga")) { assert(!strcmp(sig, "(I)V")); return (jmethodID)(uintptr_t)31; }
  if (!strcmp(n, "buscar")) return (jmethodID)(uintptr_t)32;
  if (!strcmp(n, "abrirPreparada")) return (jmethodID)(uintptr_t)33;
  if (!strcmp(n, "prepararProximo")) return (jmethodID)(uintptr_t)34;
  if (!strcmp(n, "prepararEstado")) return (jmethodID)(uintptr_t)35;
  return metodo(e, c, n, sig);
}
static void JNICALL chamarQa(JNIEnv *e, jclass c, jmethodID m, ...) {
  va_list a; (void)e; (void)c; va_start(a, m);
  switch ((uintptr_t)m) {
    case 31: segurou = va_arg(a, jint); break;
    case 32: bMs = va_arg(a, jint); break;
    case 11: case 33:
      snprintf(aUrl, sizeof aUrl, "%s", (char *)va_arg(a, jstring)); snprintf(aCab, sizeof aCab, "%s", (char *)va_arg(a, jstring));
      aMs = va_arg(a, jint);
      if ((uintptr_t)m == 33) { (void)va_arg(a, jint); (void)va_arg(a, jint); aToken = va_arg(a, jint); } else aToken = 0;
      break;
    case 34: pUrlOk = !strcmp((char *)va_arg(a, jstring), "https://entrega.invalid/m.m3u8") && !*(char *)va_arg(a, jstring);
      pMs = va_arg(a, jint); break;
    default: break;
  }
  va_end(a);
}
static jint JNICALL inteiro(JNIEnv *e, jclass c, jmethodID m, ...) { (void)e; (void)c; return (uintptr_t)m == 35 ? estadoPrep : 0; }
#define N(f) Java_space_nuvio_nativelegacy_NvPlayer_native##f
static void pos(int ms) { N(Pos)(&env, NULL, ms, 0, JNI_FALSE, 0, (jint)sessao); }

int main(void) {
  cacheboost_regressao();
  jni.GetStaticMethodID = metodoQa; jni.CallStaticVoidMethod = chamarQa; jni.CallStaticIntMethod = inteiro;
  assert(resolverMetodosEm(&env, (jclass)(uintptr_t)3));
  Java_space_nuvio_nativelegacy_NvPlayer_nativePreparoRede(NULL, NULL, JNI_TRUE);
  cacheboost_sessao(); cacheboost_backend_cache(0);
  video_definir_cabecalhos("X-Fonte: sim");
  assert(video_tocar_posicao("https://origem.invalid/filme.mkv", 100));
  assert(!strcmp(aUrl, "https://origem.invalid/filme.mkv") && !strcmp(aCab, "X-Fonte: sim") && aMs == 100000);
  for (int i = 0; i < 2; i++) { novasA[i].numero = i; novasA[i].canais = 6; snprintf(novasA[i].idioma, 8, i ? "pt" : "en"); }
  nNovasA = 2; novasL[0].numero = 0; nNovasL = 1; N(FaixasFim)(&env, NULL, 0, -1);
  video_escolher_audio(1);
  N(Evento)(&env, NULL, EV_PRONTO, 600000, 0); N(Evento)(&env, NULL, EV_PRIMEIRO_QUADRO, 0, 0); N(Evento)(&env, NULL, EV_TOCANDO, 0, 0);
  pos(120000); video_bombear();
  assert(vista.permitido && vista.pronto && vista.tocando && vista.pos == 120.0 && vista.dur == 600.0);
  assert(vista.nAudio == 2 && vista.audio == 1 && vista.canais == 6 && vista.legenda == -1 && !vista.hdr && vista.internet == -1);

  // Aquecer: endereco da menor sem os cabecalhos da fonte, no ponto exato.
  host->segurar(1); assert(segurou == 1);
  for (int ms = 130000; ms < 130400; ms++) assert(host->preparar("https://entrega.invalid/m.m3u8", ms, 4500) && pUrlOk && pMs == ms);
  assert(host->estado() == 2);
  // Trocar: menu, duracao e posicao seguem os do arquivo.
  ativaTeste = 1; corrTeste = 700;
  host->abrir(130399, 131.099, 1, -1, -1);
  assert(!strcmp(aUrl, "https://entrega.invalid/m.m3u8") && !aCab[0] && aMs == 130399 && aToken == 77);
  assert(!strcmp(video_url_atual(), "https://origem.invalid/filme.mkv"));
  assert(video_n_audio() == 2 && video_audio_atual() == 1 && video_n_legenda() == 1 && video_duracao() == 600.0);
  assert(video_pos() == 131.099);                          // reabrindo: nunca zero
  nNovasA = 1; nNovasL = 0; N(FaixasFim)(&env, NULL, 0, -1);
  N(Evento)(&env, NULL, EV_PRONTO, 598000, 0); N(Evento)(&env, NULL, EV_PRIMEIRO_QUADRO, 0, 0); N(Evento)(&env, NULL, EV_TOCANDO, 0, 0);
  pos(130399); video_bombear();
  assert(video_n_audio() == 2 && video_audio_atual() == 1 && video_duracao() == 600.0 && video_pos() == 131.099);
  // Buscar: pedido no tempo do arquivo, entregue no do player.
  video_buscar(300.0); assert(bMs == 299300 && buscou == 300.0 && video_pos() == 300.0);
  // A conversao recomecou no alvo: o player ja abriu ali, sem outra busca.
  recomeca = 1; video_buscar(400.5); recomeca = 0;
  assert(bMs == 299300 && aMs == 500 && !aToken && video_pos() == 400.5 && video_duracao() == 600.0 && video_audio_atual() == 1);
  N(Evento)(&env, NULL, EV_PRONTO, 200000, 0); N(Evento)(&env, NULL, EV_PRIMEIRO_QUADRO, 0, 0); N(Evento)(&env, NULL, EV_TOCANDO, 0, 0);
  pos(1500); video_bombear(); assert(video_pos() == 401.5 && video_duracao() == 600.0);
  corrTeste = 700;
  // Outro audio ou legenda embutida so existem no original.
  video_escolher_audio(1); assert(!voltou);
  video_escolher_audio(0); assert(voltou == 1 && voltouAudio == 0 && voltouLeg == -1);
  video_escolher_legenda(-1); assert(voltou == 1); video_escolher_legenda(0); assert(voltou == 2 && voltouAudio == 1 && voltouLeg == 0);
  // Reconexao na menor: mesmo endereco, no tempo do player.
  assert(abrirSessao(310000, 0) && !strcmp(aUrl, "https://entrega.invalid/m.m3u8") && aMs == 309300 && buscou == 310.0);
  // Erro dela: o controlador decide antes da reconexao.
  erroPublicarAtual(2001, 0, "2001 x"); video_bombear(); assert(errosMenor == 1 && !video_falhou() && !recon.tentativa);
  // De volta: endereco, cabecalhos e a faixa que a pessoa tinha.
  host->abrir(320000, 320, 0, -1, -1);
  assert(!strcmp(aUrl, "https://origem.invalid/filme.mkv") && !strcmp(aCab, "X-Fonte: sim") && aMs == 320000 && !aToken);
  nNovasA = 2; nNovasL = 1; N(FaixasFim)(&env, NULL, 0, -1);
  assert(video_audio_atual() == 1 && video_legenda_atual() == -1);
  video_parar(); assert(!video_ativo());
  puts("video_android_adaptavel: ok");
  return 0;
}
