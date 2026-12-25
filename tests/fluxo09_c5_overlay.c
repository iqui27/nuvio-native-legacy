#include "ajustes.h"
#include "catalogo.h"
#include "dados.h"
#include "fluxo00_shot_common.h"
#include "idioma.h"
#include "idiomacod.h"
#include "salvos.h"
#include "salvosorg.h"
#include "senseui.h"
#include <sys/stat.h>

#ifdef F09_OVERLAY_DEPOIS
#include "senseoverlay.h"
void senseui_shot_inicial(const char *inicial);
const char *senseui_shot_titulo_cena(void);
const char *senseui_shot_rotulo_focado(void);
#endif
void senseacao_shot_definir_estado(SenseEstado estado, const SenseResposta *resp);
void senseui_shot_definir_frase(const char *frase);
void senseui_shot_hora(const char *hora);
int senseui_shot_foco_tipo(void);
int senseui_shot_definir_foco(int tipo, int idx);

static const char pedido[] = "Crie uma lista de ficção científica";
static const char *const titulos[] = {"Arrival", "Blade Runner 2049", "Dune: Part Two", "Interstellar", "Nope", "Andor"};
static const char *const imdbs[] = {"tt2543164", "tt1856101", "tt15239678", "tt0816692", "tt10954984", "tt9253284"};
static const char *const artes[] = {"arrival", "blade-runner-2049", "dune-part-two", "interstellar", "nope", "andor"};
static const char *const anos[] = {"2016", "2017", "2024", "2014", "2022", "2022"};
static Fluxo00Shot shot;
static FILE *logEstado;
static GLuint fundo;
static Uint32 quadro;
static int fundoProva, videoVivo;
static const char *destino;

static void idioma(int lingua) {
  char dados[96];
  snprintf(dados, sizeof dados, "idioma %d\nidiomaAutoLocal 0\n", lingua);
  assert(dados_gravar("ajustes.txt", dados));
  ajustes_dir(getenv("NUVIO_DADOS"));
  assert(ajustes_idioma() == lingua);
}

static GLuint carregarFundo(void) {
  SDL_Surface *in = IMG_Load("/inputs/BPG9N-limpo.png");
  assert(in && in->w == SHOT_W && in->h == SHOT_H);
  SDL_Surface *rgba = SDL_ConvertSurfaceFormat(in, SDL_PIXELFORMAT_RGBA32, 0);
  assert(rgba && rgba->pitch == SHOT_W * 4);
  SDL_FreeSurface(in);
  GLuint tex;
  glGenTextures(1, &tex);
  glBindTexture(GL_TEXTURE_2D, tex);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, SHOT_W, SHOT_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  gfx_tex_esquecer(0);
  SDL_FreeSurface(rgba);
  return tex;
}

static void quadroApp(float dt) {
  Uint32 agora = ++quadro * 1000u / 60u;
  senseui_atualizar(dt, agora);
  fluxo00_shot_quadro(shot, agora);
  gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, fundo, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1);
  if (videoVivo) gfx_vidro_fosco_bloquear();
  if (fundoProva) {
    GfxRect r = {1400, 52, 460, 104};
    gfx_cor(r, 0, fundoProva == 1, 0, fundoProva == 2, 1);
  }
  senseui_desenhar(agora);
  glFlush();
}

static void tecla(SDL_Keycode codigo, int repete) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = codigo;
  e.key.repeat = repete;
  senseui_evento(&e);
  e.type = SDL_KEYUP;
  senseui_evento(&e);
}

static SenseEstado estado(SenseResposta *r) {
#ifdef F09_OVERLAY_DEPOIS
  return senseacao_overlay_estado(r);
#else
  return senseacao_estado(r);
#endif
}

static void capturar(const char *nome) {
  for (int i = 0; i < 64; i++) {
    quadroApp(1.0f / 60.0f);
    if (i < 15) SDL_Delay(3);
  }
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/%s.png", destino, nome);
  fluxo00_shot_png(shot, caminho);
  SenseResposta r;
  int est = estado(&r);
  fprintf(logEstado, "%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\t%s\n", nome, ajustes_idioma(),
          ajustes_vidro(), est, senseui_shot_foco_tipo(), sorg_n_categorias(),
          r.undoDesfeito, gfx_vidro_capturas, r.fala,
#ifdef F09_OVERLAY_DEPOIS
          senseui_shot_rotulo_focado()
#else
          ""
#endif
  );
}

