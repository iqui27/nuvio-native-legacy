// Ponte do alvo .tpk da Samsung. Ver o porque em tpk.h.
//
// O mesmo protocolo serve aos dois hosts: no Tizen 6+ quem chama
// nv_tpk_quadro e o render do GLWindow (NUI); no 4/5 e o OnUpdate da
// TVGLApplication da Samsung (Tizen.NET.TV), o molde do JuvoPlayer.OpenGL.
// Nos dois o contexto esta corrente quando a chamada chega, e quem troca os
// buffers e o framework, depois que ela volta.
//
// Dois fios dividem UM contexto EGL, o do GLWindow do host .NET:
//   - o fio de desenho do NUI chama nv_tpk_quadro() com o contexto corrente,
//     solta o contexto, passa a vez ao app e espera ele devolver;
//   - o fio do app roda o main() de sempre; quando o laco chega no
//     SDL_GL_SwapWindow (tpk_gl_trocar) ele solta o contexto e devolve a vez.
// Quem troca os buffers e o GLWindow, depois que nv_tpk_quadro retorna. Um
// contexto EGL so pode estar corrente num fio por vez; a vez (`vez`) garante
// isso sem que nenhum dos lados precise saber o que o outro faz.
#ifdef NV_TPK
#include "tpkdesp.h"
#include "tpkteclas.h"
#include "layout.h"
#include <SDL2/SDL.h>
#include "tpk_egl.h"
#include <GLES2/gl2.h>
#include <time.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <locale.h>
#include "video.h"
#include "logrede.h"   // nv_tpk_log_net: logrede_limpar
#include "player.h"
#include "app.h"
#include "cdnlink.h"
#include "streams.h"
#include "tbburn.h"
#include "tbqueima.h"
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char **argv);

// Shared startup trace: persist native steps for every TPK host.
// ---------------------------------------------------------------- RASTRO
// Ver tpk.h. Caminho definido em nv_tpk_iniciar (data/tpk-etapas.txt); o host
// .NET escreve no mesmo arquivo com O_APPEND, e cada linha e UM write, entao
// as duas fontes nao se misturam. Sem stdio: se o processo morrer logo depois,
// a linha ja esta no disco. Tambem vai para o nuvio.log (printf), que e o que
// o envio automatico sobe quando o login funcionar.
static char etapasArq[600], etapasAnt[600];
void nv_tpk40_etapa(const char *linha) {
  char buf[700];
  int fd, n;
  if (!etapasArq[0] || !linha) return;
  n = snprintf(buf, sizeof buf, "native %s\n", linha);
  if (n <= 0) return;
  if ((size_t)n >= sizeof buf) n = (int)sizeof buf - 1;
  fd = open(etapasArq, O_WRONLY | O_CREAT | O_APPEND, 0644);
  if (fd >= 0) { (void)!write(fd, buf, (size_t)n); close(fd); }
  printf("[etapa] %s", buf);
  fflush(stdout);
}
// O rastro do arranque ANTERIOR (renomeado pelo host) entra no nuvio.log desta
// execucao, para subir com o envio automatico. Chamado do fio do app depois
// que o main() ja redirecionou o stdout para o log.
static void etapasAnteriorParaLog(void) {
  static int feito;
  FILE *f;
  char l[400];
  if (feito || !etapasAnt[0]) return;
  feito = 1;
  f = fopen(etapasAnt, "r");
  if (!f) return;
  while (fgets(l, sizeof l, f)) printf("[etapa-anterior] %s", l);
  fclose(f);
  fflush(stdout);
}

static char erro[512];
TpkEgl tpkEgl;
int tpk_egl_carregar(void) {
  static const char *const nomes[] = { "libEGL.so.1", "libEGL.so", "libEGL.so.1.4", NULL };
  void *h = NULL;
  int i;
  for (i = 0; nomes[i] && !h; i++) h = dlopen(nomes[i], RTLD_NOW | RTLD_GLOBAL);
  if (!h) { snprintf(erro, sizeof erro, "libEGL not found: %s", dlerror()); return -1; }
#define PEGA(c, n) *(void **)&tpkEgl.c = dlsym(h, n)
  PEGA(GetCurrentDisplay, "eglGetCurrentDisplay"); PEGA(GetCurrentSurface, "eglGetCurrentSurface");
  PEGA(GetCurrentContext, "eglGetCurrentContext"); PEGA(GetError, "eglGetError");
  PEGA(QueryContext, "eglQueryContext"); PEGA(QuerySurface, "eglQuerySurface");
  PEGA(ChooseConfig, "eglChooseConfig");
  PEGA(GetConfigAttrib, "eglGetConfigAttrib"); PEGA(GetDisplay, "eglGetDisplay");
  PEGA(Initialize, "eglInitialize"); PEGA(BindAPI, "eglBindAPI");
  PEGA(CreateWindowSurface, "eglCreateWindowSurface"); PEGA(CreateContext, "eglCreateContext");
  PEGA(SwapInterval, "eglSwapInterval"); PEGA(SwapBuffers, "eglSwapBuffers");
  PEGA(MakeCurrent, "eglMakeCurrent"); PEGA(GetProcAddress, "eglGetProcAddress");
#undef PEGA
  // These calls are unconditional in the context handoff and GL diagnostics.
#define REQUIRED(c, n) if (!tpkEgl.c) { snprintf(erro, sizeof erro, "libEGL missing %s", n); return -1; }
  REQUIRED(GetCurrentDisplay, "eglGetCurrentDisplay");
  REQUIRED(GetCurrentSurface, "eglGetCurrentSurface");
  REQUIRED(GetCurrentContext, "eglGetCurrentContext");
  REQUIRED(MakeCurrent, "eglMakeCurrent");
  REQUIRED(GetError, "eglGetError");
  REQUIRED(QueryContext, "eglQueryContext");
  REQUIRED(ChooseConfig, "eglChooseConfig");
  REQUIRED(GetConfigAttrib, "eglGetConfigAttrib");
#undef REQUIRED
  erro[0] = 0;
  return 0;
}

