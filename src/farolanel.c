// Anel de eventos do Farol — ver farolanel.h (lote sense, issue 2; secao 2.2
// do PLANO). Modulo puro: sem SDL, sem rede, sem malloc, sem dados.h — o
// teste linka so este .c, como tests/resolver.sh faz com resolverregra.c.
//
// Relogio: monotonico proprio (clock_gettime), o mesmo motivo de marco.c —
// SDL_GetTicks depende de SDL_Init e o Farol nao pode falhar em teste que
// nunca inicializa video. farolanel_relogio() deixa o app injetar outra fonte
// (SDL_GetTicks) UMA vez no arranque e o teste injetar um relogio falso.

#include "farolanel.h"
#include "senserede.h"
#include "streamfit.h"
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>
#include <time.h>

// O anel também é ligado sozinho nas suítes de eventos e de player.
// No ELF o extern fraco fica nulo sem o streamfit.c; no Mach-O símbolo
// indefinido não liga, então vão stubs fracos que a definição forte cobre.
#if defined(__APPLE__)
__attribute__((weak)) uint64_t streamfit_agora_ms(void) { return 0; }
__attribute__((weak)) void streamfit_foto(StreamfitFoto *out, uint64_t agora) {
  (void)agora;
  if (out) memset(out, 0, sizeof(*out));
}
#else
extern __attribute__((weak)) uint64_t streamfit_agora_ms(void);
extern __attribute__((weak)) void streamfit_foto(StreamfitFoto *out, uint64_t agora);
#endif

_Static_assert(sizeof(FarolEvento) <= 64, "FarolEvento tem de caber em 64 B");

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static FarolEvento anel[FAROL_ANEL_N];
static int esc;                  // slot da proxima gravacao
static int qtd;                  // slots validos (0..FAROL_ANEL_N)
static uint64_t seqTotal;        // contagem monotonica de eventos gravados

// A rotação por outros eventos do Farol não encurta a série de paradas.
static uint32_t redeParadas[FAROL_ANEL_N];
static unsigned escParada, qtdParadas;

static uint32_t agoraMsInterno(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
  return (uint32_t)((uint64_t)ts.tv_sec * 1000ULL +
                    (uint64_t)ts.tv_nsec / 1000000ULL);
}

// Atomico porque farol_ev le de qualquer fio; quem injeta escreve uma vez no
// arranque. _Atomic sobre o typedef: o qualificador tem de ser do ponteiro,
// nao do tipo da funcao.
typedef uint32_t (*FarolRelogio)(void);
static _Atomic FarolRelogio relogio = agoraMsInterno;

void farolanel_relogio(uint32_t (*fn)(void)) {
  atomic_store_explicit(&relogio, fn ? fn : agoraMsInterno, memory_order_release);
}

static uint32_t agoraMs(void) {
  FarolRelogio fn = atomic_load_explicit(&relogio, memory_order_acquire);
  return fn ? fn() : 0;
}

uint32_t farolanel_agora_ms(void) {
  return agoraMs();
}

static int tokenValido(unsigned char c) {
  return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
         c == '_' || c == '.' || c == ':' || c == '+' || c == '-';
}

void farolanel_token(const char *s, char out[FAROL_TOKEN_N]) {
  size_t i, n = 0;
  int ok = 1;
  if (!s || !s[0]) ok = 0;
  else {
    for (i = 0; s[i]; i++) {
      unsigned char c = (unsigned char)s[i];
      if (c >= 'A' && c <= 'Z') c = (unsigned char)(c - 'A' + 'a');
      if (!tokenValido(c)) { ok = 0; break; }
      if (n < FAROL_TOKEN_N - 1) out[n++] = (char)c;
    }
  }
  if (!ok) { out[0] = 'x'; n = 1; }
  out[n] = '\0';
}

