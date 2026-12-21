// Capturas reproduzíveis dos lotes 3, 5 e 6 em FBO, sem conta nem TV física.
#include "fluxo07_visual.h"
#include "ajustes.h"
#include "dados.h"
#include "idiomacod.h"
#include "juntosui.h"
#include "ilha.h"
#include "logoapp.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "plrilha.h"

#include <time.h>
#include <unistd.h>

#ifdef NDEBUG
#error O teste visual depende das asserções de identidade de cada estado
#endif

extern void perfis_teste_definir(const char *const *, const int *, int, int);

static time_t relogio = 1795896840; // 28/11/2026 às 20h14 UTC
static int textoAntes;

time_t time(time_t *valor) {
  if (valor) *valor = relogio;
  return relogio;
}

void f07v_time(int hora, int minuto) {
  char hhmm[16];
  assert(hora >= 0 && hora < 24 && minuto >= 0 && minuto < 60);
  relogio = 1795824000 + (hora * 60 + minuto) * 60;
  snprintf(hhmm, sizeof hhmm, "%02d:%02d", hora, minuto);
  juntosui_shot_hora(hhmm);
  plrilha_shot_hora(relogio);
}

void f07v_mode(int vidro, const char *locale, int reduzido) {
  char texto[640];
  assert(!strcmp(locale, "en") || !strcmp(locale, "pt"));
  int idioma = strcmp(locale, "pt") ? IDIOMA_EN : IDIOMA_PT;
  int n = snprintf(texto, sizeof texto,
    "idioma %d\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\n"
    "tamanhoUiLocal 0\nescalaTextoLocal 2\nescalaTextoVersaoLocal 2\n"
    "socialLocal 1\nconquistasLocal 0\nconquistasAvisoLocal 0\n"
    "vidroLocal %d\nvidroFoscoLocal 1\nvidroQualidadeLocal 2\n"
    "perfilFundoLocal 0\npsContinuarLocal 0\npsTamanhoLocal 1\nanimacoes %d\n",
    idioma, !vidro, reduzido);
  assert(n > 0 && (size_t)n < sizeof texto);
  assert(dados_gravar("ajustes.txt", texto));
  ajustes_dir(dados_dir());
  ajustes_acento_entrada(1);
  assert(ajustes_idioma() == idioma && ajustes_vidro() == vidro);
  assert(ajustes_animacoes_reduzidas() == reduzido);
  assert(ajustes_escala_texto() == 1.f && ajustes_tamanho_ui() == 1.f);
}

Fluxo00Shot f07v_start(const char *title) {
  const char *dir = getenv("NUVIO_DADOS"), *privado = getenv("NV_F07_TEST_DIR");
  char arte[4096], cache[4096];
  // Não gravar em ~/.nuvio mesmo se o binário for aberto sem o executor.
  assert(dir && privado && *dir && !strcmp(dir, privado));
  assert(realpath(dir, arte) && !strcmp(arte, dir));
  setvbuf(stdout, NULL, _IOLBF, 0);
  setenv("TZ", "UTC", 1);
  tzset();
  dados_iniciar(NULL);
  assert(dados_dir() && !strcmp(dados_dir(), dir));
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  assert(dados_gravar("perfilfundo-20.txt", "1\n"));
  const char *nomes[] = {"Ana"};
  perfis_teste_definir(nomes, NULL, 1, 1);
  ContaPerfil *perfil = (ContaPerfil *)perfis_item(0);
  snprintf(perfil->corHex, sizeof perfil->corHex, "#%06X", NV_C_PROFILE_1 >> 8);
  f07v_mode(1, "en", 0);
  Fluxo00Shot s = fluxo00_shot_iniciar(title);
  assert(gfx_borrao_iniciar(480, 270));
  assert(realpath("deploy/app/art", arte));
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  int n = snprintf(cache, sizeof cache, "%s/cache", dir);
  assert(n > 0 && (size_t)n < sizeof cache);
  tex_cache_dir(cache);
  ponteiro_teste_janela(SHOT_W, SHOT_H);
  f07v_time(20, 14);
  glClearColor(GFX_TOK_RGB(NV_C_BG), 1.f);
  // Entramos numa página com a Ilha já em repouso. A entrada do relógio
  // não deve depender de quantas vezes uma textura precisou ser lida.
  for (Uint32 t = 20; t <= 980; t += 40) {
    fluxo00_shot_quadro(s, t);
    ilha_relogio_visivel(1);
    ilha_posicionar(ILHA_POS_PERFIL);
    ilha_coberta(0);
    ilha_desenhar(t);
  }
  return s;
}

void f07v_begin(Fluxo00Shot s, Uint32 agora) {
  glClearColor(GFX_TOK_RGB(ajustes_vidro() ? NV_C_BG : NV_C_BG_NEUTRAL), 1.f);
  fluxo00_shot_quadro(s, agora);
  textoAntes = txt_pendentes;
}

int f07v_ready(const char *cena) {
  // Várias suítes podem compartilhar o mesmo SSD. Não avance o relógio
  // visual nem aceite imagens parciais enquanto o disco estiver ocupado.
  return !fluxo07_aguardar_texturas_ate(cena, 90u) && textoAntes == txt_pendentes;
}

