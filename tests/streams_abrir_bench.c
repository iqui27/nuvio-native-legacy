// Medicao de abertura da folha de fontes com N realista (#705): escala o
// numero de fontes e mede stream_folha_abrir + primeiros quadros. O txt e
// headless como no streams_folha_cache, entao o que se mede aqui e o custo
// ALGORITMICO (lacos, ordenacao, filtros, caches) — a parte que cresce com N
// independente da GPU/fonte. Crescimento superlinear = gargalo real.
#include "text.h"
#include "gfx.h"
#include <string.h>
static TxtLinha headlessLine(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l = {0}; l.w = s ? (int)strlen(s) * 8 : 0; l.h = 24; return l;
}
static TxtLinha headlessCut(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  TxtLinha l = headlessLine(e, s, r, g, b, a); if (l.w > w) l.w = w; return l;
}
static float headlessBlock(TxtEstilo e, const char *s, int r, int g, int b,
    float x, float y, float w, float leading, float a, int lines) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; (void)lines;
  return s && *s ? leading : 0;
}
#define txt_linha headlessLine
#define txt_linha_corta headlessCut
#define txt_bloco headlessBlock
#define txt_bloco_corta headlessBlock
#define txt_desenhar_alpha(...) ((void)0)
#define txt_desenhar_tom(...) ((void)0)
#define txt_tracking(e,s,r,g,b,x,y,a,t) ((float)strlen(s) * 8)
#define gfx_recorte(...) ((void)0)
#define gfx_sem_recorte() ((void)0)
#define txt_linha_bruta headlessLine
#define txt_linha_corta_bruta headlessCut
static GfxRecorteAnt headlessClip(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0};
}
#define gfx_recorte_dentro headlessClip
#define gfx_recorte_voltar(...) ((void)0)
#include "addons.h"
static unsigned addonRevision;
static unsigned testAddonRevision(void) { return addons_parcial_rev() + addonRevision; }
#define addons_parcial_rev testAddonRevision
#include "../src/streams.c"
#include "dados.h"
#include <assert.h>
#include <unistd.h>
#include <time.h>

static double agoraMs(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec * 1000.0 + ts.tv_nsec / 1e6;
}

static Stream *fontesSinteticas(int total) {
  Stream *fontes = calloc((size_t)total, sizeof *fontes);
  assert(fontes);
  const char *nomes[] = { "AIOStreams", "Torrentio", "Comet", "MediaFusion" };
  const char *quals[] = { "2160p", "1080p", "720p" };
  for (int i = 0; i < total; i++) {
    Stream *s = &fontes[i];
    s->altura = i % 3 == 0 ? 2160 : i % 3 == 1 ? 1080 : 720;
    s->mp4 = 1; s->fileIdx = -1;
    s->tamanhoMB = 2000 + (i * 137) % 60000;
    snprintf(s->url, sizeof s->url, "https://fixture.invalid/%d.mp4", i);
    snprintf(s->provedor, sizeof s->provedor, "%s", nomes[i % 4]);
    snprintf(s->rotulo, sizeof s->rotulo, "%s %s BluRay REMUX HEVC %d", nomes[i % 4], quals[i % 3], i);
    // Descricao longa realista: nome de release com grupos/codec, como vem do addon.
    snprintf(s->descricao, sizeof s->descricao,
             "Movie.Name.2024.%s.BluRay.REMUX.AVC.DTS-HD.MA.7.1.Atmos-GRUPO%d "
             "seeders=%d size=%.1fGB", quals[i % 3], i % 17, 50 + i % 900, s->tamanhoMB / 1024.0);
    snprintf(s->infoHash, sizeof s->infoHash, "%040x", i * 2654435761u);
  }
  return fontes;
}

static int modoTexto = 1;
static void settings(const char *dir) {
  char path[700]; snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  FILE *f = fopen(path, "w"); assert(f);
  fprintf(f, "fonteTextoLocal %d\nfonteOrdemLocal 0\nvidroLocal 0\n", modoTexto);  // texto do addon LIGADO: o caminho pesado
  fclose(f); ajustes_dir(dir);
}

int main(int argc, char **argv) {
  if (argc > 1 && !strcmp(argv[1], "loop")) {
    if (argc > 2) modoTexto = atoi(argv[2]);
    char dir2[] = "/tmp/nuvio-bench705l-XXXXXX";
    assert(mkdtemp(dir2)); assert(!setenv("NUVIO_DADOS", dir2, 1));
    dados_iniciar(dir2); settings(dir2);
    gfx_opacidade_grupo = 0;
    assert(!SDL_Init(SDL_INIT_TIMER));
    stream_definir_alvo("tt0021210");
    Stream *fontes = fontesSinteticas(400);
    for (;;) {
      stream_definir_lista(fontes, 400);
      stream_folha_abrir();
      anim = 1;
      txt_novo_quadro(); stream_folha_desenhar(SDL_GetTicks());
      stream_definir_lista(NULL, 0);
    }
    return 0;
  }
  if (argc > 1) modoTexto = atoi(argv[1]);
  char dir[] = "/tmp/nuvio-bench705-XXXXXX";
  assert(mkdtemp(dir)); assert(!setenv("NUVIO_DADOS", dir, 1));
  dados_iniciar(dir); settings(dir);
  gfx_opacidade_grupo = 0;
  assert(!SDL_Init(SDL_INIT_TIMER));
  stream_definir_alvo("tt0021210");

  int falhou = 0;
  double anterior = 0;
  printf("%8s %12s %12s %10s\n", "fontes", "abrir(ms)", "quadro(ms)", "razao");
  int escala[] = { 100, 200, 400, 800 };
  for (int e = 0; e < 4; e++) {
    int total = escala[e];
    Stream *fontes = fontesSinteticas(total);
    stream_definir_lista(fontes, total);
    free(fontes);

    double t0 = agoraMs();
    stream_folha_abrir();
    double t1 = agoraMs();
    anim = 1;
    for (int i = 0; i < 3; i++) { txt_novo_quadro(); stream_folha_desenhar(SDL_GetTicks()); }
    double t2 = agoraMs();
    for (int i = 0; i < 30; i++) { txt_novo_quadro(); stream_folha_desenhar(SDL_GetTicks() + i); }
    double t3 = agoraMs();
    double abrir = t1 - t0, quadro = (t3 - t2) / 30;
    printf("%8d %12.2f %12.3f %10s\n", total, abrir, quadro,
           anterior > 0 ? "" : "");
    if (anterior > 0) {
      double razao = abrir / anterior;
      printf("         abrir escala x%.2f para x2 fontes\n", razao);
      if (razao > 3.2) {
        printf("FAIL: custo de abertura cresce superlinear (x%.2f por dobro de fontes)\n", razao);
        falhou = 1;
      }
    }
    anterior = abrir;
    stream_definir_lista(NULL, 0);
  }
  stream_definir_lista(NULL, 0);
  SDL_Quit();
  if (!falhou) puts("PASS streams_abrir_bench");
  return falhou;
}
