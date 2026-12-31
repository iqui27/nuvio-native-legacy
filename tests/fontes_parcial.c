// #221: "apertar Play leva 20-25 s ate as fontes". A folha enche a cada addon
// que responde e a escolha automatica nao espera o mais lento.
//
// app.c, addons.c, rede.c e streams.c REAIS, contra um servidor HTTP local de addons
// falsos com latencias diferentes (tests/fontes_parcial.sh o sobe):
//   ordem de instalacao  nome    resposta
//   0                    Lento   1,5 s, uma 4K
//   1                    Rapido  0,4 s, duas 1080p
//   2                    Quebrado  HTTP 500 na hora (e na segunda chance)
//   3                    Tardio  3 s, uma 720p
// O que se prova:
//   - as fontes do Rapido entram antes do Lento responder, e o que falta e
//     dito pelo nome (addons_faltam);
//   - quando o Lento chega, ele vai para CIMA na exibicao (ordem dos addons) e
//     os indices de quem ja estava nao mudam; o cartao em foco na folha
//     continua o mesmo;
//   - a escolha automatica: 1080p nao basta antes do prazo; o prazo libera; a
//     4K libera; "Primeira da lista" espera o addon instalado antes; a fonte
//     lembrada num addon que falta segura ate ele responder;
//   - no fim a lista NAO e substituida (mesmos indices, nada perdido).
//   - com recuperacao, a decisao de app.c libera antes da ultima resposta.
//     O verificador HTTP escolhe a mesma rota com a lista parcial e completa.
//   - com --quadro, mede ate o FFmpeg entregar um quadro YUV completo em
//     cada rota e confere todos os bytes contra o primeiro quadro local.
// Com um diretorio como argumento grava capturas BMP da folha enchendo.
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include "addons.h"
#include "streams.h"
#include "ajustes.h"
#include "fonteauto.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "badges.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <errno.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

static SDL_Window *janela;

static void captura(const char *dir, const char *nome) {
  char cam[700];
  int q;
  if (!janela) return;
  snprintf(cam, sizeof cam, "%s/%s.bmp", dir, nome);
  // A folha anima a entrada; alguns quadros ate assentar.
  for (q = 0; q < 40; q++) {
    SDL_PumpEvents();
    txt_novo_quadro();
    tex_novo_quadro();
    tex_bombear(6);
    stream_folha_atualizar(1.0f / 60.0f, SDL_GetTicks());
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    stream_folha_desenhar(SDL_GetTicks());
    if (q == 39) {
      unsigned char *pix = malloc(1920 * 1080 * 4);
      SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 1920, 1080, 32, SDL_PIXELFORMAT_ABGR8888);
      int y;
      assert(pix && s);
      glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, pix);
      for (y = 0; y < 1080; y++)
        memcpy((char *)s->pixels + y * s->pitch, pix + (1079 - y) * 1920 * 4, 1920 * 4);
      assert(SDL_SaveBMP(s, cam) == 0);
      SDL_FreeSurface(s); free(pix);
    }
    SDL_GL_SwapWindow(janela);
  }
  printf("captura: %s\n", cam);
}

static void tecla(SDL_Keycode k) {
  SDL_Event e = { 0 };
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  stream_folha_evento(&e);
  e.type = SDL_KEYUP;
  stream_folha_evento(&e);
}

// Espera (drenando como o laco do app) ate `cond` ou `ms`.
static Uint32 t0;
#define ESPERA(cond, ms) do { Uint32 _l = SDL_GetTicks() + (ms); \
  while (!(cond) && SDL_GetTicks() < _l) { addons_estado(); \
    stream_folha_atualizar(1.0f / 60.0f, SDL_GetTicks()); SDL_Delay(5); } } while (0)

static int indiceDe(const char *prov, int k) {
  int i, j = 0;
  for (i = 0; i < stream_n(); i++)
    if (!strcmp(stream_item(i)->provedor, prov) && j++ == k) return i;
  return -1;
}

static void ajustes(const char *dir, int primeira) {
  char cam[600];
  FILE *f;
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dir);
  f = fopen(cam, "w"); assert(f);
  // fonteAutoLocal 0 = Melhor fonte; qualidade Automatica; espera 5 s.
  fprintf(f, "idioma 0\nselected_theme 2\nescolherFonteManual 1\nfonteAutoLocal %d\nfontePrazoLocal 1\n", primeira);
  fclose(f);
  ajustes_dir(dir);
}