void farol_ev(FarolMod mod, int ev, int sev, int32_t a, int32_t b, const char *tok) {
  FarolEvento *e;
  if (mod < 0 || mod >= FM_N) mod = FM_FAROL;
  if (ev <= FE_NENHUM || ev >= FE_N) ev = FE_NENHUM;
  if (sev < 0) sev = 0; else if (sev > 2) sev = 2;
  pthread_mutex_lock(&trava);
  e = &anel[esc];
  e->t_ms = agoraMs();   // dentro da trava: t_ms nao decresce na ordem do anel
  e->mod = (uint8_t)mod;
  e->sev = (uint8_t)sev;
  e->ev = (uint16_t)ev;
  e->a = a;
  e->b = b;
  farolanel_token(tok, e->tok);
  if (ev == FE_PARADO) {
    redeParadas[escParada] = e->t_ms;
    escParada = (escParada + 1) % FAROL_ANEL_N;
    if (qtdParadas < FAROL_ANEL_N) qtdParadas++;
  }
  esc = (esc + 1) % FAROL_ANEL_N;
  if (qtd < FAROL_ANEL_N) qtd++;
  seqTotal++;
  pthread_mutex_unlock(&trava);
}

// O mais antigo e o slot (esc - qtd) mod N; a leitura anda qtd posicoes.
static int indiceMais(int i) {
  int ini = esc - qtd;
  if (ini < 0) ini += FAROL_ANEL_N;
  return (ini + i) % FAROL_ANEL_N;
}

int farolanel_ler_seq(FarolEvento *dst, int max, uint32_t desde_ms, uint64_t *seqFim) {
  int i, n = 0;
  if (!dst || max <= 0) {
    if (seqFim) *seqFim = farolanel_seq();
    return 0;
  }
  pthread_mutex_lock(&trava);
  for (i = 0; i < qtd && n < max; i++) {
    const FarolEvento *e = &anel[indiceMais(i)];
    if (!desde_ms || (int32_t)(e->t_ms - desde_ms) >= 0) dst[n++] = *e;
  }
  if (seqFim) *seqFim = seqTotal;
  pthread_mutex_unlock(&trava);
  return n;
}

int farolanel_ler(FarolEvento *dst, int max, uint32_t desde_ms) {
  return farolanel_ler_seq(dst, max, desde_ms, NULL);
}