// T-04 também tem provas da camada de primeiro plano sem o hospedeiro.
// O compositor usa RGBA pré-multiplicado. PNG guarda canais em linha reta.
static void salvarCamada(Fluxo00Shot s, const char *nome) {
  SDL_Surface *imagem = SDL_CreateRGBSurfaceWithFormat(0, SHOT_W, SHOT_H, 32, SDL_PIXELFORMAT_RGBA32);
  size_t passo = SHOT_W * 4u;
  unsigned char *pixels = malloc(passo * SHOT_H);
  assert(imagem && pixels);
  glBindFramebuffer(GL_FRAMEBUFFER, s.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (int y = 0; y < SHOT_H; ++y) {
    unsigned char *origem = pixels + (SHOT_H - 1 - y) * passo;
    unsigned char *destino = (unsigned char *)imagem->pixels + y * imagem->pitch;
    for (int x = 0; x < SHOT_W; ++x, origem += 4, destino += 4) {
      unsigned a = origem[3];
      for (int k = 0; k < 3; ++k) {
        unsigned canal = a ? (255u * origem[k] + a / 2u) / a : 0;
        destino[k] = (unsigned char)(canal > 255 ? 255 : canal);
      }
      destino[3] = (unsigned char)a;
    }
  }
  assert(IMG_SavePNG(imagem, nome) == 0);
  SDL_FreeSurface(imagem);
  free(pixels);
}

static void salvar(Fluxo00Shot s, const char *out, int vidro, const char *file,
                   const char *focus, int ms, int camada) {
  char nome[4096];
  const char *material = vidro ? "vidro" : "solido";
  assert(file && !strchr(file, '/') && focus && *focus && !strpbrk(focus, "\r\n\t"));
  int n = snprintf(nome, sizeof nome, "%s/%s/%s", out, material, file);
  assert(n > 0 && (size_t)n < sizeof nome && access(nome, F_OK));
  assert(ajustes_vidro() == vidro && (ajustes_idioma() == IDIOMA_EN || ajustes_idioma() == IDIOMA_PT));
  assert(gfx_escala_ui_base() == 1.f && gfx_escala_txt() == 1.f);
  if (camada) salvarCamada(s, nome);
  else fluxo00_shot_png(s, nome);
  printf("F07\t%s\t%s\t%s\t%s\t%d\t%d\t%s\n", file, material,
         ajustes_idioma_ingles() ? "en" : "pt", focus, ms, ajustes_animacoes_reduzidas(),
         gfx_efeitos_minimos() ? "minimos" : gfx_efeitos_leves() ? "leves" : "normais");
}

void f07v_save(Fluxo00Shot s, const char *out, int vidro, const char *file,
               const char *focus, int ms) {
  salvar(s, out, vidro, file, focus, ms, 0);
}

void f07v_save_layer(Fluxo00Shot s, const char *out, int vidro, const char *file,
                     const char *focus, int ms) {
  salvar(s, out, vidro, file, focus, ms, 1);
}

// Um quadro de produção por amostra, a 60 Hz no relógio da cena.
// O contador monotônico do host mede a coleta, não o FPS da TV.
static FILE *encoder, *eventos;
static unsigned char *pixels;
static char clipe[128];
static int ultimaAmostra;
static Uint64 origem;

void f07v_video(Fluxo00Shot s, const char *out, const char *slug,
                int ms, const char *input, const char *focus) {
  assert(slug && *slug && strlen(slug) < sizeof clipe);
  assert(strspn(slug, "abcdefghijklmnopqrstuvwxyz0123456789-") == strlen(slug));
  if (!encoder) {
    char path[4096];
    int n = snprintf(path, sizeof path, "%s/%s.tsv", out, slug);
    assert(n > 0 && (size_t)n < sizeof path);
    eventos = fopen(path, "wx");
    assert(eventos);
    fputs("cena_ms\tcoleta_us\tentrada\tfoco\n", eventos);
    n = snprintf(path, sizeof path, "%s/%s.mp4", out, slug);
    assert(n > 0 && (size_t)n < sizeof path && !setenv("NV_F07_MP4", path, 1));
    encoder = popen("ffmpeg -hide_banner -loglevel error -nostdin -n -f rawvideo "
                    "-pix_fmt rgba -s 1920x1080 -framerate 60 -i pipe:0 -vf vflip "
                    "-c:v libx264 -preset veryfast -crf 16 -threads 2 -pix_fmt yuv420p "
                    "-movflags +faststart \"$NV_F07_MP4\"", "w");
    assert(encoder);
    snprintf(clipe, sizeof clipe, "%s", slug);
    pixels = malloc((size_t)SHOT_W * SHOT_H * 4);
    assert(pixels);
    ultimaAmostra = -1;
    origem = SDL_GetPerformanceCounter();
  }
  assert(!strcmp(clipe, slug) && ms > ultimaAmostra);
  Uint64 us = (SDL_GetPerformanceCounter() - origem) * 1000000 / SDL_GetPerformanceFrequency();
  glBindFramebuffer(GL_FRAMEBUFFER, s.fbo);
  glReadPixels(0, 0, SHOT_W, SHOT_H, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  assert(glGetError() == GL_NO_ERROR);
  assert(fwrite(pixels, SHOT_W * 4, SHOT_H, encoder) == SHOT_H);
  fprintf(eventos, "%d\t%llu\t%s\t%s\n", ms, (unsigned long long)us,
          input ? input : "", focus ? focus : "");
  ultimaAmostra = ms;
}

void f07v_video_end(void) {
  if (!encoder) return;
  assert(pclose(encoder) == 0);
  assert(fclose(eventos) == 0);
  free(pixels);
  encoder = eventos = NULL;
  pixels = NULL;
}

void f07v_end(Fluxo00Shot s) {
  f07v_video_end();
  tex_encerrar();
  txt_encerrar();
  gfx_borrao_encerrar();
  gfx_encerrar();
  fluxo00_shot_fechar(s);
  IMG_Quit();
  SDL_Quit();
}