typedef struct {
  int indice, servico;
  char url[NV_MEDIA_URL_MAX];
} RotaConferida;

// A mesma copia e verificacao do worker de Play, sincronas neste teste.
// No modo rapido, o servidor retorna cabecalhos HTTP e bytes sinteticos.
static void conferirRota(RotaConferida *saida, const char *caminho) {
  FonteFalhaSessao *worker = fontefalha_sessao_clonar(fonteFalha);
  assert(worker && !fontefalha_tentativas(worker));
  assert(stream_falha_verificar(worker, fonteFalhaLista, -1, NULL, NULL,
                               &saida->indice, &saida->servico, saida->url,
                               sizeof saida->url) == FONTEFALHA_PROXIMA);
  assert(fontefalha_tentativas(worker) == 1);
  assert(saida->servico == FONTEFALHA_DIRETA && strstr(saida->url, caminho));
  fontefalha_sessao_liberar(worker);
}

enum { QUADRO_BYTES = 3840 * 2160 * 3 / 2 }; // YUV420p, 8 bits
static unsigned char *referencia;
typedef struct {
  pthread_t fio;
  char url[160];
  Uint32 verificada, inicio, criado, primeiros, quadro;
} Decodificacao;

static void lerReferencia(const char *caminho) {
  FILE *arq = fopen(caminho, "rb");
  referencia = malloc(QUADRO_BYTES);
  assert(arq && referencia);
  assert(fread(referencia, 1, QUADRO_BYTES, arq) == QUADRO_BYTES);
  assert(fgetc(arq) == EOF && !ferror(arq));
  fclose(arq);
}

// Um processo por braco. O instante final inclui a inicializacao do FFmpeg,
// HTTP, demux, decode e a entrega integral do quadro pelo pipe. A comparacao
// e o encerramento do processo ocorrem depois desse instante. Nao ha tela.
static void *decodificar(void *arg) {
  Decodificacao *d = arg;
  unsigned char *quadro = malloc(QUADRO_BYTES);
  int canal[2], estado;
  pid_t filho, aguardado;
  posix_spawn_file_actions_t acoes;
  char *args[] = {
    "ffmpeg", "-nostdin", "-v", "error", "-protocol_whitelist", "http,tcp",
    "-rw_timeout", "5000000", "-seekable", "1", "-threads", "1", "-i", d->url,
    "-map", "0:v:0", "-an", "-frames:v", "1", "-pix_fmt", "yuv420p",
    "-threads", "1", "-f", "rawvideo", "pipe:1", NULL
  };
  assert(quadro && !pipe(canal));
  assert(!posix_spawn_file_actions_init(&acoes));
  assert(!posix_spawn_file_actions_addclose(&acoes, canal[0]));
  assert(!posix_spawn_file_actions_adddup2(&acoes, canal[1], STDOUT_FILENO));
  assert(!posix_spawn_file_actions_addclose(&acoes, canal[1]));
  d->inicio = SDL_GetTicks() - t0;
  assert(!posix_spawnp(&filho, args[0], &acoes, NULL, args, environ));
  d->criado = SDL_GetTicks() - t0;
  posix_spawn_file_actions_destroy(&acoes);
  close(canal[1]);
  FILE *f = fdopen(canal[0], "rb");
  assert(f);
  // Primeiros bytes do YUV no pipe. Inclui inicializacao, a requisicao
  // HTTP e o decode. Distingue espera por imagem do custo de transferi-la.
  size_t n = fread(quadro, 1, 4096, f);
  d->primeiros = SDL_GetTicks() - t0;
  assert(n == 4096);
  n += fread(quadro + n, 1, QUADRO_BYTES - n, f);
  d->quadro = SDL_GetTicks() - t0;
  int fim = fgetc(f) == EOF && !ferror(f);
  fclose(f);
  do { aguardado = waitpid(filho, &estado, 0); } while (aguardado < 0 && errno == EINTR);
  assert(aguardado == filho && WIFEXITED(estado) && !WEXITSTATUS(estado));
  assert(n == QUADRO_BYTES && fim && !memcmp(quadro, referencia, n));
  free(quadro);
  return NULL;
}