// A VEZ. Quem tem a vez pode ter o contexto corrente; o outro nao toca em GL.
//   vez == VEZ_NUI: o fio do framework (render do GLWindow, ou o OnUpdate da
//                   TVGLApplication) segura o contexto;
//   vez == VEZ_APP: o fio do app esta desenhando um quadro.
// `pendente` = o app entregou um quadro que ainda nao foi trocado na tela.
// `appEsperando` = o app esta parado em tpk_gl_criar/tpk_gl_trocar esperando
// a vez; so entao vale a pena entregar o contexto.
enum { VEZ_NUI = 0, VEZ_APP = 1 };
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  mudou = PTHREAD_COND_INITIALIZER;
static int vez = VEZ_NUI, iniciado, terminou, pendente, appEsperando, nuiCorrente = 1;
static EGLDisplay dpy = EGL_NO_DISPLAY;
static EGLSurface sup = EGL_NO_SURFACE;
static EGLContext ctx = EGL_NO_CONTEXT;
static int telaW = 1920, telaH = 1080;
static int medirSuperficie;
static int saidaPedida;
void tpk_pedir_saida(int w, int h) {
  // Menor que 1080 (o "720p leve") e pedido ao host tambem; sem suporte o
  // host devolve 1920 e o codigo interno em 720 cobre a diferenca.
  __atomic_store_n(&saidaPedida, w >= 3840 && h >= 2160 ? 3840 :
                                  w <= 1280 && h <= 720 ? 1280 : 1920,
                   __ATOMIC_RELEASE);
}
// Read by the host before constructing GLWindow; zero means startup is pending.
__attribute__((visibility("default")))
int nv_tpk_saida_pedida(void) { return __atomic_load_n(&saidaPedida, __ATOMIC_ACQUIRE); }
static char dirArte[512];
// Configuracao do host (nv_tpk_config): quanto o framework espera o app num
// quadro (ms; <0 = ate ele terminar) e se desliga o vsync do eglSwapBuffers.
static int esperaMs = 50, swapZero;
static unsigned nQuadros, nPulados;
static int contextoFalhou; // Render-thread only; do not poll the app thread's error buffer.

// Fio do app: devolve a vez ao framework e espera ela voltar.
// #799: fila FIFO de avisos de ciclo (pausa, pouca memoria, retomada) em ordem
// de chegada. Uma mascara de bits deduplicava e reordenava: retomada seguida
// de nova pausa era entregue invertida, e pausa→retomada→pausa→retomada virava
// um ciclo so. Teto de 16: sobra para qualquer rajada real; se estourar, a
// retomada mais recente ainda entra (nunca perde foreground).
#define CICLO_FILA 16
static Uint32 cicloFila[CICLO_FILA];
static int cicloIni, cicloN;
static unsigned cicloPendente; // 1 enquanto ha itens na fila (guarda do while)
static void cicloEmpurrar(Uint32 tipo) {
  if (cicloN < CICLO_FILA) {
    cicloFila[(cicloIni + cicloN) % CICLO_FILA] = tipo;
    cicloN++;
  } else if (tipo == SDL_APP_DIDENTERFOREGROUND) {
    // Fila cheia: descarta o mais antigo, nunca a retomada nova.
    cicloIni = (cicloIni + 1) % CICLO_FILA;
    cicloFila[(cicloIni + cicloN - 1) % CICLO_FILA] = tipo;
  }
  cicloPendente = cicloN > 0;
}
static int cicloTirar(Uint32 *tipo) {
  if (!cicloN) { cicloPendente = 0; return 0; }
  *tipo = cicloFila[cicloIni];
  cicloIni = (cicloIni + 1) % CICLO_FILA;
  cicloN--;
  cicloPendente = cicloN > 0;
  return 1;
}
// #754: 2o arranque EGL pode medir tela errada. F59: 1 = remede e consome na
// primeira releitura valida (retomada, remedida do arranque, bind recusado);
// 2 = armado pela pausa — um quadro valido AINDA na pausa, com a superficie
// antiga corrente, nao pode consumir a flag antes de o host recriar a janela:
// so limpa quando o handle troca ou depois que nv_tpk_retomou rearma em 1.
// F62: a consulta EGL roda solta da trava. Um arme novo (pausa, retomada,
// adocao do arranque, rearme por bind recusado) incrementa a geracao e
// invalida a medida que um quadro em voo capturou antes dele: o quadro so
// consome a flag e publica o cache se a geracao nao mudou — comparacao e
// consumo na mesma secao critica.
static int revalidarSuperficie;
// Tracks an actual background pause (nv_tpk_ciclo(0)) so initial startup
// OnResume() cannot arm surface revalidation while nuiCorrente == 0 and trap
// GLView/DALi in else if (refazSup) before eglMakeCurrent re-binds.
static int pausouSuperficie;
static unsigned geracaoSuperficie;
static void appEsperaVez(int entregou) {
  pthread_mutex_lock(&trava);
  if (entregou) { vez = VEZ_NUI; pendente = 1; pthread_cond_broadcast(&mudou); }
  appEsperando = 1;
  pthread_cond_broadcast(&mudou);
  while (vez != VEZ_APP || cicloPendente) {
    if (cicloPendente) {
      Uint32 tipo;
      if (!cicloTirar(&tipo)) continue;
      pthread_mutex_unlock(&trava);
      player_ciclo_evento(tipo);
      if (tipo == SDL_APP_WILLENTERBACKGROUND || tipo == SDL_APP_DIDENTERFOREGROUND) {
        // A TV pode deixar de pedir quadros na pausa. Entregue o ciclo à
        // interface neste fio, na mesma ordem do player e sem a trava de EGL.
        SDL_Event ev = { .type = tipo };
        app_evento(&ev);
        // O relógio de quadros e as atualizações vivem no laço de main.c.
        if (tipo == SDL_APP_DIDENTERFOREGROUND) SDL_PushEvent(&ev);
      }
      pthread_mutex_lock(&trava);
      pthread_cond_broadcast(&mudou);
    } else pthread_cond_wait(&mudou, &trava);
  }
  appEsperando = 0;
  pthread_mutex_unlock(&trava);
}