static void configurarCache(void) {
  char dir[512];
  snprintf(dir, sizeof dir, "%s/artes", getenv("NUVIO_DADOS"));
  assert(!mkdir(dir, 0700));
  char marca[600];
  snprintf(marca, sizeof marca, "%s/.limpo-143", dir);
  FILE *f = fopen(marca, "w");
  assert(f && !fclose(f));
  for (int i = 0; i < 6; i++) {
    char url[160], alvo[768], origem[160];
    snprintf(url, sizeof url, "https://images.metahub.space/poster/medium/%s/img", imdbs[i]);
    snprintf(alvo, sizeof alvo, "%s/%08lx.jpg", dir, tex_hash_public(url));
    snprintf(origem, sizeof origem, "/inputs/%s-poster.jpg", artes[i]);
    FILE *in = fopen(origem, "rb"), *out = fopen(alvo, "wb");
    assert(in && out);
    char bloco[8192];
    size_t n;
    while ((n = fread(bloco, 1, sizeof bloco, in)) != 0) assert(fwrite(bloco, 1, n, out) == n);
    assert(!ferror(in) && !fclose(in) && !fclose(out));
  }
  tex_cache_dir(dir);
}

static void catalogo(int artePt) {
  CatItem itens[6] = {0};
  for (int i = 0; i < 6; i++) {
    CatItem *c = &itens[i];
    snprintf(c->imdb, sizeof c->imdb, "%s", imdbs[i]);
    snprintf(c->titulo, sizeof c->titulo, "%s", titulos[i]);
    snprintf(c->meta, sizeof c->meta, "%s", anos[i]);
    snprintf(c->genero, sizeof c->genero, "Ficção científica");
    snprintf(c->tipo, sizeof c->tipo, "%s", i == 5 ? "series" : "movie");
    snprintf(c->poster, sizeof c->poster, "/inputs/%s-poster.jpg", artes[i]);
    if (i == 0 && artePt) snprintf(c->poster, sizeof c->poster, "/inputs/arrival-catalogo-pt.jpg");
    if (i == 0) snprintf(c->backdrop, sizeof c->backdrop, "/inputs/arrival-hero.jpg");
  }
  cat_definir(itens, 6);
  assert(cat_indice_por_imdb(imdbs[0]) >= 0 && cat_indice_por_imdb(imdbs[5]) >= 0);
}

static void zerar(int vidro) {
  senseui_fechar();
  senseacao_limpar();
  ajustes_definir_vidro(vidro);
  assert(ajustes_vidro() == vidro);
  senseui_shot_definir_frase("");
  assert(sorg_n_categorias() == 0);
}

static void b8(void) {
  // Injeta arte de catálogo em PT só para reproduzir B8. As pranchas SN06 usam os pôsteres oficiais.
  catalogo(1);
  idioma(IDIOMA_EN);
  zerar(0);
  senseui_abrir_frase("science fiction");
  quadroApp(1.0f / 60.0f);
  SenseResposta r;
  assert(estado(&r) == SENSE_EST_PRONTO && r.nSugestoes >= 3);
  assert(!strcmp(r.sugestoes[0], "Criar lista com esses"));
#ifdef F09_OVERLAY_DEPOIS
  assert(!strcmp(r.blocos[0].titulos[0].motivo, "Science Fiction"));
#endif
  // Índice estável de TARG_SUG_RESP na base e na revisão. A ativação usa OK real.
  assert(senseui_shot_definir_foco(32, 0));
  capturar("B8-busca-en-S");
  tecla(SDLK_RETURN, 0);
  assert(estado(&r) == SENSE_EST_PRONTO && r.blocos[0].acaoTipo == SENSE_AC_CRIAR_LISTA);
#ifdef F09_OVERLAY_DEPOIS
  assert(!strcmp(r.blocos[0].acaoAlvo, "From these titles"));
  assert(!strcmp(senseui_shot_rotulo_focado(), "Cancel"));
  assert(sorg_n_categorias() == 0);
  capturar("B8-lista-en-S");
  tecla(SDLK_RIGHT, 0);
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(sorg_categoria_nome_id(sorg_categoria_id(0)), "From these titles"));
#else
  assert(!strcmp(r.blocos[0].acaoAlvo, "Com esses"));
  capturar("B8-lista-en-S");
