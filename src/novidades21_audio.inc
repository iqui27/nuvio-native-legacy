// Trilha local do guia. Apenas a interface chama n21som_*. Um único fio
// abre e fecha a saída. A callback só acessa memória e comandos atômicos.
#ifdef NV_N21_SO_CONTROLE
static int n21somGanhoTeste;
static inline void n21som_faixa(const char *dir, int ms, int ganho, int aurora) {
  (void)dir; (void)ms; (void)aurora; n21somGanhoTeste=ganho;
}
static inline void n21som_nivel(int ganho) { n21somGanhoTeste=ganho; }
static inline void n21som_pausar(int pausa) { (void)pausa; }
static inline void n21som_saltar(int ms) { (void)ms; }
static inline void n21som_parar(void) {}
static inline void n21som_atualizar(void) {}
static inline void n21som_liberar(void) {}
static inline int n21som_estado(void) { return 0; }
static inline int n21som_cursor(void) { return -1; }
#else
#include "novidades21_audio_ima.h"
#include "som_interface.h"
#include <stdio.h>

enum { N21_HZ = 48000, N21_MS = N21_HZ / 1000, N21_UM = 32768 };
enum { N21_SOM_PARAR = -1, N21_SOM_FIM = -2 };

typedef struct {
  char caminho[640];
  SDL_atomic_t estado, concluida, nivel, pausa, cursor;
  // Pedido > 0 representa destino em ms + 1. Zero significa consumido.
  // Um encerramento nunca volta a aceitar saltos.
  SDL_atomic_t pedido;
  N21Faixa faixa;
  // Exclusivos da callback após a abertura.
  int pos, destino, ganho, de, alvo, rampa, restante, iniciou;
} N21Sessao;

static struct {
  SDL_Thread *fio;
  N21Sessao atual;
  char proximo[640];
  int fila, ms, ganho, pausa, estado;
} n21Som;

static int n21ms(int ms) {
  return ms < 0 ? 0 : ms > 240000 ? 240000 : ms;
}

static void n21rampa(N21Sessao *s, int alvo, int ms) {
  int n = ms * N21_MS;
  if (alvo == s->alvo && s->restante <= n) return;
  s->de = s->ganho;
  s->alvo = alvo;
  s->restante = s->rampa = n;
}

static void SDLCALL n21amostras(void *u, Uint8 *dados, int bytes) {
  N21Sessao *s = u;
  N21Faixa *f = &s->faixa;
  const int fim = f->vezes * f->quadros;
  Sint16 *lr = (Sint16 *)dados;
  memset(dados, 0, (size_t)bytes);
  int pedido = SDL_AtomicGet(&s->pedido);
  if (pedido == N21_SOM_FIM) return;
  int pausa = SDL_AtomicGet(&s->pausa);
  int nivel = SDL_AtomicGet(&s->nivel) * N21_UM / 100;
  if (pedido > 0) {
    if (SDL_AtomicCAS(&s->pedido, pedido, 0)) s->destino = (pedido - 1) * N21_MS;
    else if (!s->iniciou) return; // cancelado ou reposicionado ao abrir
    else pedido = SDL_AtomicGet(&s->pedido);
  }
  // Ao pausar, tocar só a cauda da rampa e recuperar o ponto exato.
  if (pausa && s->destino < 0) s->destino = s->pos;
  int parar = pedido == N21_SOM_PARAR;
  if (parar || s->destino >= 0) n21rampa(s, 0, parar ? 80 : 14);
  else if (nivel != s->alvo) n21rampa(s, nivel, 70);

  for (int i = 0; i < bytes / 4; ++i) {
    if (!s->ganho || s->pos >= fim) {
      if (parar) {
        SDL_AtomicSet(&s->pedido, N21_SOM_FIM);
        return;
      }
      if (s->destino >= 0) {
        if (s->pos >= fim) s->ganho = s->alvo = s->restante = 0;
        s->pos = s->destino;
        s->destino = -1;
        if (pausa) return;
        n21rampa(s, nivel, s->iniciou ? 90 : 320);
        s->iniciou = 1;
      }
      if (s->pos >= fim) {
        // Um salto recebido no último bloco tem precedência sobre o fim.
        SDL_AtomicCAS(&s->pedido, 0, N21_SOM_FIM);
        return;
      }
    }
    int ganho = s->ganho;
    int sobra = fim - 1 - s->pos;
    if (sobra < 140*N21_MS) ganho = ganho * sobra / (140*N21_MS);
    if (ganho) {
      int q = s->pos / f->vezes, bloco = q / N21_AMOSTRAS, j = q % N21_AMOSTRAS;
      if (bloco != f->bloco) n21decodificar(f, bloco);
      for (int c = 0; c < 2; ++c) {
        int v = f->pcm[j][c];
        if (f->vezes == 2 && (s->pos & 1)) v = (v + f->pcm[j+1][c]) / 2;
        lr[2*i + c] = (Sint16)(v * ganho / N21_UM);
      }
    }
    if (s->restante)
      s->ganho = s->alvo + (s->de - s->alvo) * --s->restante / s->rampa;
    ++s->pos;
  }
  // A posição privada do decodificador não é lida fora da callback.
  // Zero marca uma saída sem relógio ou um salto ainda em curso.
  SDL_AtomicSet(&s->cursor, (!parar && !pausa && s->destino<0) ? 1+s->pos/N21_MS : 0);
}