static void iniciarQuadro(Decodificacao *d, const RotaConferida *rota) {
  d->verificada = SDL_GetTicks() - t0;
  snprintf(d->url, sizeof d->url, "http://127.0.0.1:%s/midia/Lento/0.mp4", getenv("NV_PORTA"));
  assert(!strcmp(rota->url, d->url));
  assert(!pthread_create(&d->fio, NULL, decodificar, d));
}

static void conferirQuadro(Decodificacao *d, const char *modo, Uint32 decisao) {
  assert(!pthread_join(d->fio, NULL));
  printf("quadro_decodificado: modo=%s decisao_ms=%u verificacao_ms=%u spawn_ms=%u "
         "ffmpeg_ate_quadro_ms=%u busca_ate_quadro_ms=%u bytes_iguais=%d "
         "ffmpeg_ate_4kib_ms=%u restante_yuv_ms=%u\n",
         modo, decisao, d->verificada - decisao, d->criado - d->inicio,
         d->quadro - d->inicio, d->quadro, QUADRO_BYTES, d->primeiros - d->inicio,
         d->quadro - d->primeiros);
}

int main(int argc, char **argv) {
  const char *porta = getenv("NV_PORTA");
  const char *dados = getenv("NUVIO_DADOS");
  const char *shots = argc > 1 ? argv[1] : NULL;
  AddonRemoto a[4];
  char nomes[256];
  int i, iA0, iA1, iL, falta, escolhida, focado;
  Uint32 tPrimeira, tLento, tFim;
  Uint32 tDecisao;
  FonteFalhaSessao *previa = NULL;
  RotaConferida parcial, completa;
  Decodificacao antecipada, controle;
  const char *yuv = getenv("NV_QUADRO_YUV");
  const char *midia = yuv ? "/midia/Lento/0.mp4" : "/midia/Lento/0.mkv";
  CatItem titulo = { .imdb = "tt0000221", .tipo = "movie", .titulo = "Teste #221" };
  assert(porta && dados);
  if (yuv) lerReferencia(yuv);
  ajustes(dados, 0);
  assert(!ajustes_fonte_manual() && ajustes_fonte_prazo_ms() == 5000);

  if (shots) {
    SDL_GLContext gl;
    assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
    IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef NV_LINUX_DESKTOP
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
    janela = SDL_CreateWindow("Nuvio: fontes chegando", SDL_WINDOWPOS_CENTERED,
                              SDL_WINDOWPOS_CENTERED, 1920, 1080,
                              SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
    assert(janela);
    gl = SDL_GL_CreateContext(janela); assert(gl);
    SDL_GL_SetSwapInterval(0);
    glViewport(0, 0, 1920, 1080);
    gfx_tamanho_alvo(1920, 1080);
    assert(gfx_iniciar());
    assert(txt_iniciar("deploy/app", 1));
    tex_iniciar(64);
    gfx_icones_dir("deploy/app/art");
    badges_carregar("deploy/app/art");
  } else assert(SDL_Init(SDL_INIT_TIMER) == 0);
  rede_preparar();
  cat_definir(&titulo, 1);
  assert(fontefalha_definir_addons(1) && fontefalha_ativa());

  memset(a, 0, sizeof a);
  { const char *nm[4] = { "Lento", "Rapido", "Quebrado", "Tardio" };
    for (i = 0; i < 4; i++) {
      snprintf(a[i].nome, sizeof a[i].nome, "%s", nm[i]);
      snprintf(a[i].url, sizeof a[i].url, "http://127.0.0.1:%s/%s/manifest.json", porta, nm[i]);
      a[i].ativo = 1;
    } }
  assert(addons_definir_lista(a, 4) == 1);

  // ---- 1. a lista enche aos poucos -------------------------------------
  t0 = SDL_GetTicks();
  stream_definir_alvo("tt0000221");
  addons_buscar("tt0000221", "movie");
  stream_folha_contexto("Teste #221");
  stream_folha_abrir();
  if (shots) captura(shots, "1-vazia-buscando");
  ESPERA(stream_n() >= 2, 3000);
  tPrimeira = SDL_GetTicks() - t0;
  assert(stream_n() == 2);
  assert(addons_estado() == ADD_BUSCANDO && addons_busca_parcial());
  falta = addons_faltam(nomes, sizeof nomes);
  printf("primeiras fontes aos %u ms; faltam %d: %s\n", tPrimeira, falta, nomes);
  assert(tPrimeira < 1200);
  assert(falta >= 2 && strstr(nomes, "Lento") && strstr(nomes, "Tardio"));
  { AddonAba abas[8]; int nab = addons_parcial_abas(abas, 8), buscando = 0;
    assert(nab >= 3);
    for (i = 0; i < nab; i++) if (abas[i].estado == ADDON_ABA_BUSCANDO) buscando++;
    assert(buscando >= 2);
    puts("ok  abas parciais: quem ainda nao respondeu aparece buscando"); }
  iA0 = indiceDe("Rapido", 0); iA1 = indiceDe("Rapido", 1);
  assert(iA0 == 0 && iA1 == 1);

  // Escolha automatica com so 1080p: nao e "boa" (teto automatico = 4K).
  assert(!stream_auto_pode_decidir(-1, 0, 0, 0));
  assert(!decisaoParcialPronta(&previa) && !previa);
  assert(stream_auto_pode_decidir(-1, 0, 1, 0));          // o prazo libera
  assert(!stream_auto_pode_decidir(-1, 1, 1, 0));         // lembrada pendente segura
  assert(stream_auto_pode_decidir(1, 1, 0, 0));           // lembrada presente vai
  puts("ok  com so as 1080p: espera o prazo; a lembrada pendente segura; a presente vai");

  // A pessoa desce ate a SEGUNDA linha antes de o Lento chegar. A folha abre
  // com o foco na linha 0, que e a "Melhor para esta TV": entre as duas 1080p
  // do Rapido, a BluRay vence a WEB-DL pela evidencia de qualidade
  // (fontenota.h), entao a linha 1 e a WEB-DL.
  assert(stream_automatico() == iA1);
  focado = iA0;
  tecla(SDLK_DOWN);
  ESPERA(0, 50);
  if (shots) {
    tecla(SDLK_RIGHT);
    captura(shots, "2-rapido-chegou");
    tecla(SDLK_RIGHT);
    captura(shots, "2b-lento-buscando");
    tecla(SDLK_LEFT);
  }

  // ---- 2. o Lento chega: entra em cima, ninguem muda de indice -----------
  // A cada passagem pela UI, a 1080p continua esperando a 4K prioritaria.
  ESPERA(stream_n() >= 3 || decisaoParcialPronta(&previa), 4000);
  assert(!previa);
  tLento = SDL_GetTicks() - t0;
  assert(stream_n() == 3);
  iL = indiceDe("Lento", 0);
  assert(iL == 2 && indiceDe("Rapido", 0) == 0 && indiceDe("Rapido", 1) == 1);
  assert(stream_ordem_addon(iL) == 0 && stream_ordem_addon(0) == 1);
  printf("Lento (4K) aos %u ms, no indice %d, exibido primeiro\n", tLento, iL);
  // Automatico: a 4K (Lento) e a escolhida e ja e "boa".
  assert(stream_automatico() == iL);
  assert(stream_auto_pode_decidir(-1, 0, 0, 0));
  ESPERA(decisaoParcialPronta(&previa), 1000);
  tDecisao = SDL_GetTicks() - t0;
  assert(fontefalha_lista_parcial(previa) && addons_busca_parcial());
  assert(adotarPoliticaFonte(previa, -1));
  previa = NULL;
  assert(!politicaPodeRetomar());
  conferirRota(&parcial, midia);
  assert(parcial.indice == iL && stream_item(parcial.indice)->altura == 2160);
  if (yuv) iniciarQuadro(&antecipada, &parcial);
  if (shots) captura(shots, "3-lento-chegou-foco-parado");
  // O foco nao pulou: OK escolhe a mesma fonte (a segunda do Rapido).
  tecla(SDLK_RETURN);
  assert(stream_folha_escolheu(&escolhida) && escolhida == focado);
  puts("ok  o Lento entrou acima, o cartao em foco continuou o mesmo");

  // ---- 3. "Primeira da lista": espera quem foi instalado antes -----------
  ajustes(dados, 1);
  assert(ajustes_fonte_primeira());
  // Com o Lento ja na lista, a primeira (dele) nao muda mais.
  assert(stream_auto_pode_decidir(-1, 0, 0, 0));
  ajustes(dados, 0);

  // ---- 4. fim: nada substituido ------------------------------------------
  ESPERA(addons_estado() != ADD_BUSCANDO, 8000);
  tFim = SDL_GetTicks() - t0;
  assert(addons_estado() == ADD_PRONTO);
  assert(!addons_busca_parcial() && addons_faltam(NULL, 0) == 0);
  assert(stream_n() == 4);
  assert(indiceDe("Rapido", 1) == 1 && indiceDe("Lento", 0) == 2 && indiceDe("Tardio", 0) == 3);
  printf("busca completa aos %u ms (a lista ja tinha fontes desde %u ms)\n", tFim, tPrimeira);
  assert(tFim > 2500);
  // A regra anterior com recuperacao esperava a coleta inteira. Recriar a
  // politica sem a previa para comparar o mesmo lote, alvo e preferencias.
  assert(tDecisao >= tLento && tDecisao < tFim);
  assert(politicaPodeRetomar() && !fontefalha_lista_parcial(fonteFalha));
  assert(fontefalha_ativa() && iniciarPoliticaFonte(-1, 0));
  conferirRota(&completa, midia);
  assert(completa.indice == parcial.indice && completa.servico == parcial.servico);
  assert(!strcmp(completa.url, parcial.url));
  if (yuv) {
    // Nenhum join no caminho ate a decisao com a coleta encerrada.
    iniciarQuadro(&controle, &completa);
    conferirQuadro(&antecipada, "antecipado", tDecisao);
    conferirQuadro(&controle, "completo", tFim);
    printf("busca_ate_quadro: antecipado_ms=%u completo_ms=%u diferenca_ms=%d "
           "indice=%d tamanho=3840x2160 fps=24 quadro=0\n",
           antecipada.quadro, controle.quadro, (int)controle.quadro - (int)antecipada.quadro,
           parcial.indice);
    free(referencia);
  }
  printf("recuperacao: decisao_ms=%u coleta_ms=%u diferenca_ms=%u indice=%d altura=%d\n",
         tDecisao, tFim, tFim - tDecisao, parcial.indice, stream_item(parcial.indice)->altura);
  fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  stream_folha_abrir();
  if (shots) captura(shots, "4-completa");
  puts("ok  fim da busca nao troca a lista: indices e fontes preservados");

  // ---- 5. "Primeira da lista" com o addon da frente lento ---------------
  ajustes(dados, 1);
  // A pessoa pos o Tardio em primeiro na recuperacao. A fila comum pode
  // decidir antes dele, mas a recuperacao precisa esperar essa prioridade.
  const char *chaves[] = { stream_item(iL)->addonChave, stream_item(3)->addonChave };
  fontefalha_addons_registrar(chaves, 2);
  assert(fontefalha_addon_mover(chaves[1], -1));
  assert(fontefalha_addon_posicao(chaves[1]) == 0);
  strcpy(titulo.imdb, "tt0000222");
  cat_definir(&titulo, 1);
  stream_definir_alvo(titulo.imdb);
  addons_buscar(titulo.imdb, "movie");
  ESPERA(stream_n() >= 2, 3000);
  assert(stream_n() == 2 && addons_busca_parcial());
  assert(!stream_auto_pode_decidir(-1, 0, 0, 0));          // o Lento (antes) falta
  ESPERA(stream_n() >= 3, 4000);
  assert(stream_auto_pode_decidir(-1, 0, 0, 0));
  assert(stream_n() == 3 && addons_busca_parcial() && !decisaoParcialPronta(&previa));
  puts("ok  Primeira da lista espera o addon instalado antes, nao o de depois");
  ESPERA(addons_estado() != ADD_BUSCANDO, 8000);
  assert(addons_estado() == ADD_PRONTO && stream_n() == 4);
  assert(iniciarPoliticaFonte(-1, 0));
  conferirRota(&completa, "/midia/Tardio/0.mkv");
  assert(completa.indice == indiceDe("Tardio", 0));
  fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  puts("ok  recuperacao esperou o Tardio na prioridade configurada");

  addons_encerrar();
  if (shots) { tex_encerrar(); txt_encerrar(); gfx_encerrar(); }
  SDL_Quit();
  puts("fontes_parcial: tudo ok");
  return 0;
}