#endif
  assert(senseacao_desfazer() && sorg_n_categorias() == 0);
}

static void gravarFundoProva(void) {
  unsigned char px[2][4];
  for (int i = 0; i < 2; i++) {
    fundoProva = i + 1;
    quadroApp(1.0f / 60.0f);
    glReadPixels(1660, SHOT_H - 100 - 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px[i]);
    assert(!glGetError());
  }
  fundoProva = 0;
  fprintf(logEstado, "B10-amostra-RGB\t%u,%u,%u\t%u,%u,%u\n",
          px[0][0], px[0][1], px[0][2], px[1][0], px[1][1], px[1][2]);
#ifdef F09_OVERLAY_DEPOIS
  assert(!memcmp(px[0], px[1], 3));
  assert(gfx_vidro_capturas == 0);
#else
  assert(memcmp(px[0], px[1], 3));
#endif
}

static void b9b10(int vidro) {
  char nome[80];
  char material = vidro ? 'G' : 'S';
  zerar(vidro);
  senseui_abrir_frase(pedido);
  SenseResposta r;
  assert(estado(&r) == SENSE_EST_PRONTO && r.blocos[0].acaoTipo == SENSE_AC_CRIAR_LISTA);
#ifdef F09_OVERLAY_DEPOIS
  uint64_t geracao = r.geracao;
  assert(r.blocos[0].nTitulos == 6 && !r.blocos[0].acaoExecutada);
  assert(!senseacao_overlay_lista(geracao + 1, 1));
  assert(sorg_n_categorias() == 0 && salvos_n() == 0);
  assert(!strcmp(senseui_shot_rotulo_focado(), "Cancelar"));
  snprintf(nome, sizeof nome, "SN06_%c", material);
  capturar(nome);
  tecla(SDLK_RIGHT, 0);
  tecla(SDLK_RETURN, 1);
  assert(sorg_n_categorias() == 0);
  tecla(SDLK_RETURN, 0);
  assert(!senseacao_overlay_lista(geracao, 1));
  assert(estado(&r) == SENSE_EST_PRONTO && r.undoDisponivel);
#endif
  assert(sorg_n_categorias() == 1 && salvos_n() >= 1);
  assert(senseui_shot_foco_tipo() == 4); // TARG_DESFAZER
  snprintf(nome, sizeof nome, "B10-lista-criada-%c", material);
  videoVivo = 1;
  capturar(nome);
#ifdef F09_OVERLAY_DEPOIS
  assert(r.blocos[0].acaoResumo[0] && !strcmp(r.fala, r.blocos[0].acaoResumo));
  assert(senseui_shot_titulo_cena()[0] && strcmp(senseui_shot_titulo_cena(), r.fala));
#endif
  if (!vidro) gravarFundoProva();
  videoVivo = 0;
  tecla(SDLK_RETURN, 0);
  assert(estado(&r) == SENSE_EST_PRONTO && r.undoDesfeito && !r.undoDisponivel);
  assert(sorg_n_categorias() == 0 && salvos_n() == 0);
  snprintf(nome, sizeof nome, "B9-desfeito-%c", material);
  capturar(nome);
#ifdef F09_OVERLAY_DEPOIS
  assert(!strcmp(senseui_shot_rotulo_focado(), "Fechar"));
  snprintf(nome, sizeof nome, "SN07_%c", material);
  capturar(nome);
  tecla(SDLK_RIGHT, 0);
  assert(!strcmp(senseui_shot_rotulo_focado(), "Voltar aos resultados"));
  tecla(SDLK_RETURN, 0);
  assert(estado(&r) == SENSE_EST_PRONTO && r.blocos[0].tipo == SENSE_B_TITULOS && !r.undoDesfeito);
  senseui_abrir_frase(pedido);
  tecla(SDLK_RETURN, 0);
  assert(estado(&r) == SENSE_EST_PRONTO && r.blocos[0].acaoDesfeita);
  assert(sorg_n_categorias() == 0 && !strcmp(senseui_shot_rotulo_focado(), "Fechar"));
  tecla(SDLK_RETURN, 0);
#endif
}

