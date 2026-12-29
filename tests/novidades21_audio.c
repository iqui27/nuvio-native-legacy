// Dados sintéticos para a callback. A única saída permitida é o dummy.
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include "somplatina.inc"
#include "novidades21_audio.inc"

static void n21som_tocar(const char *dir, int pos_ms, int ganho) {
  n21som_faixa(dir,pos_ms,ganho,0);
}

enum { CAB = 70, BLOCOS = 30, FRAMES = 30000 };
static Uint8 wav[CAB + BLOCOS * N21_BLOCO];
static Sint16 lr[48000 * 2];

static void gravar(Uint8 *p, unsigned v, int n) {
  for (int i = 0; i < n; ++i) p[i] = (Uint8)(v >> (8*i));
}

// Blocos constantes, canais com sinais opostos, último bloco parcial.
// O chunk opcional ímpar exercita o alinhamento RIFF.
static void criar(void) {
  memcpy(wav, "RIFF", 4); gravar(wav + 4, sizeof wav - 8, 4);
  memcpy(wav + 8, "WAVEfmt ", 8); gravar(wav + 16, 20, 4);
  gravar(wav + 20, 17, 2); gravar(wav + 22, 2, 2);
  gravar(wav + 24, 24000, 4); gravar(wav + 28, 24165, 4);
  gravar(wav + 32, N21_BLOCO, 2); gravar(wav + 34, 4, 2);
  gravar(wav + 36, 2, 2); gravar(wav + 38, N21_AMOSTRAS, 2);
  memcpy(wav + 40, "fact", 4); gravar(wav + 44, 4, 4); gravar(wav + 48, FRAMES, 4);
  memcpy(wav + 52, "JUNK", 4); gravar(wav + 56, 1, 4);
  memcpy(wav + 62, "data", 4); gravar(wav + 66, sizeof wav - CAB, 4);
  for (int i = CAB; i < (int)sizeof wav; i += N21_BLOCO) {
    gravar(wav + i, 12000, 2);
    gravar(wav + i + 4, -6000, 2);
  }
}

static void validar(void) {
  N21Faixa f = {.wav = wav};
  assert(n21validar(&f, sizeof wav) && f.quadros == FRAMES);
  for (size_t n = 0; n < sizeof wav; ++n) assert(!n21validar(&f, n));
  assert(!n21validar(&f, N21_LIMITE + 1));
  const int invalidos[] = {
    0, 4, 8, 12, 16, 20, 22, 24, 32, 34, 36, 38, 40, 44, 51, 59, 62, 66,
    CAB + 2, CAB + (BLOCOS - 1) * N21_BLOCO + 6
  };
  for (size_t i = 0; i < sizeof invalidos / sizeof *invalidos; ++i) {
    int j = invalidos[i];
    wav[j] ^= 255;
    assert(!n21validar(&f, sizeof wav));
    wav[j] ^= 255;
  }
  // Duas diferenças por byte, quatro bytes de cada lado.
  Uint8 *p = wav + CAB;
  memset(p + 8, 0x77, 4); memset(p + 12, 0xff, 4);
  n21decodificar(&f, 0);
  assert(f.pcm[1][0] == 12011 && f.pcm[1][1] == -6011);
  assert(f.pcm[2][0] == 12041 && f.pcm[2][1] == -6041);
  assert(f.pcm[8][0] == 17431);
  assert(f.pcm[N21_AMOSTRAS][0] == 12000);
  memset(p + 8, 0, 8);
  // Transição de bloco no meio de um par interpolado.
  gravar(p + N21_BLOCO, 8000, 2);
  N21Sessao s = {
    .faixa = f, .destino = -1, .ganho = N21_UM, .alvo = N21_UM,
    .pos = 2*(N21_AMOSTRAS - 1)
  };
  s.faixa.bloco = -1;
  SDL_AtomicSet(&s.nivel, 100);
  n21amostras(&s, (Uint8 *)lr, 12);
  assert(lr[0] == 12000 && lr[2] == 10000 && lr[4] == 8000);
  // O mesmo arquivo a 48 kHz sai quadro a quadro, sem interpolar.
  gravar(wav + 24, 48000, 4);
  s = (N21Sessao){
    .faixa = {.wav = wav}, .destino = -1, .ganho = N21_UM, .alvo = N21_UM,
    .pos = N21_AMOSTRAS - 1
  };
  assert(f.vezes == 2 && n21validar(&s.faixa, sizeof wav) && s.faixa.vezes == 1);
  SDL_AtomicSet(&s.nivel, 100);
  n21amostras(&s, (Uint8 *)lr, 8);
  assert(lr[0] == 12000 && lr[2] == 8000 && s.pos == N21_AMOSTRAS + 1);
  s.pos = FRAMES - 1;
  n21amostras(&s, (Uint8 *)lr, 8);
  assert(!lr[2] && s.pos == FRAMES && SDL_AtomicGet(&s.pedido) == N21_SOM_FIM);
  gravar(wav + 24, 44100, 4);
  assert(!n21validar(&s.faixa, sizeof wav));
  gravar(wav + 24, 24000, 4);
  gravar(p + N21_BLOCO, 12000, 2);
  puts("RIFF, blocos IMA e duração parcial conferidos");
}

