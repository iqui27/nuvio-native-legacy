// Folha de Fontes sobre o filme, com 20 fontes e 9 addons como na TCL. Conta
// quantas vezes o quadro parado monta a chave completa da folha: era uma por
// pergunta (~90), e e o que segurava a TV em 50-55 fps.
#include "fontefalha.h"
static int chaves;   // fontefalha_config so e lida ao montar a chave completa
#define fontefalha_config(c) (chaves++, fontefalha_config(c))
#include "../src/streams.c"
#undef fontefalha_config
#include "video.h"
#include "badges.h"
#include "plrilha.h"
#include "episodios.h"
#include "faixas.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

static GLuint fbo, fboTex;
static Uint32 relogio = 100000;
static VideoSimulacao sim;
static void quadros(int k) {
  while (k-- > 0) {
    relogio += 16;
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    player_atualizar(1.f / 60, relogio);
    stream_folha_atualizar(1.f / 60, relogio); faixas_atualizar(1.f / 60, relogio);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 1920, 1080);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    player_desenhar(relogio);
    stream_folha_desenhar(relogio);
    faixas_desenhar(relogio);
    plrilha_desenhar(relogio);
  }
}
static void salvar(const char *dir, const char *id) {
  static unsigned char px[1920 * 1080 * 4];
  char nome[700];
  FILE *f;
  glFinish(); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, px);
  snprintf(nome, sizeof nome, "%s/%s.ppm", dir, id);
  f = fopen(nome, "wb"); assert(f);
  fprintf(f, "P6\n1920 1080\n255\n");
  for (int y = 1079; y >= 0; y--) for (int x = 0; x < 1920; x++) fwrite(px + ((size_t)y * 1920 + x) * 4, 1, 3, f);
  fclose(f);
}
static void tecla(SDL_Keycode k, int q) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; stream_folha_evento(&e);
  e.type = SDL_KEYUP; stream_folha_evento(&e);
  quadros(q);
}
static Stream v[20];
static void montarLista(void) {
  static const char *const NOMES[5] = {
    "The Invite 2026 UHD BluRay 1080p DDP 5 1 DoVi HDR10  x265-SM737.mkv",
    "The.Invite.Il.Piacere.e.Tutto.Nostro.2026.ITA-ENG.Bluray.2160p.HEVC.HDR.x265-CYBERNETICSGROUPLONGNAME.mkv",
    "The.Invite.2026.2160p.DV.HDR.ITA-ENG.MULTI.BluRay.x265.AAC-V3SP4EV3R.mkv",
    "the.invite.2026.2160p.uhd.bluray.x265-b0mbardiers.mkv",
    "The Invite 2026 USA A24 Shop BluRay 2160p DTS-HDMA5.1 DoVi HDR10 x265 10bit HEVC MULTI SUBS-GROUPNAME.mkv" };
  static const float GB[5] = { 8.0f, 14.8f, 4.5f, 41.6f, 24.8f };
  for (int i = 0; i < 20; i++) {
    Stream *s = &v[i];
    memset(s, 0, sizeof *s);
    snprintf(s->url, sizeof s->url, "https://fixture.invalid/api/v1/debrid/playback/eyJ0eXBlIjoiZGVicmlkIiwiaGFzaCI6ImFiY2RlZjAxMjM0NTY3ODkifQ/%d/%s?t=1&n=%d", i, NOMES[i % 5], i);
    snprintf(s->arquivo, sizeof s->arquivo, "%.*s", (int)sizeof s->arquivo - 1, NOMES[i % 5]);
    snprintf(s->rotulo, sizeof s->rotulo, "2160p BluRay %d", i);
    snprintf(s->descricao, sizeof s->descricao, "HEVC DV HDR10\nDD+ 5.1\nENG\n%s", NOMES[i % 5]);
    snprintf(s->provedor, sizeof s->provedor, "AIOStreams Stable");
    snprintf(s->audioIdiomas, sizeof s->audioIdiomas, i % 2 ? "ita,eng" : "eng");
    s->altura = i < 17 ? 2160 : 1080; s->dolbyVision = i < 17; s->fileIdx = -1;
    s->tamanhoBytes = (uint64_t)(GB[i % 5] * 1073741824.0) - (uint64_t)i * 1000000;
    s->badges = badges_detectar(s->arquivo) | badges_bit("q-bluray") | badges_bit("co-x265") | badges_bit("c-51");
    s->emCache = i == 0; s->foraCache = i != 0;
  }
}
int main(int argc, char **argv) {
  const char *saida = argc > 1 ? argv[1] : NULL;
  char caminho[700];
  FILE *f;
  assert(!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER));
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifndef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  SDL_Window *w = SDL_CreateWindow("fontes", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(w && SDL_GL_CreateContext(w)); SDL_GL_SetSwapInterval(0);
  glGenTextures(1, &fboTex); glBindTexture(GL_TEXTURE_2D, fboTex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1920, 1080, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
  glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, fboTex, 0);
  gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art"); badges_carregar("deploy/app/art");
  snprintf(caminho, sizeof caminho, "%s/addons.txt", getenv("NUVIO_DADOS"));
  f = fopen(caminho, "w"); assert(f);
  for (int i = 0; i < 9; i++)
    fprintf(f, "%s%d\thttps://addon-%d.fixture.invalid/stremio/eyJpIjoiMTIzNDU2Nzg5MGFiY2RlZjEyMzQ1Njc4OTBhYmNkZWYxMjM0NTY3ODkwYWJjZGVmIn0/manifest.json\t1\t1\n",
            i ? "Addon " : "AIOStreams Stable ", i, i);
  fclose(f);
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  f = fopen(caminho, "w"); assert(f); fprintf(f, "idioma 1\nvidroLocal %s\n", getenv("FOLHA_VIDRO") ? getenv("FOLHA_VIDRO") : "0"); fclose(f);
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  addons_carregar(getenv("NUVIO_DADOS"));
  { CatItem c; memset(&c, 0, sizeof c);
    snprintf(c.tipo, sizeof c.tipo, "movie"); snprintf(c.titulo, sizeof c.titulo, "The Invite");
    snprintf(c.imdb, sizeof c.imdb, "fixture:1");
    cat_definir(&c, 1); }
  { struct tm lt; time_t t = 1766500000;
    localtime_r(&t, &lt); lt.tm_hour = 15; lt.tm_min = 43; lt.tm_sec = 0; plrilha_shot_hora(mktime(&lt)); }
  montarLista();
  stream_definir_alvo("tt0000001"); stream_definir_lista(v, 20);
  player_abrir(0, NULL); player_shot_video(1);
  memset(&sim, 0, sizeof sim);
  sim.largura = 3840; sim.altura = 2160; sim.pronto = 1; sim.pos = 350; sim.duracao = 6428; sim.legAtual = -1;
  video_simular(&sim); player_shot_estado(relogio, 350, 6428, 1, 0, 0, 0); player_shot_esconder();
  quadros(20);
  stream_folha_nome("The Invite");
  stream_folha_abrir(); quadros(90);
  for (int i = 0; i < 40; i++) { SDL_Delay(5); quadros(1); }
  assert(modoFontesF11() && modoVodCompacto() && nOrdem == 20);
  if (grupo != 1) { grupo = 1; foco = 0; quadros(60); }
  if (saida) {
    salvar(saida, "parada");
    for (int i = 0; i < 6; i++) tecla(SDLK_DOWN, 12);
    salvar(saida, "descendo"); quadros(60); salvar(saida, "linha6");
    for (int i = 0; i < 3; i++) tecla(SDLK_UP, 60);
    salvar(saida, "linha3");
    for (int i = 0; i < 10; i++) tecla(SDLK_UP, 40);
    salvar(saida, "topo");
    return 0;
  }
  chaves = 0; quadros(120);
  printf("folha parada: %d chaves completas em 120 quadros\n", chaves);
  assert(chaves > 0 && chaves <= 120 * 5);

  // Subir anda linha a linha ate a primeira.
  for (int i = 0; i < 12; i++) tecla(SDLK_DOWN, 12);
  assert(grupo == 1 && foco == 12);
  for (int i = 11; i >= 0; i--) { tecla(SDLK_UP, 12); assert(grupo == 1 && foco == i); }

#ifndef FOLHA_SO_CUSTO
  // O texto guardado de uma linha acompanha a fonte, a marca e o titulo.
  int a = ordem[2];
  char antes[192];
  assert(!strstr(vodTexto(a)->m, i18n("Reproduzindo agora")));
  stream_definir_atual(a); quadros(2);
  assert(strstr(vodTexto(a)->m, i18n("Reproduzindo agora")) && !vodTexto(a)->ponto);
  stream_definir_atual(-1); quadros(2);
  assert(!strstr(vodTexto(a)->m, i18n("Reproduzindo agora")));
  snprintf(antes, sizeof antes, "%s", vodTexto(a)->m);
  fontesmortas_marcar(&lista[a]); quadros(2);
  assert(vodTexto(a)->falhou >= 0 && strcmp(vodTexto(a)->m, antes));
  fontesmortas_limpar(&lista[a]); quadros(2);
  assert(vodTexto(a)->falhou < 0 && !strcmp(vodTexto(a)->m, antes));
  assert(strstr(vodTexto(a)->m, i18n("Fora do cache")));
  lista[a].foraCache = 0; lista[a].emCache = 1;
  assert(!strstr(vodTexto(a)->m, i18n("Fora do cache")) && strstr(vodTexto(a)->pv, i18n("Em cache")));
  assert(vodTexto(a) == vodTexto(a) && strstr(vodTexto(a)->t, "The Invite"));
  stream_folha_nome("Outro filme"); quadros(2);
  assert(strstr(vodTexto(a)->t, "Outro filme"));
  // Lista nova na mesma posicao: nada da anterior fica.
  snprintf(v[a].arquivo, sizeof v[a].arquivo, "Outro.Arquivo.1080p.mkv"); v[a].altura = 1080; v[a].dolbyVision = 0;
  stream_definir_lista(v, 20); quadros(2);
  assert(!strcmp(vodTexto(a)->arq, "Outro.Arquivo.1080p.mkv") && !strncmp(vodTexto(a)->q, "1080p", 5));
#endif
  puts("fontes_folha_custo: ok");
  return 0;
}