static void erro(int vidro) {
  zerar(vidro);
  senseui_abrir(0);
  senseui_shot_definir_frase(pedido);
#ifdef F09_OVERLAY_DEPOIS
  // A arte aprovada simula um timeout de 10 s. O caminho de rede real usa REDE_PRAZO.
  SenseResposta falha = {.geracao = 1, .intencao = "prazo_servidor"}, r;
  senseacao_shot_definir_estado(SENSE_EST_ERRO, &falha);
  assert(estado(&r) == SENSE_EST_ERRO && strstr(r.blocos[0].corpo, "não respondeu a tempo"));
  falha.intencao[0] = 0;
  falha.nBlocos = 1;
  snprintf(falha.blocos[0].corpo, sizeof falha.blocos[0].corpo,
           "O servidor do Nuvio não respondeu em 10 segundos. %s", SENSE_OVERLAY_FALHOU);
  senseacao_shot_definir_estado(SENSE_EST_ERRO, &falha);
#else
  senseacao_shot_definir_estado(SENSE_EST_ERRO, NULL);
#endif
  quadroApp(1.0f / 60.0f);
  capturar(vidro ? "SN05_G" : "SN05_S");
#ifdef F09_OVERLAY_DEPOIS
  assert(!strcmp(senseui_shot_rotulo_focado(), "Tentar de novo"));
  tecla(SDLK_RETURN, 0);
  assert(!strcmp(senseui_shot_rotulo_focado(), "Cancelar"));
  assert(sorg_n_categorias() == 0);
  tecla(SDLK_ESCAPE, 0);
  assert(!strcmp(senseui_shot_rotulo_focado(), "Fechar"));
#endif
}

#ifdef F09_OVERLAY_DEPOIS
static void falhaDeCriacao(void) {
  zerar(0);
  for (int i = 0; i < SORG_CAT_MAX; i++) {
    char nome[48];
    snprintf(nome, sizeof nome, "Categoria de teste %d", i);
    assert(sorg_criar_categoria(nome) > 0);
  }
  senseui_abrir_frase(pedido);
  assert(!strcmp(senseui_shot_rotulo_focado(), "Cancelar"));
  tecla(SDLK_RIGHT, 0);
  tecla(SDLK_RETURN, 0);
  assert(estado(NULL) == SENSE_EST_ERRO);
  assert(!strcmp(senseui_shot_rotulo_focado(), "Tentar de novo"));
  assert(sorg_n_categorias() == SORG_CAT_MAX && salvos_n() == 0);
  for (int i = 0; i < SORG_CAT_MAX; i++) sorg_excluir_categoria(sorg_categoria_id(0));
  assert(sorg_n_categorias() == 0);
}
#endif

int main(int argc, char **argv) {
  const char *dados = getenv("NUVIO_DADOS");
  assert(argc == 2 && dados && *dados);
  destino = argv[1];
  dados_iniciar(dados);
  idioma(IDIOMA_PT);
  shot = fluxo00_shot_iniciar("Fluxo 09 C5 · Overlay Sense");
  gfx_icones_dir("deploy/app/art");
  fundo = carregarFundo();
  configurarCache();
  catalogo(0);
  salvos_iniciar();
  senseacao_iniciar();
  senseacao_teste_rede_desligada(1);
  senseui_shot_hora("21:33");
#ifdef F09_OVERLAY_DEPOIS
  senseui_shot_inicial("A");
#endif
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/estados.tsv", destino);
  logEstado = fopen(caminho, "w");
  assert(logEstado);
  fputs("amostra\tidioma\tvidro\testado\tfoco\tcategorias\tdesfeito\tcapturas_blur\tfala\trotulo_em_foco\n", logEstado);
  erro(1);
  erro(0);
  b9b10(1);
  b9b10(0);
  b8();
#ifdef F09_OVERLAY_DEPOIS
  idioma(IDIOMA_PT);
  falhaDeCriacao();
#endif
  assert(!fclose(logEstado));
  senseui_encerrar();
  senseacao_encerrar();
  glDeleteTextures(1, &fundo);
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  fluxo00_shot_fechar(shot);
  IMG_Quit();
  SDL_Quit();
  return 0;
}