int farolanel_ler_ultimos(FarolEvento *dst, int max, uint32_t desde_ms) {
  int i, total = 0, pulo, n = 0;
  if (!dst || max <= 0) return 0;
  pthread_mutex_lock(&trava);
  // Devolve os `max` mais recentes dentre os que passam no filtro, ainda em
  // ordem cronologica: conta primeiro quantos combinam com desde_ms para saber
  // quantos dos mais antigos pular. Nao altera o contrato de ler/ler_seq, que
  // seguem devolvendo a partir do mais antigo.
  for (i = 0; i < qtd; i++) {
    const FarolEvento *e = &anel[indiceMais(i)];
    if (!desde_ms || (int32_t)(e->t_ms - desde_ms) >= 0) total++;
  }
  pulo = total > max ? total - max : 0;
  for (i = 0; i < qtd && n < max; i++) {
    const FarolEvento *e = &anel[indiceMais(i)];
    if (desde_ms && (int32_t)(e->t_ms - desde_ms) < 0) continue;
    if (pulo > 0) { pulo--; continue; }
    dst[n++] = *e;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

uint64_t farolanel_seq(void) {
  uint64_t s;
  pthread_mutex_lock(&trava);
  s = seqTotal;
  pthread_mutex_unlock(&trava);
  return s;
}

int farolanel_contar(int ev, uint32_t janela_ms, uint32_t agora) {
  int i, n = 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < qtd; i++) {
    const FarolEvento *e = &anel[indiceMais(i)];
    int32_t d;
    if (e->ev != (uint16_t)ev) continue;
    d = (int32_t)(agora - e->t_ms);
    if (!janela_ms || (d >= 0 && (uint32_t)d <= janela_ms)) n++;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

enum { REDE_BARRAS = 24, REDE_BARRA_MS = 5000,
       REDE_JANELA_MS = REDE_BARRAS * REDE_BARRA_MS,
       REDE_AMOSTRAS = REDE_JANELA_MS / 1000 + 1 };

// Só o fio principal lê e grava as medianas. Guardar o instante medido
// preserva observações que o Streamfit substitui, sem repetir a última taxa
// em cada barra. Um slot por segundo, incluindo os dois extremos da janela.
static struct {
  uint64_t parede, rede;
  uint32_t ultimoPasso;
  struct { uint64_t quando; int kbps; } amostras[REDE_AMOSTRAS];
} redeSense;

static void redeAmostrar(uint32_t agora) {
  if (!streamfit_agora_ms || !streamfit_foto) return;
  if (redeSense.parede && agora - redeSense.ultimoPasso < REDE_BARRA_MS) return;

  uint64_t parede = streamfit_agora_ms();
  if (!parede) return;
  StreamfitFoto foto;
  streamfit_foto(&foto, parede);
  if (foto.rede != redeSense.rede || parede < redeSense.parede)
    memset(redeSense.amostras, 0, sizeof redeSense.amostras);
  redeSense.parede = parede;
  redeSense.rede = foto.rede;
  redeSense.ultimoPasso = agora;

  for (int i = 0; i < foto.n; i++) {
    const StreamfitHost *h = &foto.hosts[i];
    if (h->medidaMs > parede || parede - h->medidaMs > REDE_JANELA_MS) continue;
    unsigned slot = (h->medidaMs / 1000) % REDE_AMOSTRAS;
    if (h->medidaMs > redeSense.amostras[slot].quando ||
        (h->medidaMs == redeSense.amostras[slot].quando &&
         h->medianaKbps > redeSense.amostras[slot].kbps)) {
      redeSense.amostras[slot].quando = h->medidaMs;
      redeSense.amostras[slot].kbps = h->medianaKbps;
    }
  }
}

void sense_rede_passo(void) {
  redeAmostrar(farolanel_agora_ms());
}

static unsigned redeBarra(unsigned desdeInicio) {
  unsigned barra = desdeInicio / REDE_BARRA_MS;
  return barra < REDE_BARRAS ? barra : REDE_BARRAS - 1;
}

void sense_rede_ler(SenseRede *out) {
  if (!out) return;
  *out = (SenseRede){.primeiroMs = -1};
  uint32_t agora = farolanel_agora_ms();
  redeAmostrar(agora);

  // Streamfit usa relógio civil; as paradas usam o relógio monotônico do anel.
  // Cada instante é convertido em idade apenas na respectiva base de tempo.
  uint64_t parede = streamfit_agora_ms ? streamfit_agora_ms() : 0;
  uint64_t escolhido[REDE_BARRAS] = {0};
  if (parede && parede >= redeSense.parede) {
    for (unsigned i = 0; i < REDE_AMOSTRAS; i++) {
      uint64_t quando = redeSense.amostras[i].quando;
      if (!quando || quando > parede || parede - quando > REDE_JANELA_MS) continue;
      unsigned barra = redeBarra(REDE_JANELA_MS - (unsigned)(parede - quando));
      if (quando <= escolhido[barra]) continue;
      escolhido[barra] = quando;
      out->mbps[barra] = (redeSense.amostras[i].kbps + 500) / 1000;
    }
  }

  pthread_mutex_lock(&trava);
  for (unsigned i = 0; i < qtdParadas; i++) {
    unsigned slot = (escParada + FAROL_ANEL_N - qtdParadas + i) % FAROL_ANEL_N;
    uint32_t idade = agora - redeParadas[slot];
    if (idade > REDE_JANELA_MS) continue;
    int desdeInicio = REDE_JANELA_MS - (int)idade;
    out->pausas[redeBarra((unsigned)desdeInicio)]++;
    out->paradas++;
    if (out->primeiroMs < 0 || desdeInicio < out->primeiroMs)
      out->primeiroMs = desdeInicio;
  }
  pthread_mutex_unlock(&trava);
}

void farolanel_zerar(void) {
  pthread_mutex_lock(&trava);
  memset(anel, 0, sizeof anel);
  esc = 0;
  qtd = 0;
  memset(redeParadas, 0, sizeof redeParadas);
  escParada = 0;
  qtdParadas = 0;
  pthread_mutex_unlock(&trava);
}