static void *fioApp(void *arg) {
  char *argv[] = { "nuvio", dirArte, NULL };
  int r;
  (void)arg;
  nv_tpk40_etapa("note app-main started");
  r = main(2, argv);
  nv_tpk40_etapa("note app-main returned");
  printf("[tpk] main devolveu %d\n", r);
  fflush(stdout);
  pthread_mutex_lock(&trava);
  if (vez == VEZ_APP) eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  terminou = 1;
  vez = VEZ_NUI;
  pthread_cond_broadcast(&mudou);
  pthread_mutex_unlock(&trava);
  return NULL;
}

// Chamada uma vez pelo host, antes do primeiro quadro. Os caminhos vem do
// Tizen.Applications (res/ e data/ do pacote): no .tpk nao ha HOME util nem
// pasta ao lado do executavel.
static void tpkFonteEmFoco(const Stream *fonte) {
  if (!fonte || fonte->mp4) return;
  tbburn_procurar_cedo(fonte->url, fonte->hashTorrent[0] ? fonte->hashTorrent : fonte->infoHash,
                       fonte->arquivo, fonte->tamanhoBytes, "source focused 1 s");
}

__attribute__((visibility("default")))
int nv_tpk_iniciar(const char *arte, const char *dados, int w, int h) {
  pthread_t t;
  pthread_attr_t at;
  char log[600];
  if (iniciado) return 0;
  iniciado = 1;
  stream_foco_demorado = tpkFonteEmFoco;
  static const TbqGanchos queima = {
    tbq_tocar, tbq_bombear, tbq_ativo, tbq_url_player, tbq_erro_player, tbq_fundo, tbq_buscar,
    tbq_n_audio, tbq_n_legenda, tbq_audio, tbq_legenda, tbq_audio_atual, tbq_escolher_audio, tbburn_ids
  };
  video_tpk_queima_ganchos(&queima);
  // O locale do host (.NET, idioma da TV) chega aqui ja aplicado; o main()
  // volta o numerico para o C, e isto cobre o que roda antes dele.
  setlocale(LC_NUMERIC, "C");
  snprintf(etapasArq, sizeof etapasArq, "%s/tpk-etapas.txt", dados);
  snprintf(etapasAnt, sizeof etapasAnt, "%s/tpk-etapas-anterior.txt", dados);
  nv_tpk40_etapa("begin egl-load");
  if (tpk_egl_carregar() != 0) { nv_tpk40_etapa(erro); nv_tpk40_etapa("fail egl-load"); return -1; }
  nv_tpk40_etapa("ok egl-load");
  if (w > 0 && h > 0) { telaW = w; telaH = h; }
  snprintf(dirArte, sizeof dirArte, "%s", arte);
  // <pacote>/res/art: o motor P2P (p2pmotor_motor.c) acha a libnuvio_engine.so
  // em <pacote>/lib mesmo quando esta libnuvio.so e a encenada em data/.
  setenv("NUVIO_TPK_ARTE", arte, 1);
  snprintf(log, sizeof log, "%s/nuvio.log", dados);
  { char ant[600];
    snprintf(ant, sizeof ant, "%s/nuvio-anterior.log", dados);
    setenv("NUVIO_LOG_ANTERIOR", ant, 1); }
  setenv("NUVIO_DADOS", dados, 1);
  tpkdesp_iniciar(dados);   // saida pela TV != queda (tpkdesp.h)
  // LINK DO CDN (cdnlink.h): o player da TV recebe o endereco final no CDN; a
  // verificacao das fontes guarda o que ja resolveu.
  { static const CdnlinkGanchos g = { cdnlink_origem_ok, cdnlink_recente, cdnlink_resolver, cdnlink_validade_ms };
    video_tpk_cdn_ganchos(&g);
    stream_cdn_lembrar = cdnlink_lembrar; }
  setenv("NUVIO_LOG", log, 1);
  setenv("HOME", dados, 1);
  setenv("SDL_VIDEODRIVER", "dummy", 1);
  nv_tpk40_etapa("ok native-environment");
  pthread_attr_init(&at);
  // O main() e o laco usam pilha como um processo normal (buffers de 4-8 KB
  // aos montes); o padrao de fio do Tizen e 8 MB mas nao e garantido.
  pthread_attr_setstacksize(&at, 8 << 20);
  nv_tpk40_etapa("begin app-thread");
  int rc = pthread_create(&t, &at, fioApp, NULL);
  pthread_attr_destroy(&at);
  if (rc != 0) {
    snprintf(erro, sizeof erro, "pthread_create failed: %d", rc);
    nv_tpk40_etapa(erro); nv_tpk40_etapa("fail app-thread"); return -1;
  }
  nv_tpk40_etapa("ok app-thread");
  pthread_detach(t);
  return 0;
}

