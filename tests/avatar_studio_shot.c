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

int avatar_studio_teste_estado_3d(int *linha, int *coluna, int *aba, int *pagina);

static Fluxo00Shot shot;
static const char *saida;
static Uint32 agora = 1000;
static int retorno;

static int tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  return avatar_studio_evento(&e);
}

// Estados internos só existem no binário de captura. A navegação adaptativa
// continua usando exclusivamente as teclas públicas do controle remoto.
enum { T3_TOPO, T3_ABA, T3_GRADE, T3_OPCAO, T3_EXTRA, T3_ACAO };
enum { T3_ROSTO, T3_CABELO, T3_OCULOS, T3_BRINCO, T3_REACAO };

static void estado3d(int *linha, int *coluna, int *aba, int *pagina) {
  assert(avatar_studio_teste_estado_3d(linha,coluna,aba,pagina));
}

static void irLinha3D(int destino) {
  for (int i = 0; i < 14; i++) {
    int linha;
    estado3d(&linha,NULL,NULL,NULL);
    if (linha == destino) return;
    tecla(destino > linha ? SDLK_DOWN : SDLK_UP);
  }
  assert(0);
}

static void irColuna3D(int destino) {
  for (int i = 0; i < 20; i++) {
    int coluna;
    estado3d(NULL,&coluna,NULL,NULL);
    if (coluna == destino) return;
    tecla(destino > coluna ? SDLK_RIGHT : SDLK_LEFT);
  }
  assert(0);
}

static void irAba3D(int aba) {
  irLinha3D(T3_ABA);
  irColuna3D(aba);
  tecla(SDLK_RETURN);
  int linha, atual;
  estado3d(&linha,NULL,&atual,NULL);
  assert(linha == T3_GRADE && atual == aba);
}

static void irItemGrade3D(int alvo) {
  for (int i = 0; i < 40; i++) {
    int linha, coluna, aba;
    estado3d(&linha,&coluna,&aba,NULL);
    assert(linha == T3_GRADE);
    if (coluna == alvo) return;
    int paginada = aba == T3_ROSTO || aba == T3_OCULOS || aba == T3_BRINCO;
    int colunas = aba == T3_CABELO ? 2 : 4;
    int por = paginada ? 8 : 1000;
    if (coluna/por != alvo/por) {
      tecla(alvo > coluna ? SDLK_RIGHT : SDLK_LEFT);
      continue;
    }
    int local = coluna%por, destino = alvo%por;
    int fileira = local/colunas, fileiraAlvo = destino/colunas;
    if (fileira != fileiraAlvo) tecla(fileiraAlvo > fileira ? SDLK_DOWN : SDLK_UP);
    else tecla(destino%colunas > local%colunas ? SDLK_RIGHT : SDLK_LEFT);
  }
  int coluna;
  estado3d(NULL,&coluna,NULL,NULL);
  assert(coluna == alvo);
}

static void escolherGrade3D(int aba, int item) {
  irAba3D(aba);
  irItemGrade3D(item);
  tecla(SDLK_RETURN);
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
  int linha, coluna, pagina;
  estado3d(&linha,&coluna,NULL,&pagina);
  assert(linha == T3_GRADE && coluna == 0 && pagina == 0);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);
  estado3d(NULL,&coluna,NULL,&pagina);
  assert(coluna == 3 && pagina == 0);
  tecla(SDLK_RIGHT);
  estado3d(NULL,&coluna,NULL,&pagina);
  assert(coluna == 8 && pagina == 1);
  tecla(SDLK_LEFT);
  estado3d(NULL,&coluna,NULL,&pagina);
  assert(coluna == 3 && pagina == 0);
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT);
  estado3d(NULL,&coluna,NULL,&pagina);
  assert(coluna == 0 && pagina == 0);

  escolherGrade3D(T3_CABELO,3);
  quadros(25);
  salvar("02-cabelo");
  escolherGrade3D(T3_OCULOS,9);
  irLinha3D(T3_OPCAO);
  irColuna3D(2);
  tecla(SDLK_RETURN);
  quadros(25);
  salvar("03-oculos");
  escolherGrade3D(T3_BRINCO,9);
  quadros(25);
  salvar("04-brincos");
  irAba3D(T3_REACAO);
  quadros(25);
  salvar("05-reacao");
  tecla(SDLK_ESCAPE); quadros(12); salvar("06-descartar");
  tecla(SDLK_ESCAPE);
  irLinha3D(T3_ACAO);
  SDL_Event repetido = { .type = SDL_KEYDOWN };
  repetido.key.keysym.sym = SDLK_RETURN;
  repetido.key.repeat = 1;
  assert(!avatar_studio_evento(&repetido) && avatar_studio_aberto());
  assert(tecla(SDLK_RETURN) == 1 && avatar_studio_resultado_3d(&look));
  assert(look.id == 0 && look.cut == 3 && look.frame == 9 && look.lens == 2 && look.jewel == 9);
  assert(!avatar_store_existe(1));

  // Controle remoto: a segunda página é alcançada pela borda horizontal,
  // sem passar por um controle de página, e os últimos itens continuam com
  // os mesmos índices da receita v3.
  avatar_studio_abrir_rascunho("",ana,agora);
  escolherGrade3D(T3_ROSTO,15);
  estado3d(NULL,&coluna,NULL,&pagina);
  assert(coluna == 15 && pagina == 1);
  tecla(SDLK_LEFT);
  estado3d(NULL,&coluna,NULL,&pagina);
  assert(coluna == 14 && pagina == 1);
  quadros(25); salvar("10-yuna");
  escolherGrade3D(T3_OCULOS,15);
  irLinha3D(T3_OPCAO);
  irColuna3D(3);
  tecla(SDLK_RETURN);
  quadros(25); salvar("11-armacao");
  escolherGrade3D(T3_BRINCO,15);
  irLinha3D(T3_OPCAO);
  irColuna3D(2);
  tecla(SDLK_RETURN);
  quadros(25); salvar("12-joia");
  irLinha3D(T3_ACAO);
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