static int SDLCALL n21abrir(void *u) {
  N21Sessao *s = u;
  SDL_AudioDeviceID id = 0;
  int iniciou = 0, falha = 1;
  if (SDL_AtomicGet(&s->pedido) < 0 || !n21ler(&s->faixa, s->caminho) ||
      SDL_AtomicGet(&s->pedido) < 0) goto sair;

#ifdef NV_TPK
  // Como a Platina, abre o serviço opcional no mesmo fio que o libera.
  // AudioInit reiniciaria um driver pré-existente de outro cliente.
  if (SDL_GetCurrentAudioDriver() || SDL_AudioInit(NULL) < 0) goto sair;
#else
  if (SDL_GetCurrentAudioDriver() && !SDL_WasInit(SDL_INIT_AUDIO)) goto sair;
  if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) goto sair;
#endif
  iniciou = 1;
  if (SDL_AtomicGet(&s->pedido) < 0) goto sair;
  SDL_AudioSpec spec = {0};
  spec.freq = N21_HZ;
  spec.format = AUDIO_S16SYS;
  spec.channels = 2;
  spec.samples = 512;
  spec.callback = n21amostras;
  spec.userdata = s;
  id = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
  if (!id || SDL_AtomicGet(&s->pedido) < 0) goto sair;
  falha = 0;
  SDL_PauseAudioDevice(id, 0);
  SDL_AtomicSet(&s->estado, 2);
  // Limite de espera para uma saída interrompida pelo SO, sem callback.
  int esperas = 0;
  for (;;) {
    int pedido = SDL_AtomicGet(&s->pedido);
    if (pedido == N21_SOM_FIM || (pedido == N21_SOM_PARAR && ++esperas > 6)) break;
    if (SDL_GetAudioDeviceStatus(id) == SDL_AUDIO_STOPPED) { falha = 1; break; }
    SDL_Delay(32);
  }
sair:
  if (falha && SDL_AtomicGet(&s->pedido) >= 0) SDL_AtomicSet(&s->estado, -1);
  else SDL_AtomicSet(&s->estado, 0);
  SDL_AtomicSet(&s->pedido, N21_SOM_FIM);
  if (id) SDL_CloseAudioDevice(id);
  if (iniciou) {
#ifdef NV_TPK
    SDL_AudioQuit();
#else
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
#endif
  }
  free(s->faixa.wav);
  som_interface_devolver();
  SDL_AtomicSet(&s->concluida, 1);
  return 0;
}

static int n21habilitado(void) {
  const char *opcao = getenv("NUVIO_GUIA_AUDIO");
  if (opcao && !strcmp(opcao, "0")) return 0;
  if (opcao && !strcmp(opcao, "1")) return 1;
#if defined(NV_SHOT_HOOKS) || defined(NV_CAPTURA)
  return 0;
#else
  const char *driver = getenv("SDL_AUDIODRIVER");
  return !getenv("CI") && !getenv("NV_CAPTURA") && (!driver || strcmp(driver, "dummy"));
#endif
}