// Linha do host (.NET) no mesmo nuvio.log do app: e o log que o painel da TV
// (tecla vermelha) mostra e o que o envio automatico sobe.
__attribute__((visibility("default")))
void nv_tpk_log(const char *linha) {
  printf("[host] %s\n", linha ? linha : "");
  tpkdesp_linha(linha);
  video_tpk_log_host(linha);
  fflush(stdout);
}

// Linha de erro do .NET (tizen-tpk/NetLog.cs) com o tempo de sessao, a mesma
// base dos registros de falha do queda.c ("t=" = SDL_GetTicks). A mensagem de
// uma excecao pode trazer URL com token, chave, senha ou cookie (a de rede
// traz a URL inteira): passa por logrede_limpar, as mesmas regras da pagina
// de log, ANTES de chegar ao log. Linha longa e cortada (o buffer e fixo e a
// limpeza so encurta).
__attribute__((visibility("default")))
void nv_tpk_log_net(const char *linha) {
  char b[1024];
  Uint32 t = SDL_GetTicks();
  snprintf(b, sizeof b, "%s", linha ? linha : "");
  logrede_limpar(b);
  printf("[net t=%u.%03us] %s\n", (unsigned)(t / 1000), (unsigned)(t % 1000), b);
  fflush(stdout);
}

// 1 depois que o main() do app devolveu: o host fecha.
__attribute__((visibility("default")))
int nv_tpk_terminou(void) { return terminou; }

// Motivo de o app nao ter subido, para o host por na tela ("" = nenhum).
__attribute__((visibility("default")))
const char *nv_tpk_erro(void) { return erro; }

// Host, antes do primeiro quadro. esperaMs: quanto cada quadro do framework
// espera o app (<0 = sem limite, para o GLWindow da API8, que troca os
// buffers mesmo quando o quadro e pulado). swapZero: eglSwapInterval(0) —
// no Tizen 9 o swap com intervalo 1 espera o vblank do TDM e o GLWindow ja
// dorme ate 60 Hz sozinho (dali-adaptor gl-window-render-thread.cpp).
__attribute__((visibility("default")))
void nv_tpk_config(int espera, int zero) { esperaMs = espera; swapZero = zero; }

