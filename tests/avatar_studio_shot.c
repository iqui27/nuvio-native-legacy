// Studio 3D real, sem abrir sessão nem chamar a rede. Usa SDL e GL do app.
#include "fluxo00_shot_common.h"
#include "avatar_studio.h"
#include "avatar_store.h"
#include "ajustes.h"
#include "dados.h"
#include "layout.h"
#include "logoapp.h"
#include "perfis.h"
#include <limits.h>

static Fluxo00Shot shot;
static const char *saida;
static Uint32 agora = 1000;
static int retorno;

static int tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  return avatar_studio_evento(&e);
}

static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    agora += 20;
    fluxo00_shot_quadro(shot,agora);
    avatar_studio_atualizar(.020f,agora);
    avatar_studio_desenhar(agora);
    ponteiro_desenhar();
    assert(glGetError() == GL_NO_ERROR);
  }
}

static void salvar(const char *nome) {
  char caminho[1024];
  int n = snprintf(caminho,sizeof caminho,"%s/%s.png",saida,nome);
  assert(n > 0 && n < (int)sizeof caminho);
  fluxo00_shot_png(shot,caminho);
}

// Compara apenas a área do avatar. Os ícones dos botões têm carregamento
// assíncrono e podem aparecer entre quadros mesmo sem animação do rosto.
enum { LADO_ROSTO = 600, BYTES_ROSTO = LADO_ROSTO * LADO_ROSTO * 4 };
static void lerRosto(Uint8 *pixels) {
  glBindFramebuffer(GL_FRAMEBUFFER,shot.fbo);
  glReadPixels(150,SHOT_H-780,LADO_ROSTO,LADO_ROSTO,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  assert(glGetError() == GL_NO_ERROR);
}

static void entregar(const SDL_Event *e) {
  int resultado = avatar_studio_evento(e);
  if (resultado) retorno = resultado;
}

static void tocar(int linha, int col) {
  const PonteiroAlvo *alvos = NULL;
  int n = ponteiro_teste_lista(&alvos), achou = 0;
  SDL_Event e = { .type = SDL_FINGERDOWN };
  e.tfinger.touchId = e.tfinger.fingerId = 1;
  for (int i = 0; i < n; i++) {
    const PonteiroAlvo *a = &alvos[i];
    if (!a->focar && !a->ativar) continue;
    assert(a->x >= 0 && a->y >= 0 && a->x+a->w <= NV_TELA_W+.01f && a->y+a->h <= NV_TELA_H+.01f);
    assert(a->w >= 48 && a->h >= 48);
    if (a->a == linha && a->b == col) {
      e.tfinger.x = (a->x+a->w*.5f)/NV_TELA_W;
      e.tfinger.y = (a->y+a->h*.5f)/NV_TELA_H;
      achou++;
    }
  }
  assert(achou == 1 && ponteiro_evento(&e,entregar));
  e.type = SDL_FINGERUP;
  assert(ponteiro_evento(&e,entregar));
}

static void retrato(int altura) {
  layout_modo_definir(1);
  layout_tela_definir(1080,altura);
  if (altura == 1080) layout_insets_definir(.03f,.046f,.03f,.046f);
  gfx_tamanho_alvo(1080,altura);
  ponteiro_teste_toque(1);
  ponteiro_teste_janela(1080,altura);
  GLuint tex, fbo;
  glGenTextures(1,&tex);
  glBindTexture(GL_TEXTURE_2D,tex);
  glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA,1080,altura,0,GL_RGBA,GL_UNSIGNED_BYTE,NULL);
  glGenFramebuffers(1,&fbo);
  glBindFramebuffer(GL_FRAMEBUFFER,fbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,tex,0);
  assert(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE);
  avatar_studio_abrir_rascunho("",avatar_kit_exemplo_3d(0),agora);
  retorno = 0;
  // Na altura intermediária, percorre a última fileira das três grades.
  static const int cabelo[][2] = {{1,1},{2,3},{3,6},{5,5}};
  static const int pecas[][2] = {{2,15},{1,2},{2,14},{3,4},{1,3},{2,15},{3,2},{5,5}};
  const int (*passos)[2] = altura == 1500 ? pecas : cabelo;
  int total = altura == 1500 ? SDL_arraysize(pecas) : SDL_arraysize(cabelo);
  for (int j = 0; j < total; j++) {
    for (int i = 0; i < 19; i++) {
      agora += 20;
      fluxo00_shot_quadro(shot,agora);
      glBindFramebuffer(GL_FRAMEBUFFER,fbo);
      glViewport(0,0,1080,altura);
      glClear(GL_COLOR_BUFFER_BIT);
      avatar_studio_atualizar(.020f,agora);
      avatar_studio_desenhar(agora);
      ponteiro_desenhar();
      assert(glGetError() == GL_NO_ERROR);
    }
    if (j == 0) {
      char caminho[1024];
      snprintf(caminho,sizeof caminho,"%s/retrato-%d.png",saida,altura);
      SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0,1080,altura,32,SDL_PIXELFORMAT_RGBA32);
      assert(s);
      for (int y = 0; y < altura; y++)
        glReadPixels(0,altura-y-1,1080,1,GL_RGBA,GL_UNSIGNED_BYTE,(Uint8 *)s->pixels+y*s->pitch);
      assert(IMG_SavePNG(s,caminho) == 0);
      SDL_FreeSurface(s);
    }
    tocar(passos[j][0],passos[j][1]);
  }
  NvLook3D novo;
  assert(retorno == 1 && !avatar_studio_aberto() && avatar_studio_resultado_3d(&novo));
  if (altura == 1500)
    assert(novo.id == 15 && novo.frame == 14 && novo.lens == 4 && novo.jewel == 15 && novo.side == 2);
  else assert(novo.cut == 3 && novo.tint == 6);
  glBindFramebuffer(GL_FRAMEBUFFER,shot.fbo);
  glDeleteFramebuffers(1,&fbo);
  glDeleteTextures(1,&tex);
  gfx_tex_esquecer(0);
  layout_insets_definir(0,0,0,0);
}

