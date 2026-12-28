// A-13. Som original da Platina em PCM estéreo. A sessão SDL pertence à
// interface e nunca altera volume do sistema ou o dispositivo do filme.
// O fio abre a saída antes de 880 ms e a solta fora da animação. A callback
// só copia amostras e aplica a rampa, sem alocar ou chamar o renderer.
#include <SDL2/SDL.h>
#include <math.h>
#include <string.h>
#include "som_interface.h"

atomic_int nvSomInterfaceReservado;

enum { PLAT_HZ = 48000, PLAT_N = PLAT_HZ * 9 / 10 };

typedef struct {
  Sint16 pcm[PLAT_N];
  int pos, rampa, restante;
} PlatFaixa;

static struct {
  PlatFaixa faixa;
  SDL_Thread *fio;
  SDL_sem *fim;
  SDL_AudioDeviceID saida;
  // A publicação também torna a escrita de saida e a faixa visíveis à UI.
  atomic_int pronta, concluida;
  int liberada, inicializou, emitida;
} platSom;

// Três ataques suaves em intervalos de quinta e oitava. 900 ms incluindo
// a cauda, com extremos em zero e margem para a mistura com o diálogo.
static void platSintetizar(PlatFaixa *f) {
  static const struct { float inicio, hz, nivel; } notas[] = {
    {0.f, 523.251f, .118f}, {.062f, 783.991f, .085f}, {.132f, 1046.502f, .060f}
  };
  f->pos = PLAT_N;
  f->rampa = f->restante = 0;
  for (int i = 0; i < PLAT_N; i++) {
    float v = 0;
    for (int k = 0; k < 3; k++) {
      float t = (float)i / PLAT_HZ - notas[k].inicio;
      if (t <= 0) continue;
      float ataque = fminf(1, t / .012f);
      float fase = 6.28318530718f * notas[k].hz * t;
      v += notas[k].nivel * ataque * ataque * (3 - 2 * ataque) *
           expf(-4.6f * t) * (sinf(fase) + .12f * sinf(2.006f * fase));
    }
    float cauda = fminf(1.f, (PLAT_N - 1 - i) / (.140f * PLAT_HZ));
    f->pcm[i] = (Sint16)lroundf(32767.f * v * cauda * cauda);
  }
}

static void platCortar(PlatFaixa *f, int ms) {
  if (ms <= 0) { f->pos = PLAT_N; return; }
  if (f->pos >= PLAT_N || f->restante) return;
  f->restante = f->rampa = (ms > 150 ? 150 : ms) * (PLAT_HZ / 1000);
}

static void SDLCALL platAmostras(void *u, Uint8 *dados, int bytes) {
  PlatFaixa *f = u;
  Sint16 *lr = (Sint16 *)dados;
  memset(dados, 0, (size_t)bytes);
  for (int i = 0; i < bytes / 4 && f->pos < PLAT_N; i++) {
    int v = f->pcm[f->pos++];
    if (f->restante) {
      v = v * --f->restante / f->rampa;
      if (!f->restante) f->pos = PLAT_N;
    }
    lr[2*i] = lr[2*i+1] = (Sint16)v;
  }
}

static int SDLCALL platAbrir(void *u) {
  (void)u;
#ifdef NV_TPK
  // Neste alvo só a interface usa áudio SDL. O contato com o serviço
  // opcional da TV e o encerramento do driver ficam no mesmo fio.
  if (SDL_GetCurrentAudioDriver() || SDL_AudioInit(NULL) < 0) {
    som_interface_devolver();
    atomic_store(&platSom.concluida, 1);
    return -1;
  }
#endif
  platSintetizar(&platSom.faixa);
  SDL_AudioSpec spec = {0};
  spec.freq = PLAT_HZ;
  spec.format = AUDIO_S16SYS;
  spec.channels = 2;
  spec.samples = 256;
  spec.callback = platAmostras;
  spec.userdata = &platSom.faixa;
  // Flags zero mantêm a taxa e o formato da callback mesmo com conversão.
  platSom.saida = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
  if (platSom.saida) {
    atomic_store(&platSom.pronta, 1);
    SDL_SemWait(platSom.fim);
    SDL_CloseAudioDevice(platSom.saida);
  }
#ifdef NV_TPK
  SDL_AudioQuit();
#endif
  som_interface_devolver();
  atomic_store(&platSom.concluida, 1);
  return 0;
}

static void platColher(void) {
  SDL_WaitThread(platSom.fio, NULL);
  SDL_DestroySemaphore(platSom.fim);
  platSom.fio = NULL;
  platSom.fim = NULL;
  platSom.saida = 0;
  platSom.liberada = platSom.emitida = 0;
  atomic_store(&platSom.concluida, 0);
  atomic_store(&platSom.pronta, 0);
}

int player_som_platina_preparar(void) {
  if (platSom.fio) {
    // Na retomada o fio anterior ainda pode estar fechando a saída.
    // Ocioso ou abrindo, o fio só serve ao pedido se não foi liberado.
    if (!atomic_load(&platSom.concluida)) return !platSom.liberada;
    platColher();
  }
  // celPassoSom repete o pedido no próximo quadro se a saída ainda está em uso.
  if (!som_interface_reservar()) return 0;
#ifndef NV_TPK
  if (!platSom.inicializou) {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
      som_interface_devolver();
      return -1;
    }
    platSom.inicializou = 1;
  }
#endif
  platSom.fim = SDL_CreateSemaphore(0);
  if (!platSom.fim) { som_interface_devolver(); return -1; }
  platSom.fio = SDL_CreateThread(platAbrir, "nv-platina", NULL);
  if (!platSom.fio) {
    SDL_DestroySemaphore(platSom.fim);
    platSom.fim = NULL;
    som_interface_devolver();
    return -1;
  }
  return 1;
}

static int platDisponivel(void) {
  return !platSom.liberada && atomic_load(&platSom.pronta);
}

int player_som_platina_pronto(void) {
  if (!platDisponivel()) return 0;
  return SDL_GetAudioDeviceStatus(platSom.saida) ==
         (platSom.emitida ? SDL_AUDIO_PLAYING : SDL_AUDIO_PAUSED);
}

void player_som_platina(void) {
  if (platSom.emitida || !player_som_platina_pronto()) return;
  // A saída abre pausada e não foi publicada para outra reprodução.
  platSom.faixa.pos = 0;
  platSom.emitida = 1;
  SDL_PauseAudioDevice(platSom.saida, 0);
}

void player_som_platina_parar(int fadeMs) {
  if (!platDisponivel()) return;
  SDL_LockAudioDevice(platSom.saida);
  platCortar(&platSom.faixa, fadeMs);
  SDL_UnlockAudioDevice(platSom.saida);
  if (fadeMs <= 0) SDL_PauseAudioDevice(platSom.saida, 1);
}

void player_som_platina_liberar(void) {
  if (!platSom.fio) return;
  if (atomic_load(&platSom.concluida)) { platColher(); return; }
  if (platSom.liberada) return;
  platSom.liberada = 1;
  SDL_SemPost(platSom.fim);
}

void player_som_platina_encerrar(void) {
  player_som_platina_liberar();
  if (platSom.fio) platColher();
  if (platSom.inicializou) {
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
    platSom.inicializou = 0;
  }
}