// Fio do framework, contexto dele corrente (ou nao, se o app ficou com a vez
// no quadro anterior). Devolve 1 = troque os buffers, 0 = pule este quadro
// (nao houve desenho novo), -1 = o app acabou, feche.
//
// Nunca espera mais que esperaMs: no Tizen 6.0 este callback roda no fio
// PRINCIPAL do NUI (AddIdle, gl-window-impl.cpp da 6.0), e segurar aqui
// seguraria teclas, relogio e eventos do player. Se o app nao terminou o
// quadro a tempo, o contexto fica com ele e o quadro seguinte do framework
// pula ate ele devolver.
__attribute__((visibility("default")))
int nv_tpk_quadro(void) {
  int r, refazSup = 0, iniciouCtx = 0, nuiEraCorrente = 0, validouSup = 0;
  EGLDisplay d1 = EGL_NO_DISPLAY;
  EGLSurface s1 = EGL_NO_SURFACE;
  EGLContext c1 = EGL_NO_CONTEXT;
  unsigned geracao0;
  if (contextoFalhou) return -1;
  pthread_mutex_lock(&trava);
  refazSup = revalidarSuperficie && vez != VEZ_APP;
  nuiEraCorrente = nuiCorrente;
  d1 = dpy; s1 = sup; c1 = ctx;
  geracao0 = geracaoSuperficie;
  pthread_mutex_unlock(&trava);
  if (c1 == EGL_NO_CONTEXT) {
    EGLDisplay d0 = eglGetCurrentDisplay();
    EGLSurface s0 = eglGetCurrentSurface(EGL_DRAW);
    EGLContext c0 = eglGetCurrentContext();
    if (d0 == EGL_NO_DISPLAY || s0 == EGL_NO_SURFACE || c0 == EGL_NO_CONTEXT) {
      contextoFalhou = 1;
      snprintf(erro, sizeof erro, "No current EGL display/surface/context (error 0x%x)", eglGetError());
      nv_tpk40_etapa(erro); nv_tpk40_etapa("fail egl-context");
      return -1;
    }
    pthread_mutex_lock(&trava);
    dpy = d0; sup = s0; ctx = c0;
    d1 = d0; s1 = s0; c1 = c0;
    pthread_mutex_unlock(&trava);
    iniciouCtx = 1;
    nv_tpk40_etapa("ok egl-context");
    if (swapZero && tpkEgl.SwapInterval) tpkEgl.SwapInterval(d0, 0);
    printf("[tpk] contexto do framework: dpy=%p sup=%p ctx=%p espera=%d swap0=%d\n",
           d0, s0, c0, esperaMs, swapZero);
    // A linha do FURO: quantos bits de alfa o EGL entregou de fato nesta
    // janela. A=0 -> o chuvisco do furo nao tem como virar transparencia e o
    // plano de video nunca aparece (relato: "chuvisco" por cima do video na
    // Tizen 4.0). E o atalho para a pergunta "o host pediu alfa?".
    { EGLint id = 0;
      EGLConfig cfg;
      EGLint n = 0, pede[] = { EGL_CONFIG_ID, 0, EGL_NONE };
      eglQueryContext(d0, c0, EGL_CONFIG_ID, &id);
      pede[1] = id;
      if (eglChooseConfig(d0, pede, &cfg, 1, &n) && n == 1) {
        EGLint R = -1, G = -1, B = -1, A = -1, surf = -1;
        eglGetConfigAttrib(d0, cfg, EGL_RED_SIZE, &R);
        eglGetConfigAttrib(d0, cfg, EGL_GREEN_SIZE, &G);
        eglGetConfigAttrib(d0, cfg, EGL_BLUE_SIZE, &B);
        eglGetConfigAttrib(d0, cfg, EGL_ALPHA_SIZE, &A);
        eglGetConfigAttrib(d0, cfg, EGL_SURFACE_TYPE, &surf);
        printf("[tpk] egl config id=%d R%d G%d B%d A%d surf=0x%x%s\n",
               (int)id, (int)R, (int)G, (int)B, (int)A, (int)surf,
               A > 0 ? "" : "  <<< SEM ALFA: o furo nao revela o video");
      } else printf("[tpk] egl config id=%d nao encontrada pelo ChooseConfig\n", (int)id);
      { GLint ga = -1;
        glGetIntegerv(GL_ALPHA_BITS, &ga);
        printf("[tpk] framebuffer GL alpha bits=%d%s\n", (int)ga,
               ga > 0 ? "" : "  <<< drawable sem alfa"); }
      // O desenho do app cobre telaW x telaH (o que o host disse). Se a
      // superficie real e MAIOR, o resto fica com o que o buffer trouxer — o
      // "chuvisco" por cima do video da Tizen 4.0.
      if (tpkEgl.QuerySurface) {
        EGLint sw = 0, sh = 0;
        int okTam = eglQuerySurface(d0, s0, EGL_WIDTH, &sw) &&
                    eglQuerySurface(d0, s0, EGL_HEIGHT, &sh);
        printf("[tpk] superficie %dx%d (app desenha %dx%d)%s\n",
               (int)sw, (int)sh, telaW, telaH,
               (sw != telaW || sh != telaH) ? "  <<< TAMANHO ERRADO" : "");
        // O app ainda nao leu o tamanho (ele so ganha a vez depois deste
        // quadro): adota o da superficie. Sem isto, numa superficie maior o
        // app desenha so um canto e o resto mostra o que o buffer trouxe —
        // o "chuvisco" por cima do video da Tizen 4.0. O plano de video e
        // posicionado em pixels da superficie (video_escala_definir): errado
        // tambem fica o retangulo dele.
        // 1x1 = janela do host ainda sem tamanho no primeiro quadro (Tizen 9,
        // 2.0.7: tela preta, reabrir as vezes resolve). Fica o tamanho do host
        // e remede nos quadros seguintes ate os dois lados serem validos.
        if (okTam && sw >= 640 && sh >= 360) {
          int mudouTam = 0;
          pthread_mutex_lock(&trava);
          medirSuperficie = 0;
          if ((int)sw != telaW || (int)sh != telaH) {
            telaW = (int)sw; telaH = (int)sh;
            mudouTam = 1;
          }
          pthread_mutex_unlock(&trava);
          if (mudouTam) printf("[tpk] tela adotada da superficie: %dx%d\n", (int)sw, (int)sh);
        } else {
          pthread_mutex_lock(&trava);
          medirSuperficie = 1;
          pthread_mutex_unlock(&trava);
        }
      } else printf("[tpk] eglQuerySurface indisponivel\n");
    }
    fflush(stdout);
  } else if (refazSup) {
    // #754: de volta do segundo plano o GLWindow pode ter recriado a
    // superficie (a 2a abertura do NU7100/Q8DNAT media a janela errada). O
    // host chama o quadro com o contexto corrente: rele os handles vivos e
    // remede a superficie SEM zerar o contexto — zerar ctx/dpy/sup era o
    // EGL 0x3000 do arranque na volta F8. Se o app devolveu sem contexto
    // corrente do host (handoff), valida e religa o cache antes de pular.
    EGLDisplay d2 = eglGetCurrentDisplay();
    EGLSurface s2 = eglGetCurrentSurface(EGL_DRAW);
    EGLContext c2 = eglGetCurrentContext();
    EGLint sw = 0, sh = 0;
    int consultaOk = 0, usouCache = 0;
    if (d2 != EGL_NO_DISPLAY && s2 != EGL_NO_SURFACE && tpkEgl.QuerySurface &&
        eglQuerySurface(d2, s2, EGL_WIDTH, &sw) &&
        eglQuerySurface(d2, s2, EGL_HEIGHT, &sh)) {
      consultaOk = 1;
    } else if (!nuiEraCorrente && s2 == EGL_NO_SURFACE && c2 == EGL_NO_CONTEXT &&
               d1 != EGL_NO_DISPLAY && s1 != EGL_NO_SURFACE && c1 != EGL_NO_CONTEXT &&
               tpkEgl.QuerySurface &&
               eglQuerySurface(d1, s1, EGL_WIDTH, &sw) &&
               eglQuerySurface(d1, s1, EGL_HEIGHT, &sh)) {
      d2 = d1; s2 = s1; c2 = c1;
      usouCache = 1;
      consultaOk = 1;
    }
    if (consultaOk) {
      if (d2 != d1 || s2 != s1 || (c2 != EGL_NO_CONTEXT && c2 != c1))
        printf("[tpk] EGL relido na retomada: dpy=%p sup=%p ctx=%p\n", d2, s2, c2);
      int medidaViva, mudouTam = 0;
      pthread_mutex_lock(&trava);
      // F62: se a geracao mudou durante a consulta (arme novo em outro fio),
      // esta medida e da superficie anterior — nao religa cache, nao consome
      // o rearme novo nem publica o cache; a flag segue armada e o proximo
      // quadro remede.
      medidaViva = geracaoSuperficie == geracao0 && vez != VEZ_APP;
      if (usouCache) {
        if (!medidaViva || nuiCorrente || !eglMakeCurrent(d1, s1, s1, c1)) {
          r = terminou ? -1 : 0;
          nPulados++;
          pthread_mutex_unlock(&trava);
          return r;
        }
      }
      nuiCorrente = 1;
      if (medidaViva) {
        validouSup = 1;
        // F59: com a flag no estado 2 (pausa) ela nao se consome aqui se a
        // superficie ainda e a mesma — podemos estar num quadro da pausa, antes
        // de o host recriar a janela. Na recuperacao via cache (usouCache),
        // mantem a revalidacao armada ate o host apresentar drawable corrente.
        if (!usouCache && (revalidarSuperficie != 2 || s2 != sup)) revalidarSuperficie = 0;
        dpy = d2; sup = s2;
        if (c2 != EGL_NO_CONTEXT) ctx = c2;
        if (sw >= 640 && sh >= 360) {
          medirSuperficie = 0;
          if ((int)sw != telaW || (int)sh != telaH) {
            telaW = (int)sw; telaH = (int)sh;
            mudouTam = 1;
          }
        } else {
          medirSuperficie = 1;
        }
      } else {
        r = terminou ? -1 : 0;
        nPulados++;
        pthread_mutex_unlock(&trava);
        return r;
      }
      pthread_mutex_unlock(&trava);
      if (mudouTam) {
        glViewport(0, 0, sw, sh);
        printf("[tpk] tela readotada da superficie: %dx%d\n", (int)sw, (int)sh);
        // O app le o drawable por tpk_tamanho (SDL_GL_GetDrawableSize): o
        // SIZE_CHANGED manda o laco dele refazer viewport/projecao.
        { SDL_Event ev = {0};
          ev.type = SDL_WINDOWEVENT;
          ev.window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
          ev.window.data1 = (int)sw; ev.window.data2 = (int)sh;
          SDL_PushEvent(&ev); }
      }
      fflush(stdout);
    } else if (tpkEgl.QuerySurface) {
      // F59: sem superficie corrente ou com a consulta falhando a superficie
      // em cache pode estar destruida — nao reativa os handles velhos nem
      // autoriza o swap; a flag segue armada e o proximo quadro tenta de novo.
      // Sem eglQuerySurface nao ha como conferir nada: cai no fluxo de sempre.
      pthread_mutex_lock(&trava);
      r = terminou ? -1 : 0;
      nPulados++;
      pthread_mutex_unlock(&trava);
      return r;
    }
  }
  pthread_mutex_lock(&trava);
  if (vez == VEZ_APP) {                 // o app ainda desenha o quadro anterior
    r = terminou ? -1 : 0;
    nPulados++;
    pthread_mutex_unlock(&trava);
    return r;
  }
  if (tpkEgl.QuerySurface && revalidarSuperficie &&
      (!validouSup || geracaoSuperficie != geracao0)) {
    r = terminou ? -1 : 0;
    nPulados++;
    pthread_mutex_unlock(&trava);
    return r;
  }
  // F59: o bind pode ser recusado porque a superficie em cache morreu — sem
  // conferir o retorno o quadro pendente trocaria numa superficie destruida.
  if (!nuiCorrente && !eglMakeCurrent(dpy, sup, sup, ctx)) {
    if (!revalidarSuperficie) { revalidarSuperficie = 1; geracaoSuperficie++; }
    r = terminou ? -1 : 0;
    nPulados++;
    pthread_mutex_unlock(&trava);
    return r;
  }
  nuiCorrente = 1;
  if (medirSuperficie && !iniciouCtx && !refazSup && !revalidarSuperficie &&
      geracaoSuperficie == geracao0 && tpkEgl.QuerySurface) {
    EGLDisplay dm = d1;
    EGLSurface sm = s1;
    EGLint sw = 0, sh = 0;
    pthread_mutex_unlock(&trava);
    if (eglQuerySurface(dm, sm, EGL_WIDTH, &sw) &&
        eglQuerySurface(dm, sm, EGL_HEIGHT, &sh) &&
        sw >= 640 && sh >= 360) {
      int mudouTam = 0;
      pthread_mutex_lock(&trava);
      if (geracaoSuperficie == geracao0 && !revalidarSuperficie && vez != VEZ_APP) {
        medirSuperficie = 0;
        if ((int)sw != telaW || (int)sh != telaH) {
          telaW = (int)sw; telaH = (int)sh;
          mudouTam = 1;
        }
      }
      pthread_mutex_unlock(&trava);
      if (mudouTam) {
        glViewport(0, 0, sw, sh);
        printf("[tpk] tela readotada da superficie: %dx%d\n", (int)sw, (int)sh);
        { SDL_Event ev = {0};
          ev.type = SDL_WINDOWEVENT;
          ev.window.event = SDL_WINDOWEVENT_SIZE_CHANGED;
          ev.window.data1 = (int)sw; ev.window.data2 = (int)sh;
          SDL_PushEvent(&ev); }
        fflush(stdout);
      }
    }
    pthread_mutex_lock(&trava);
    if (vez == VEZ_APP || revalidarSuperficie || geracaoSuperficie != geracao0) {
      r = terminou ? -1 : 0;
      nPulados++;
      pthread_mutex_unlock(&trava);
      return r;
    }
  }
  if (pendente) { pendente = 0; pthread_mutex_unlock(&trava); nQuadros++; return 1; }
  if (terminou) { pthread_mutex_unlock(&trava); return -1; }
  if (!appEsperando) {
    // Arranque: o app ainda nao chegou ao primeiro quadro. No GLWindow da API8
    // (que troca de qualquer jeito) limpa para preto em vez de mostrar lixo.
    pthread_mutex_unlock(&trava);
    // API8 swaps even on return 0. A black clear is not an app frame: keep
    // the host's first-frame watchdog armed until the app actually draws.
    if (esperaMs < 0) {
#ifdef NV_TPK40
      // A janela GL do 4/5 e translucida e o plano do player pode ja estar no
      // ar (o trailer da home sai antes do primeiro quadro do app): um clear
      // opaco tamparia o video ate o app desenhar. Alfa 0: o que houver atras
      // segue visivel, e nunca lixo do buffer velho (o "chuvisco").
      glClearColor(0, 0, 0, 0);
      glClear(GL_COLOR_BUFFER_BIT);
      return 1; // r>0: o host apresenta o clear (OnUpdate com handles, F62).
#else
      glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
#endif
    }
    return 0;
  }
  eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  nuiCorrente = 0;
  vez = VEZ_APP;
  pthread_cond_broadcast(&mudou);
  if (esperaMs < 0) {
    while (vez == VEZ_APP && !terminou) pthread_cond_wait(&mudou, &trava);
  } else {
    struct timespec ate;
    clock_gettime(CLOCK_REALTIME, &ate);
    ate.tv_nsec += (long)esperaMs * 1000000L;
    ate.tv_sec += ate.tv_nsec / 1000000000L;
    ate.tv_nsec %= 1000000000L;
    while (vez == VEZ_APP && !terminou)
      if (pthread_cond_timedwait(&mudou, &trava, &ate) != 0) break;
  }
  if (vez == VEZ_APP) {                  // passou do prazo: o app segue com o contexto
    r = terminou ? -1 : 0;
    nPulados++;
    pthread_mutex_unlock(&trava);
    return r;
  }
  if (tpkEgl.QuerySurface && revalidarSuperficie && geracaoSuperficie != geracao0) {
    r = terminou ? -1 : 0;
    nPulados++;
    pthread_mutex_unlock(&trava);
    return r;
  }
  // F59: idem — bind recusado nao autoriza o swap; o quadro pendente fica
  // para o proximo callback com a releitura rearmada.
  if (!eglMakeCurrent(dpy, sup, sup, ctx)) {
    if (!revalidarSuperficie) { revalidarSuperficie = 1; geracaoSuperficie++; }
    r = terminou ? -1 : 0;
    nPulados++;
    pthread_mutex_unlock(&trava);
    return r;
  }
  nuiCorrente = 1;
  r = pendente ? 1 : (terminou ? -1 : 0);
  pendente = 0;
  pthread_mutex_unlock(&trava);
  if (r == 1 && (++nQuadros % 600) == 0) {
    printf("[tpk] quadros=%u pulados=%u\n", nQuadros, nPulados);
    fflush(stdout);
  }
  return r;
}