static void emitir(N21Sessao *s, int n) {
  assert(n <= 48000);
  memset(lr, 0x7f, sizeof lr);
  n21amostras(s, (Uint8 *)lr, 4*n);
  assert(lr[2*n - 1] != 0x7f7f);
}

static void silencio(int n) {
  for (int i = 0; i < 2*n; ++i) assert(lr[i] == 0);
}

static void transicoes(void) {
  N21Sessao s = {.faixa = {.wav = wav}, .destino = -1};
  assert(n21validar(&s.faixa, sizeof wav));
  SDL_AtomicSet(&s.pedido, 1);
  SDL_AtomicSet(&s.nivel, 100);
  emitir(&s, 16000);
  assert(!lr[0] && !lr[1] && lr[31998] == 12000 && lr[31999] == -6000);
  for (int i = 1; i < 16000; ++i)
    assert(lr[2*i] >= lr[2*i-2] && lr[2*i] - lr[2*i-2] < 3);
  SDL_AtomicSet(&s.nivel, 50);
  emitir(&s, 3600);
  assert(lr[0] == 12000 && lr[7198] == 6000);
  int pos = s.pos;
  SDL_AtomicSet(&s.pausa, 1);
  emitir(&s, 1024);
  assert(lr[0] == 6000 && !lr[2046] && s.pos == pos);
  emitir(&s, 512); silencio(512);
  SDL_AtomicSet(&s.pedido, 601);
  emitir(&s, 512); silencio(512);
  assert(s.pos == 600*N21_MS);
  SDL_AtomicSet(&s.pausa, 0);
  emitir(&s, 5000);
  assert(!lr[0] && lr[9998] == 6000);
  SDL_AtomicSet(&s.pedido, 51);
  emitir(&s, 5000);
  assert(lr[0] == 6000 && lr[2*14*N21_MS] == 0 && lr[9998] == 6000);
  assert(s.pos == (50-14)*N21_MS + 5000);
  SDL_AtomicSet(&s.nivel, 0);
  emitir(&s, 5000);
  pos = s.pos;
  emitir(&s, 512); silencio(512);
  assert(s.pos == pos + 512);
  SDL_AtomicSet(&s.nivel, 100);
  emitir(&s, 5000);
  SDL_AtomicSet(&s.pedido, N21_SOM_PARAR);
  emitir(&s, 4096);
  assert(lr[0] == 12000 && !lr[8190] && SDL_AtomicGet(&s.pedido) == N21_SOM_FIM);
  emitir(&s, 512); silencio(512);

  s = (N21Sessao){.faixa = {.wav = wav}, .destino = -1};
  assert(n21validar(&s.faixa, sizeof wav));
  SDL_AtomicSet(&s.pedido, 900 + 1);
  SDL_AtomicSet(&s.nivel, 80);
  emitir(&s, 20000);
  assert(!lr[0] && lr[15000] > 0 && lr[2*350*N21_MS - 2] == 0);
  assert(s.pos == 2*FRAMES && SDL_AtomicGet(&s.pedido) == N21_SOM_FIM);
  puts("Rampas, pausa, salto, mudo, parada e fim natural conferidos");
}

static void aguardar(int estado) {
  for (int i = 0; i < 2500; ++i) {
    n21som_atualizar();
    if (n21som_estado() == estado && (estado > 0 || !n21Som.fio)) return;
    SDL_Delay(1);
  }
  fprintf(stderr, "estado %d, esperado %d, %s\n", n21som_estado(), estado, SDL_GetError());
  assert(0);
}

