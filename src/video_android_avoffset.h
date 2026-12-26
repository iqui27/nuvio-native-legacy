#ifndef NV_ANDROID_AVOFFSET_H
#define NV_ANDROID_AVOFFSET_H

#include <stdint.h>
#include <stdatomic.h>

// State machine for the Android audio/video offset.  The only validated output
// is decoded PCM written to a normal AudioTrack.  One atomic word carries the
// session generation, PCM confirmation and the delay the user asked for:
// output callbacks from an old session are rejected, and compare-exchange
// keeps a reset and a setter from undoing each other.
//
// The request outlives the session: a reconnection or a reopening of the same
// title is a new player, and the delay must come back when its PCM output is
// confirmed.  It is only APPLIED (nv_avoffset_obter) while that output holds.
// Forgetting it is an explicit nv_avoffset_definir(0), sent for a new title.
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

static inline void nv_avoffset_saida(NvAvOffset *s, int geracao, int pcmSaida, int offload, int tunneling);


// Progresso reportado com o ajuste ativo: o dreno tardio de fim de stream
// nunca deixa o progresso passar de uma duracao conhecida. Sem ajuste ou sem
// duracao conhecida o valor e o original, bit a bit.
static inline int nv_avoffset_progresso(int posMs, int durMs, int atrasoMs) {
  if (atrasoMs == 0 || durMs <= 0) return posMs;
  return posMs > durMs ? durMs : posMs;
}

static inline void nv_avoffset_reset(NvAvOffset *s, int geracao) {
  uint_fast64_t esperado = nv_avoffset_ler(s);
  for (;;) {
    uint64_t velho = (uint64_t)esperado;
    if (nv_avoffset_geracao(velho) > (geracao & 0x7fffffff)) return;
    uint64_t novo = nv_avoffset_empacotar(geracao, 0, nv_avoffset_atraso(velho));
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

static inline void nv_avoffset_saida(NvAvOffset *s, int geracao, int pcmSaida, int offload, int tunneling) {
  // Only the AudioTrack decides.  The sink's input format is not a reason to
  // refuse: Media3 converts big-endian PCM, which AudioSyncTap cannot read.
  int ok = pcmSaida && !offload && !tunneling;
  uint_fast64_t esperado = nv_avoffset_ler(s);
  for (;;) {
    uint64_t velho = (uint64_t)esperado;
    if (nv_avoffset_geracao(velho) != (geracao & 0x7fffffff)) return;
    if (nv_avoffset_pcm(velho) == ok) return;
    uint64_t novo = nv_avoffset_empacotar(geracao, ok, nv_avoffset_atraso(velho));
    if (atomic_compare_exchange_weak_explicit(&s->estado, &esperado, novo,
                                              memory_order_acq_rel, memory_order_acquire)) return;
  }
}

static inline int nv_avoffset_obter(NvAvOffset *s, int experimento, int tunnelingAjuste) {
  uint64_t estado = nv_avoffset_ler(s);
  return nv_avoffset_disponivel_estado(estado, experimento, tunnelingAjuste) ? nv_avoffset_atraso(estado) : 0;
}

static inline void nv_avoffset_definir(NvAvOffset *s, int experimento, int ms, int maximo) {
  if (!experimento) return;
  if (ms < -maximo) ms = -maximo;
  if (ms > maximo) ms = maximo;
  uint_fast64_t esperado = nv_avoffset_ler(s);
  for (;;) {
    uint64_t velho = (uint64_t)esperado;
    uint64_t novo = nv_avoffset_empacotar(nv_avoffset_geracao(velho), nv_avoffset_pcm(velho), ms);
    NV_AVOFFSET_TEST_HOOK(s, 1);
    if (atomic_compare_exchange_weak_explicit(&s->estado, &esperado, novo,
                                              memory_order_acq_rel, memory_order_acquire)) return;
  }
}

#endif
