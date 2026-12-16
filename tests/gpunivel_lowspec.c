/* Adaptive GPU governor tests for slow ~1.2 GHz webOS smart-monitor CPUs
 * and weak GPUs (gpun_medir + ptv_gpu_fraca_atual via gpunivel.c). */
#define main legacy_main
#include "gpunivel.c"
#undef main

extern int gpun_teste_automaticos;

static void reports(int n, double fps) {
  while (n--) gpun_relatar(fps, 40, 1000.0 / 60, 1, 1);
}

static void fresh(const char *rendererName) {
  testRenderer = rendererName;
  gravado[0] = 0;
  gpun_iniciar(1920, 1080);
  reports(1, 60); /* Discard initial scene transition window. */
}

int main(void) {
  gpun_teste_automaticos = 15;

  /* 1. Weak smart-monitor renderers mark ptv_gpu_fraca_atual(). */
  fresh("Mali-G31");
  assert(ptv_gpu_fraca_atual() == 1);
  fresh("PowerVR Rogue GE8320");
  assert(ptv_gpu_fraca_atual() == 1);
  fresh("Vivante GC7000");
  assert(ptv_gpu_fraca_atual() == 1);
  fresh("Mali-G52");
  assert(ptv_gpu_fraca_atual() == 0);

  /* 2. CPU-dominated stall (cpu > espera) must remain rejected. */
  fresh("Mali-G31");
  for (int w = 0; w < 6; w++) {
    for (int f = 0; f < 60; f++) gpun_medir(50.0, 1.0, 35.0, 1, 1);
    reports(1, 20.0);
  }
  assert(gpun_degrau() == 0);

  /* 3. Extreme CPU burst (> 16 ms) stays rejected even if espera > cpu. */
  fresh("Mali-G31");
  for (int w = 0; w < 6; w++) {
    for (int f = 0; f < 60; f++) gpun_medir(40.0, 22.0, 18.0, 1, 1);
    reports(1, 25.0);
  }
  assert(gpun_degrau() == 0);

  /* 4. Extreme frame spike (> 100 ms) stays rejected. */
  fresh("Mali-G31");
  for (int w = 0; w < 6; w++) {
    for (int f = 0; f < 60; f++) gpun_medir(120.0, 110.0, 5.0, 1, 1);
    reports(1, 10.0);
  }
  assert(gpun_degrau() == 0);

  /* 5. GPU-bound frame on ~1.2 GHz CPU (8 < cpu <= 16, espera > cpu) is
   *    accepted and drives the adaptive ladder across steps 1..4. */
  fresh("Mali-G31");
  for (int step = 1; step <= 4; step++) {
    for (int w = 0; w < 3; w++) {
      for (int f = 0; f < 60; f++) gpun_medir(33.3, 22.0, 11.0, 1, 1);
      reports(1, 30.0);
    }
    assert(gpun_degrau() == step);
    for (int w = 0; w < 3; w++) {
      for (int f = 0; f < 60; f++) gpun_medir(29.0, 18.5, 10.5, 1, 1);
      reports(1, 34.0);
    }
    assert(gpun_efeito_ativo(step));
  }

  puts("gpunivel_lowspec: ok");
  return 0;
}