static void testarFio(const char *dir) {
  assert(!n21habilitado()); // driver dummy sem opt-in
  n21som_tocar(dir, 10, 50);
  assert(!n21Som.fio && n21som_estado() == 0 && n21som_cursor()<0);
  assert(!SDL_setenv("NUVIO_GUIA_AUDIO", "1", 1));
  n21som_tocar(NULL, 0, 10);
  assert(n21som_estado() == -1);
  n21som_tocar("caminho-inexistente", 0, 10);
  aguardar(-1);
  assert(!SDL_GetCurrentAudioDriver());

  // Outro cliente inicializou o driver diretamente. Não o reiniciar.
  assert(!SDL_AudioInit("dummy"));
  SDL_AudioSpec spec = {0};
  spec.freq = N21_HZ; spec.channels = 2; spec.format = AUDIO_S16SYS; spec.samples = 512;
  SDL_AudioDeviceID outro = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
  assert(outro);
  n21som_tocar(dir, 0, 10);
#ifdef NV_TPK
  aguardar(-1);
#else
  // Com o subsistema compartilhado, o SDL pode conceder uma segunda saída.
  for (int i = 0; i < 2500 && n21som_estado() == 1; ++i) SDL_Delay(1);
  assert(n21som_estado() == -1 || n21som_estado() == 2);
  n21som_parar();
  aguardar(0);
#endif
  assert(SDL_GetAudioDeviceStatus(outro) == SDL_AUDIO_PAUSED);
  SDL_CloseAudioDevice(outro);
  SDL_AudioQuit();

  n21som_tocar(dir, 0, 10);
  n21som_parar(); // cancelamento durante a abertura
  n21som_tocar(dir, 0, 10);
  n21som_parar(); // saiu da tela com uma reabertura pendente
  aguardar(0);
  for (int i = 0; i < 10; ++i) n21som_atualizar();
  assert(!n21Som.fio && !n21Som.fila && !SDL_GetCurrentAudioDriver());
  n21som_tocar(dir, 1000, -10);
  n21som_pausar(1);
  n21som_saltar(INT_MIN);
  n21som_nivel(150);
  aguardar(2);
  assert(!strcmp(SDL_GetCurrentAudioDriver(), "dummy"));
  assert(SDL_AtomicGet(&n21Som.atual.nivel) == 100);
  assert(n21som_cursor()<0);
  SDL_Delay(40);
  n21som_pausar(0);
  for (int i = 0; i < 500; ++i) {
    n21som_saltar(i);
    n21som_nivel(i % 200);
    n21som_pausar(i & 1);
    if (i % 50 == 0) SDL_Delay(3);
  }
  n21som_tocar(dir, 0, 10);
  aguardar(2);
  n21som_parar();
  assert(n21som_estado() == 0);
  n21som_tocar(dir, 300, 10);
  n21som_saltar(1150);
  aguardar(2);
  aguardar(0); // fim natural
  assert(!SDL_GetCurrentAudioDriver());
  // O comando de voltar chegou logo após o último bloco e antes de a
  // interface recolher o fio. O mesmo pedido deve reabrir a saída.
  n21som_tocar(dir, 1150, 10);
  aguardar(2);
  for (int i=0;i<2500 && SDL_AtomicGet(&n21Som.atual.pedido)!=N21_SOM_FIM;i++) SDL_Delay(1);
  assert(n21Som.fio && SDL_AtomicGet(&n21Som.atual.pedido)==N21_SOM_FIM);
  n21som_tocar(dir,0,80);
  aguardar(2);
  for (int i=0;i<500 && n21som_cursor()<=0;i++) SDL_Delay(1);
  assert(n21som_cursor()>0 && SDL_AtomicGet(&n21Som.atual.nivel)==80);
  n21som_tocar(dir, INT_MAX, 10);
  aguardar(0);
  for (int i = 0; i < 20; ++i) {
    n21som_tocar(dir, 0, 50);
    n21som_parar();
  }
  n21som_tocar(dir, 0, 50);
  aguardar(2);
  assert(!SDL_setenv("NUVIO_GUIA_AUDIO", "0", 1));
  n21som_tocar(dir, 0, 50);
  aguardar(0);
  n21som_liberar();
  assert(!n21Som.fio && !SDL_GetCurrentAudioDriver());
  puts("Saída dummy, ausência, fila, outro cliente, cancelamento e reabertura conferidos");
}