int main(int argc, char **argv) {
  assert(argc == 2 && getenv("NUVIO_DADOS"));
  saida = argv[1];
  shot = fluxo00_shot_iniciar("Studio 3D");
  dados_iniciar(getenv("NUVIO_DADOS"));
  assert(dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nanimacoes 0\nperformanceAutoVersaoLocal 1\n"));
  ajustes_dir(dados_dir());
  assert(!ajustes_animacoes_reduzidas());
  char arte[PATH_MAX];
  assert(realpath("deploy/app/art",arte));
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  avatar_kit_dir(arte);
  avatar_store_definir_dir_teste(dados_dir());
  avatar_store_definir_conta_teste("studio-ficticio");
  avatar_store_apagar_perfil(1);
  ponteiro_iniciar();

  NvLook3D ana = avatar_kit_padrao_3d(1), look;
  avatar_studio_abrir_rascunho("",ana,agora);
  quadros(24);
  salvar("01-rosto");
  GLuint tex = avatar_studio_previa_3d(ana,0);
  assert(tex && tex == avatar_studio_previa_3d(ana,0));
  assert(tex != avatar_studio_previa_3d(ana,1) && tex != avatar_studio_previa_3d(ana,2));
  tecla(SDLK_UP);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  quadros(25);
  salvar("02-cabelo");
  tecla(SDLK_UP); tecla(SDLK_UP);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  quadros(25);
  salvar("03-oculos");
  for (int i = 0; i < 5; i++) tecla(SDLK_UP);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  quadros(25);
  salvar("04-brincos");
  tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  quadros(25);
  salvar("05-reacao");
  tecla(SDLK_ESCAPE); quadros(12); salvar("06-descartar");
  tecla(SDLK_ESCAPE);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  SDL_Event repetido = { .type = SDL_KEYDOWN };
  repetido.key.keysym.sym = SDLK_RETURN;
  repetido.key.repeat = 1;
  assert(!avatar_studio_evento(&repetido) && avatar_studio_aberto());
  assert(tecla(SDLK_RETURN) == 1 && avatar_studio_resultado_3d(&look));
  assert(look.id == 0 && look.cut == 3 && look.frame == 9 && look.lens == 2 && look.jewel == 9);
  assert(!avatar_store_existe(1));

  // Controle remoto: última linha centralizada, troca de aba, último par
  // de óculos e último brinco. O foco volta à mesma peça pela linha de cores.
  avatar_studio_abrir_rascunho("",ana,agora);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  tecla(SDLK_DOWN); tecla(SDLK_UP); tecla(SDLK_RETURN);
  quadros(25); salvar("10-yuna");
  tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_UP);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  quadros(25); salvar("11-armacao");
  for (int i = 0; i < 5; i++) tecla(SDLK_UP);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  quadros(25); salvar("12-joia");
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  NvLook3D escolha;
  assert(tecla(SDLK_RETURN) == 1 && avatar_studio_resultado_3d(&escolha));
  assert(escolha.id == 15 && escolha.frame == 15 && escolha.lens == 3 && escolha.jewel == 15);
  assert(!avatar_store_existe(1));

  avatar_studio_abrir_3d(1,"Perfil",look,agora);
  assert(!avatar_studio_resultado_3d(&ana));
  for (int i = 0; i < 5; i++) tecla(SDLK_DOWN);
  avatar_store_definir_conta_teste("outra-conta");
  assert(!tecla(SDLK_RETURN) && avatar_studio_aberto() && !avatar_store_existe(1));
  avatar_store_definir_conta_teste("studio-ficticio");
  perfis_invalidar_token(); // renovar na mesma conta mantém a edição
  assert(tecla(SDLK_RETURN) == 1 && avatar_store_carregar_3d(1,&ana));
  assert(!memcmp(&look,&ana,sizeof look) && avatar_store_textura(1));
  assert(avatar_store_3d_em_cache(1,&ana) && !memcmp(&look,&ana,sizeof look));
  assert(!avatar_studio_reacao_perfil(1,0) && !avatar_studio_reacao_perfil(1,179));
  unsigned sorri = avatar_studio_reacao_perfil(1,200);
  unsigned pisca = avatar_studio_reacao_perfil(1,400);
  assert(sorri && pisca && sorri != pisca && pisca == avatar_studio_reacao_perfil(1,450));
  assert(!avatar_studio_reacao_perfil(1,1600) && !avatar_studio_reacao_perfil(2,400));
  avatar_store_definir_conta_teste("outra-conta");
  assert(!avatar_store_3d_em_cache(1,&ana) && !avatar_studio_reacao_perfil(1,400));
  avatar_store_definir_conta_teste("studio-ficticio");
  assert(!avatar_studio_reacao_perfil(1,400) && avatar_store_textura(1));
  assert(avatar_studio_reacao_perfil(1,400));
  avatar_studio_liberar_previas();
  avatar_studio_abrir_3d(1,"Perfil",avatar_kit_padrao_3d(1),agora);
  for (int i = 0; i < 5; i++) tecla(SDLK_DOWN);
  perfis_invalidar_sessao();
  assert(!tecla(SDLK_RETURN) && avatar_studio_aberto());
  assert(avatar_store_carregar_3d(1,&ana) && !memcmp(&ana,&look,sizeof ana));
  assert(tecla(SDLK_ESCAPE) == -1);
  avatar_studio_abrir(1,"Perfil",agora);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_z);
  assert(tecla(SDLK_ESCAPE) == -1 && !avatar_studio_resultado_3d(&ana));
  avatar_studio_abrir(1,"Perfil",agora);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  tecla(SDLK_ESCAPE); tecla(SDLK_RIGHT);
  assert(tecla(SDLK_RETURN) == -1 && !avatar_studio_aberto());
  assert(avatar_store_carregar_3d(1,&ana) && !memcmp(&look,&ana,sizeof look));

  assert(dados_gravar("ajustes.txt","idioma 0\nidiomaAutoLocal 0\nanimacoes 1\nperformanceAutoVersaoLocal 1\n"));
  ajustes_dir(dados_dir());
  assert(ajustes_animacoes_reduzidas());
  assert(avatar_store_textura(1) && !avatar_studio_reacao_perfil(1,400));
  avatar_store_apagar_perfil(1);
  assert(!avatar_store_3d_em_cache(1,&ana));
  assert(!avatar_store_salvar(1,avatar_kit_exemplo(0)) && avatar_store_textura(1));
  assert(!avatar_store_3d_em_cache(1,&ana));
  avatar_store_apagar_perfil(1);
  avatar_studio_abrir(1,"",agora);
  Uint8 *inicio = malloc(BYTES_ROSTO), *depois = malloc(BYTES_ROSTO);
  assert(inicio && depois);
  quadros(2); salvar("07-reduzido-inicio");
  lerRosto(inicio);
  quadros(24); salvar("08-reduzido-fim");
  lerRosto(depois);
  assert(!memcmp(inicio,depois,BYTES_ROSTO));
  tecla(SDLK_p); quadros(2); salvar("09-reduzido-manual");
  lerRosto(depois);
  assert(memcmp(inicio,depois,BYTES_ROSTO));
  free(inicio);
  free(depois);
  assert(tecla(SDLK_ESCAPE) == -1);
  retrato(2400); retrato(1500); retrato(1080);
  assert(!avatar_store_existe(1));
  avatar_studio_fechar();
  avatar_store_liberar();
  fluxo00_shot_encerrar(shot);
  puts("Studio 3D: controle, rascunho, conta, descarte, reação e toque OK");
  return 0;
}
