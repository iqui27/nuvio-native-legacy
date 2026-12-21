#ifndef NV_ANDROID_AVOFFSET_H
#define NV_ANDROID_AVOFFSET_H

#include <stdint.h>
#include <stdatomic.h>

// State machine for the Android audio/video offset experiment.  The only
// validated output is decoded PCM written to a normal AudioTrack.  One atomic
// word carries the session generation, PCM confirmation and delay together:
// output callbacks from an old session are rejected, and compare-exchange
// keeps a setter that read the state just before a reset from writing the
// delay back afterwards.
typedef struct NvAvOffset {
  atomic_uint_fast64_t estado;
} NvAvOffset;

#define NV_AVOFFSET_PCM 1ULL
#define NV_AVOFFSET_INIT { ATOMIC_VAR_INIT(0) }

#ifndef NV_AVOFFSET_TEST_HOOK
#define NV_AVOFFSET_TEST_HOOK(s, evento) ((void)0)
#endif

static inline uint64_t nv_avoffset_empacotar(int geracao, int pcm, int ms) {
  return ((uint64_t)(uint32_t)ms << 32) |
         (((uint64_t)(uint32_t)geracao & 0x7fffffffULL) << 1) |
         (pcm ? NV_AVOFFSET_PCM : 0);
}

static inline int nv_avoffset_geracao(uint64_t estado) {
  return (int)((estado >> 1) & 0x7fffffffULL);
}

static inline int nv_avoffset_pcm(uint64_t estado) {
  return (estado & NV_AVOFFSET_PCM) != 0;
}

static inline int nv_avoffset_atraso(uint64_t estado) {
  return (int)(int32_t)(uint32_t)(estado >> 32);
}

static inline uint64_t nv_avoffset_ler(NvAvOffset *s) {
  return atomic_load_explicit(&s->estado, memory_order_acquire);
}

static inline void nv_avoffset_saida(NvAvOffset *s, int geracao, int fmt, int pcmSaida, int offload, int tunneling);

// Deslocamento da linha do tempo dos quadros exibidos, em ms de midia: o
// renderer desloca a posicao usada na liberacao por atraso*velocidade, entao
// o quadro na tela quando a posicao crua e P corresponde a P + este desloco.
// O relogio de legendas segue os quadros exibidos — mesma transformacao.
static inline int nv_avoffset_desloco_midia(int atrasoMs, int velCentesimos) {
  if (velCentesimos <= 0) velCentesimos = 100;
  return (int)(((int64_t)atrasoMs * velCentesimos + (atrasoMs >= 0 ? 50 : -50)) / 100);
}

// Progresso reportado com o ajuste ativo: o dreno tardio de fim de stream
// nunca deixa o progresso passar de uma duracao conhecida. Sem ajuste ou sem
// duracao conhecida o valor e o original, bit a bit.
static inline int nv_avoffset_progresso(int posMs, int durMs, int atrasoMs) {
  if (atrasoMs == 0 || durMs <= 0) return posMs;
  return posMs > durMs ? durMs : posMs;
}

static inline void nv_avoffset_reset(NvAvOffset *s, int geracao) {
  uint_fast64_t esperado = nv_avoffset_ler(s);
  uint64_t novo = nv_avoffset_empacotar(geracao, 0, 0);
  for (;;) {
    uint64_t velho = (uint64_t)esperado;
    if (nv_avoffset_geracao(velho) > (geracao & 0x7fffffff)) return;
    NV_AVOFFSET_TEST_HOOK(s, 2);
    if (atomic_compare_exchange_weak_explicit(&s->estado, &esperado, novo,
                                              memory_order_acq_rel, memory_order_acquire)) return;
  }
}

static inline int nv_avoffset_disponivel_estado(uint64_t estado, int experimento, int tunnelingAjuste) {
  return experimento && !tunnelingAjuste && nv_avoffset_pcm(estado);
}

static inline int nv_avoffset_disponivel(NvAvOffset *s, int experimento, int tunnelingAjuste) {
  return nv_avoffset_disponivel_estado(nv_avoffset_ler(s), experimento, tunnelingAjuste);
}

static inline void nv_avoffset_saida(NvAvOffset *s, int geracao, int fmt, int pcmSaida, int offload, int tunneling) {
  int ok = fmt == 1 && pcmSaida && !offload && !tunneling;
  uint_fast64_t esperado = nv_avoffset_ler(s);
  for (;;) {
    uint64_t velho = (uint64_t)esperado;
    if (nv_avoffset_geracao(velho) != (geracao & 0x7fffffff)) return;
    if (!ok) {
      if (!nv_avoffset_pcm(velho) && nv_avoffset_atraso(velho) == 0) return;
      uint64_t novo = nv_avoffset_empacotar(geracao, 0, 0);
      if (atomic_compare_exchange_weak_explicit(&s->estado, &esperado, novo,
                                                memory_order_acq_rel, memory_order_acquire)) return;
      continue;
    }
    if (nv_avoffset_pcm(velho)) return;  /* already confirmed; keep the user's current value */
    uint64_t novo = nv_avoffset_empacotar(geracao, 1, 0);
    if (atomic_compare_exchange_weak_explicit(&s->estado, &esperado, novo,
                                              memory_order_acq_rel, memory_order_acquire)) return;
  }
}

static inline int nv_avoffset_obter(NvAvOffset *s, int experimento, int tunnelingAjuste) {
  if (!experimento) return 0;
  uint_fast64_t esperado = nv_avoffset_ler(s);
  for (;;) {
    uint64_t velho = (uint64_t)esperado;
    if (!nv_avoffset_pcm(velho)) return 0;
    if (!tunnelingAjuste) return nv_avoffset_atraso(velho);
    if (nv_avoffset_atraso(velho) == 0) return 0;
    uint64_t novo = nv_avoffset_empacotar(nv_avoffset_geracao(velho), 1, 0);
    if (atomic_compare_exchange_weak_explicit(&s->estado, &esperado, novo,
                                              memory_order_acq_rel, memory_order_acquire)) return 0;
  }
}

static inline void nv_avoffset_definir(NvAvOffset *s, int experimento, int tunnelingAjuste, int ms, int maximo) {
  if (!experimento) return;
  if (ms < -maximo) ms = -maximo;
  if (ms > maximo) ms = maximo;
  uint_fast64_t esperado = nv_avoffset_ler(s);
  for (;;) {
    uint64_t velho = (uint64_t)esperado;
    if (!nv_avoffset_disponivel_estado(velho, experimento, tunnelingAjuste)) {
      if (nv_avoffset_pcm(velho) && tunnelingAjuste && nv_avoffset_atraso(velho) != 0) {
        uint64_t limpo = nv_avoffset_empacotar(nv_avoffset_geracao(velho), 1, 0);
        if (!atomic_compare_exchange_weak_explicit(&s->estado, &esperado, limpo,
                                                   memory_order_acq_rel, memory_order_acquire)) continue;
      }
      return;
    }
    uint64_t novo = nv_avoffset_empacotar(nv_avoffset_geracao(velho), 1, ms);
    NV_AVOFFSET_TEST_HOOK(s, 1);
    if (atomic_compare_exchange_weak_explicit(&s->estado, &esperado, novo,
                                              memory_order_acq_rel, memory_order_acquire)) return;
  }
}

#endif