static inline int n21som_estado(void) {
  if (!n21Som.fio || n21Som.fila || n21Som.estado <= 0) return n21Som.estado;
  return SDL_AtomicGet(&n21Som.atual.estado);
}

static inline int n21som_cursor(void) {
  N21Sessao *s=&n21Som.atual;
  if (n21som_estado()!=2 || n21Som.pausa || SDL_AtomicGet(&s->pedido)!=0) return -1;
  return SDL_AtomicGet(&s->cursor)-1;
}

static inline void n21som_atualizar(void) {
  N21Sessao *s = &n21Som.atual;
  if (n21Som.fio) {
    if (!SDL_AtomicGet(&s->concluida)) return;
    SDL_WaitThread(n21Som.fio, NULL);
    n21Som.estado = n21som_estado();
    n21Som.fio = NULL;
  }
  if (!n21Som.fila || !som_interface_reservar()) return;
  n21Som.fila = 0;
  memset(s, 0, sizeof *s);
  memcpy(s->caminho, n21Som.proximo, sizeof s->caminho);
  s->destino = -1;
  SDL_AtomicSet(&s->estado, 1);
  SDL_AtomicSet(&s->nivel, n21Som.ganho);
  SDL_AtomicSet(&s->pausa, n21Som.pausa);
  SDL_AtomicSet(&s->pedido, n21Som.ms + 1);
  n21Som.fio = SDL_CreateThread(n21abrir, "nv-guia", s);
  if (!n21Som.fio) {
    som_interface_devolver();
    n21Som.estado = -1;
  }
}

static inline void n21som_parar(void) {
  n21Som.estado = n21Som.fila = 0;
  if (n21Som.fio) SDL_AtomicSet(&n21Som.atual.pedido, N21_SOM_PARAR);
}

// Apenas no encerramento do app antes de SDL_Quit. Sair da tela usa parar.
static inline void n21som_liberar(void) {
  n21som_parar();
  if (n21Som.fio) SDL_WaitThread(n21Som.fio, NULL);
  n21Som.fio = NULL;
}

static inline void n21som_nivel(int ganho) {
  n21Som.ganho = ganho < 0 ? 0 : ganho > 100 ? 100 : ganho;
  if (n21Som.fio && !n21Som.fila) SDL_AtomicSet(&n21Som.atual.nivel, n21Som.ganho);
}

static inline void n21som_pausar(int pausa) {
  n21Som.pausa = !!pausa;
  if (n21Som.fio && !n21Som.fila) SDL_AtomicSet(&n21Som.atual.pausa, n21Som.pausa);
}

static inline void n21som_saltar(int pos_ms) {
  n21Som.ms = n21ms(pos_ms);
  if (n21Som.fio && !n21Som.fila) {
    SDL_atomic_t *p = &n21Som.atual.pedido;
    int anterior;
    do {
      anterior = SDL_AtomicGet(p);
      if (anterior < 0) return;
      SDL_AtomicSet(&n21Som.atual.cursor,0);
    } while (!SDL_AtomicCAS(p, anterior, n21Som.ms + 1));
  }
}

static inline void n21som_faixa(const char *dir, int pos_ms, int ganho, int aurora) {
  if (!n21habilitado()) { n21som_parar(); return; }
  int n = snprintf(n21Som.proximo, sizeof n21Som.proximo,
                   "%s/ritmo21/%s", dir ? dir : "", aurora ? "aurora.wav" : "amanhecer.wav");
  if (!dir || !*dir || n < 0 || (size_t)n >= sizeof n21Som.proximo) {
    n21som_parar();
    n21Som.estado = -1;
    return;
  }
  if (n21Som.fio && !strcmp(n21Som.proximo, n21Som.atual.caminho) &&
      SDL_AtomicGet(&n21Som.atual.pedido) >= 0) {
    n21som_saltar(pos_ms);
    n21som_nivel(ganho);
    n21som_pausar(0);
    if (SDL_AtomicGet(&n21Som.atual.pedido) >= 0) return;
  }
  n21som_parar();
  n21Som.fila = n21Som.estado = 1;
  n21som_saltar(pos_ms);
  n21som_nivel(ganho);
  n21som_pausar(0);
  n21som_atualizar();
}
#endif