void *tpk_gl_criar(void) {
  etapasAnteriorParaLog();   // o main() ja abriu o nuvio.log a esta altura
  nv_tpk40_etapa("begin app-context");
  appEsperaVez(0);
  if (!eglMakeCurrent(dpy, sup, sup, ctx)) {
    printf("[tpk] eglMakeCurrent no fio do app falhou: 0x%x\n", eglGetError());
    snprintf(erro, sizeof erro, "eglMakeCurrent no fio do app falhou: 0x%x", eglGetError());
    nv_tpk40_etapa(erro); nv_tpk40_etapa("fail app-context");
    return NULL;
  }
  nv_tpk40_etapa("ok app-context");
  return (void *)1;
}

int tpk_gl_intervalo(int intervalo) {
  /* Called on the app thread while it owns the framework EGL context.
   * API9+ already disables vsync: preserve that host configuration. */
  return tpkEgl.SwapInterval && tpkEgl.SwapInterval(dpy, swapZero ? 0 : intervalo) ? 0 : -1;
}

void tpk_gl_trocar(void) {
  eglMakeCurrent(dpy, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
  appEsperaVez(1);
  eglMakeCurrent(dpy, sup, sup, ctx);
}

void *tpk_gl_corrente(void) {
  if (!tpkEgl.GetCurrentContext) return NULL;
  EGLContext c = eglGetCurrentContext();
  return c == EGL_NO_CONTEXT ? NULL : (void *)c;
}

void tpk_tamanho(int *w, int *h) {
  pthread_mutex_lock(&trava);
  if (w) *w = telaW;
  if (h) *h = telaH;
  pthread_mutex_unlock(&trava);
}

int tpk_gl_atributo(SDL_GLattr a, int *v) {
  EGLint val = -1, id = 0;
  EGLConfig cfg;
  EGLint n = 0, pede[] = { EGL_CONFIG_ID, 0, EGL_NONE };
  EGLint qual;
  switch (a) {
    case SDL_GL_RED_SIZE:   qual = EGL_RED_SIZE; break;
    case SDL_GL_GREEN_SIZE: qual = EGL_GREEN_SIZE; break;
    case SDL_GL_BLUE_SIZE:  qual = EGL_BLUE_SIZE; break;
    case SDL_GL_ALPHA_SIZE: qual = EGL_ALPHA_SIZE; break;
    default: if (v) *v = 0; return -1;
  }
  eglQueryContext(dpy, ctx, EGL_CONFIG_ID, &id);
  pede[1] = id;
  if (eglChooseConfig(dpy, pede, &cfg, 1, &n) && n == 1)
    eglGetConfigAttrib(dpy, cfg, qual, &val);
  if (v) *v = val;
  return 0;
}

__attribute__((visibility("default")))
void nv_tpk_ciclo(int memoria) {
  // Rendering may already be suspended: wake the app thread without needing GL.
  pthread_mutex_lock(&trava);
  cicloEmpurrar(memoria ? SDL_APP_LOWMEMORY : SDL_APP_WILLENTERBACKGROUND);
  // #754/F59: voltar do 2o plano remede o EGL; o 2 so se consome com a
  // superficie trocada ou depois da retomada, nunca num quadro da pausa.
  if (!memoria) { pausouSuperficie = 1; revalidarSuperficie = 2; geracaoSuperficie++; }
  pthread_cond_broadcast(&mudou);
  pthread_mutex_unlock(&trava);
}

// #799: OnResume no host sem isto nao avisa o main(); a home podia desenhar
// fileiras velhas e o overlay partido ao voltar do segundo plano.
__attribute__((visibility("default")))
void nv_tpk_retomou(void) {
  pthread_mutex_lock(&trava);
  cicloEmpurrar(SDL_APP_DIDENTERFOREGROUND);
  // F59: a retomada (re)arma a releitura — se um quadro da pausa consumiu a
  // flag na superficie antiga, o primeiro quadro da volta ainda readota.
  // F62: a geracao sobe junto — um quadro em voo que mediu antes deste arme
  // nao pode consumi-lo com a medida da superficie anterior.
  if (pausouSuperficie || revalidarSuperficie) {
    pausouSuperficie = 0;
    revalidarSuperficie = 1;
    geracaoSuperficie++;
  }
  pthread_cond_broadcast(&mudou);
  pthread_mutex_unlock(&trava);
}

// Tecla do controle, pelo nome que o NUI da (Key.KeyPressedName). Vem do fio
// principal do .NET; SDL_PushEvent e seguro de qualquer fio.
__attribute__((visibility("default")))
void nv_tpk_tecla(const char *nome, int apertou) {
  // A tabela mora em tpkteclas.c, para o simulador do Mac usar a mesma.
  SDL_Event e;
  if (!nome) return;
  if (apertou) tpkdesp_tecla(nome);
  if (tpkteclas_evento(nome, apertou, &e)) SDL_PushEvent(&e);
}
#endif