// Exercita o WAV empacotado em memória, sem abrir qualquer dispositivo.
static void producao(const char *caminho, int blocos, int tempo) {
  N21Sessao s = {.destino = -1};
  assert(n21ler(&s.faixa, caminho));
  assert(s.faixa.quadros * s.faixa.vezes == tempo * blocos * N21_HZ);
  SDL_AtomicSet(&s.pedido, 1);
  SDL_AtomicSet(&s.nivel, 100);
  int pico = 0;
  for (int cap = 0; cap < blocos; ++cap) {
    int maximo = 0;
    for (int segundo = 0; segundo < tempo; ++segundo) {
      emitir(&s, N21_HZ);
      if (!cap && !segundo) assert(!lr[0] && !lr[1]);
      for (int i = 0; i < 2*N21_HZ; ++i)
        if (abs(lr[i]) > maximo) maximo = abs(lr[i]);
    }
    assert(maximo > 100 && s.pos == (cap + 1)*tempo*N21_HZ);
    assert(SDL_AtomicGet(&s.cursor)==1+(cap+1)*tempo*1000);
    if (maximo > pico) pico = maximo;
  }
  assert(!lr[2*N21_HZ - 2] && !lr[2*N21_HZ - 1]);
  emitir(&s, 512); silencio(512);
  assert(SDL_AtomicGet(&s.pedido) == N21_SOM_FIM);
  assert(!SDL_GetCurrentAudioDriver());
  free(s.faixa.wav);
  printf("Produção conferida em memória, %d blocos, %d s, pico %d\n", blocos, tempo*blocos, pico);
}

// A apresentação e o capítulo avulso têm arquivos e relógios diferentes.
// Exercite trocas na fila, durante uma pausa e no meio de outra abertura.
static void testarTrocas(void) {
  assert(!SDL_setenv("NUVIO_GUIA_AUDIO","1",1));
  for (int i=0; i<6; i++) {
    int curta=!(i&1),ms=curta?42100:72400;
    n21som_faixa("deploy/app/art",ms,79,curta);
    if (i==2 || i==3) {
      n21som_faixa("deploy/app/art",20,79,!curta);
      n21som_faixa("deploy/app/art",ms,79,curta);
    }
    aguardar(2);
    int pos=-1;
    for (int j=0;j<2500 && (pos=n21som_cursor())<ms;++j) SDL_Delay(1);
    assert(pos>=ms && pos<ms+1800);
    assert(strstr(n21Som.atual.caminho,curta?"ritmo21/aurora.wav":"ritmo21/amanhecer.wav"));
    assert(n21Som.fio && !n21Som.fila && !strcmp(SDL_GetCurrentAudioDriver(),"dummy"));
    if (i%3==0) {
      n21som_pausar(1);
      assert(n21som_cursor()==-1);
    }
  }
  n21som_parar();
  aguardar(0);
  n21som_liberar();
  assert(!atomic_load(&nvSomInterfaceReservado) && !SDL_GetCurrentAudioDriver());
  puts("Aurora e Amanhecer trocam de arquivo e de posição no mesmo driver");
}

static void revezamento(const char *dir) {
  assert(!SDL_setenv("NUVIO_GUIA_AUDIO", "1", 1));
  for (int rodada=0; rodada<3; ++rodada) {
    n21som_tocar(dir,0,80);
    aguardar(2);
    assert(player_som_platina_preparar()==0 && !platSom.fio);
    SDL_Delay(45);
    n21som_parar();
    int pedido=0;
    for (int i=0;i<2500 && !pedido;i++) {
      n21som_atualizar();
      pedido=player_som_platina_preparar();
      if (!pedido) SDL_Delay(1);
    }
    assert(pedido==1);
    for (int i=0;i<2500 && !player_som_platina_pronto();i++) SDL_Delay(1);
    assert(player_som_platina_pronto());
    n21som_atualizar();
    n21som_tocar(dir,110,65);
    assert(!n21Som.fio && n21Som.fila && n21som_estado()==1);
    if (rodada==1) {
      n21som_parar();
      assert(!n21Som.fila && player_som_platina_pronto());
      n21som_tocar(dir,120,60);
    }
    player_som_platina_liberar();
    aguardar(2);
    n21som_liberar();
    player_som_platina_encerrar();
    assert(!atomic_load(&nvSomInterfaceReservado));
    assert(!SDL_GetCurrentAudioDriver());
  }
  puts("Guia e Platina alternam sem disputar o driver, inclusive na cauda da saída");
}

int main(int argc, char **argv) {
  assert(argc == 3 || argc == 4);
  assert(!SDL_setenv("SDL_AUDIODRIVER", "dummy", 1));
  assert(!SDL_setenv("NUVIO_GUIA_AUDIO", "", 1));
  assert(!SDL_Init(0));
  criar();
  validar();
  transicoes();
  if (argc == 4) {
    producao(argv[3],8,12);
    producao("deploy/app/art/ritmo21/aurora.wav",18,3); // acaba com o filme, aos 54 s
  }
  FILE *arquivo = fopen(argv[2], "wb");
  assert(arquivo && fwrite(wav, 1, sizeof wav, arquivo) == sizeof wav);
  assert(!fclose(arquivo));
  testarFio(argv[1]);
  revezamento(argv[1]);
  if (argc==4) testarTrocas();
  SDL_Quit();
  return 0;
}
