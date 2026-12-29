// Exercita o Fluxo 00 com a interface nativa, sem conta real nem rede.
// Compilar com AJUSTES_TESTE e NV_SHOT_HOOKS em uma pasta de dados vazia.
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "app.h"
#include "avatar_kit.h"
#include "avatar_store.h"
#include "avatar_studio.h"
#include "comecar.h"
#include "companionui.h"
#include "dados.h"
#include "estreia21.h"
#include "estreia21_ajustes.h"
#include "estreia21_biblioteca.h"
#include "estreia21_regra.h"
#include "estreia21_ui.h"
#include "login.h"
#include "logoapp.h"
#include "novidades21.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "perfisedit.h"
#include "perfilsel.h"
#include "sessao.h"
#include "sync.h"
#include <limits.h>
#include <sys/stat.h>
#include <unistd.h>

extern void app_teste_convite_estreia(void);
extern int app_teste_comp_restrito(void);
extern int app_teste_perfil_sincronizar(SyncEstado estado);

extern void perfis_teste_definir(const char *const *nomes, const int *pin, int quantos, int ativo);
static Fluxo00Shot shot;
static Uint32 agora = 10000;
static const char *saida;
static FILE *video;
static unsigned char *pixels;
static int nFrames, temConta;
static const char *const perfis[] = {"Ana", "Henrique", "José"};
static const int pins[] = {0,1,0};

static void passo(Uint32 ms) {
  agora += ms;
  if (!temConta) login_atualizar(ms * .001f, agora);
  estreia21_atualizar(ms * .001f, agora);
  if (companionui_aberta()) companionui_atualizar(ms * .001f, agora);
  if (novidades21_aberto()) novidades21_atualizar(ms * .001f, agora);
}

static E21Quadro obter(void) {
  E21Quadro q;
  estreia21_quadro_teste(&q);
  return q;
}

static void desenhar(void) {
  SDL_PumpEvents();
  fluxo00_shot_quadro(shot, agora);
  if (temConta) app_desenhar(agora);
  else if (novidades21_aberto()) novidades21_desenhar(agora);
  else if (!temConta && login_estreia_painel()) login_desenhar(agora);
  else estreia21_desenhar(agora);
  ponteiro_desenhar();
}

static void foto(const char *nome) {
  char arquivo[1200];
  desenhar();
  for (int i = 0; i < 21; i++) { SDL_Delay(9); desenhar(); }
  snprintf(arquivo, sizeof arquivo, "%s/%s.png", saida, nome);
  fluxo00_shot_png(shot, arquivo);
  printf("estreia21 %s\n", nome);
  fflush(stdout);
}

static unsigned hash(void) {
  unsigned h = 2166136261u;
  glReadPixels(0,0,SHOT_W,SHOT_H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
  assert(glGetError() == GL_NO_ERROR);
  for (size_t i = 0; i < SHOT_W*SHOT_H*4; i += 11) h = (h ^ pixels[i]) * 16777619u;
  return h;
}

static void avancar(int ms) {
  while (ms > 0) {
    int d = ms > 20 ? 20 : ms;
    passo(d);
    ms -= d;
  }
}
static void trecho(int frames) {
  if (!video) { avancar(frames * 1000 / 30); return; }
  for (int i = 0; i < frames; i++) {
    desenhar();
    glReadPixels(0,0,SHOT_W,SHOT_H,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    assert(glGetError() == GL_NO_ERROR);
    assert(fwrite(pixels, SHOT_W*SHOT_H*4, 1, video) == 1);
    passo((nFrames+1)*1000/30 - nFrames*1000/30);
    nFrames++;
  }
}
static void evento(const SDL_Event *e) {
  if (temConta) app_evento(e);
  else if (!estreia21_gesto(e)) {
    if (!estreia21_capa() || !estreia21_evento(e)) login_evento(e);
  }
}
static void chave(Uint32 tipo, SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = tipo;
  e.key.keysym.sym = k;
  evento(&e);
}
static void tecla(SDL_Keycode k) {
  chave(SDL_KEYDOWN,k);
  chave(SDL_KEYUP,k);
}
static void apontar(int i) {
  E21Quadro q = obter();
  q.focar(i, q.geracao);
  assert(obter().foco == i);
}

static void dadosTV(int reduzido) {
  char prefs[384];
  snprintf(prefs,sizeof prefs,"idioma 0\nidiomaAutoLocal 0\nanimacoes %d\nperformanceAutoVersaoLocal 1\n"
      "vidroLocal 0\naudioIdioma 30\nlegendaIdioma 2\n", reduzido);
  assert(dados_gravar("ajustes.txt",prefs));
  assert(dados_gravar("idiomas-206.txt", "1\n"));
  ajustes_dir(dados_dir());
  assert(!!ajustes_animacoes_reduzidas() == reduzido);
}

static void ligarConta(int indice) {
  if (!temConta) {
    // Sessão de teste sem validade fora deste processo. Não chamamos sync_iniciar.
    assert(dados_gravar("sessao.txt","teste.eyJzdWIiOiJwZXJmaWwtZmljdGljaW8ifQ.teste\nlocal\n0\n"));
    sessao_iniciar();
    assert(sessao_logada() && !strcmp(sessao_usuario(),"perfil-ficticio"));
    temConta = 1;
  }
  perfis_teste_definir(perfis, pins, 3, indice);
  perfis_manter_ativo();
  e21_biblioteca_estado_teste(E21_OK);
}

static void instalar(void) {
  comecar_marcar_dados();
  estreia21_iniciar(1);
  LoginTeste t = {.nuvem=1,.estado=SES_AGUARDANDO,.url="https://example.test/entrar",
                   .codigo="035 412",.pagina="example.test/tv",.segundosCodigo=295};
  login_teste_estado(&t);
  login_iniciar();
  estreia21_login(agora);
  assert(estreia21_capa() && !estreia21_aberta());
  avancar(520);
  assert(obter().tela == E21_NOVA && obter().qr && obter().codigo[0]);
  foto("01-boas-vindas");
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(login_estreia_painel());
  tecla(SDLK_ESCAPE);
  assert(estreia21_capa());
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(login_estreia_painel());
  tecla(SDLK_ESCAPE);
  assert(estreia21_capa());
  apontar(3);
  avancar(550);
  foto("02-companion");
  apontar(E21_BOTOES);
  t.estado = SES_LOGADO;
  login_teste_estado(&t);
  avancar(2500);
  assert(login_concluido());
  estreia21_fim_login();
  assert(!estreia21_aberta());
  ligarConta(1);
  perfilsel_continuar_ativo();
  // O app pode morrer entre a leitura do QR e a autorização do perfil.
  comecar_marcar_dados();
  estreia21_iniciar(1);
  assert(estreia21_perfil(agora));
  avancar(500);
  assert(obter().tela == E21_CONECTADA && obter().previaPerfil);
  foto("03-conta");
  apontar(0);
  tecla(SDLK_RETURN);
  assert(perfisedit_aberto() && !perfisedit_na_grade());
  avancar(360);
  foto("04-perfil");
  tecla(SDLK_ESCAPE);
  assert(!perfisedit_aberto() && obter().foco == 0);
  apontar(3);
  tecla(SDLK_RETURN);
  app_teste_convite_estreia();
  assert(estreia21_companion_ativo() && !estreia21_pediu_companion());
  avancar(520);
  foto("22-convite");
  tecla(SDLK_ESCAPE);
  avancar(540);
  assert(!estreia21_companion_ativo() && obter().foco == 3);
  apontar(2);
  tecla(SDLK_RETURN);
  assert(obter().tela == E21_BIBLIOTECA && obter().nLinhas == 5 && obter().nBotoes == 1);
  avancar(480);
  foto("05-biblioteca");
  tecla(SDLK_ESCAPE);
  assert(obter().foco == 2);
  apontar(E21_BOTOES + 1);
  tecla(SDLK_RETURN);
  assert(novidades21_aberto());
  avancar(390);
  novidades21_fechar();
  apontar(E21_BOTOES);
  tecla(SDLK_RETURN);
  assert(!estreia21_aberta() && estreia21_pediu_inicio() && !estreia21_pediu_inicio());
  assert(!estreia21_perfil(agora) && !avatar_store_existe(1));
}

static void dispensaAutomatica(void) {
  assert(dados_apagar("estreia-21.txt"));
  e21_registro_iniciar(0,0,NULL);
  for (int n=0; n<=1; n++) {
    perfis_exigir_escolha();
    perfis_teste_definir(perfis,pins,n,1);
    perfilsel_lote4_teste_rede(SYNC_PRONTO,0);
    perfilsel_iniciar();
    perfilsel_atualizar(.02f,agora);
    assert(perfilsel_concluido() && perfis_sem_escolha() && !perfis_precisa_escolher());
    assert(!app_teste_perfil_sincronizar(SYNC_PRONTO));
    assert(!app_teste_comp_restrito() && estreia21_perfil(agora));
    avancar(1800);
    assert(estreia21_aberta() && obter().tela == E21_CONECTADA);
    if (!n) {
      apontar(0);
      tecla(SDLK_RETURN);
      assert(avatar_studio_aberto());
      tecla(SDLK_ESCAPE);
      assert(!avatar_studio_aberto() && !avatar_store_existe(1));
    }
    // Uma confirmação efetiva de PIN deve interromper a dispensa.
    const int pinAgora[] = {1};
    perfis_teste_definir(perfis,pinAgora,1,1);
    assert(perfis_precisa_escolher() && app_teste_comp_restrito());
    passo(10);
    assert(!estreia21_aberta() && !estreia21_perfil(agora));
  }
  perfilsel_lote4_teste_rede(-1,0);
}

static void atualizar(void) {
  assert(dados_apagar("estreia-21.txt"));
  ligarConta(2);
  dadosTV(0);
  NvLook v1 = {1,3,0,2,0,1};
  assert(avatar_store_salvar(2,v1) == 0);
  comecar_marcar_dados();
  estreia21_iniciar(1);
  assert(!e21_registro_login());
  assert(estreia21_perfil(agora));
  assert(obter().tela == E21_MIGRANDO && !obter().etapa);
  if (!video) {
    SDL_Event e = {.type=SDL_WINDOWEVENT};
    e.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    evento(&e);
    avancar(10500);
    assert(!obter().progresso);
    e.window.event = SDL_WINDOWEVENT_FOCUS_GAINED;
    evento(&e);
  }
  foto("06-inicio");
  trecho(27);
  foto("07-antes");
  trecho(24);
  foto("08-transformacao");
  trecho(18);
  foto("09-transformacao");
  trecho(37);
  assert(obter().etapa == 1 && obter().nLinhas == 8);
  if (!video) {
    // Sem botões: OK, espaço e setas não mudam o andamento.
    assert(obter().nBotoes == 0);
    foto("10-sem-botoes");
    unsigned h = hash();
    tecla(SDLK_SPACE);
    tecla(SDLK_RETURN);
    tecla(SDLK_RIGHT);
    tecla(SDLK_DOWN);
    desenhar();
    assert(obter().tela == E21_MIGRANDO && obter().etapa == 1 && h == hash());
  }
  trecho(47);
  foto("11-ajustes");
  trecho(58);
  foto("12-movimento");
  trecho(60);
  foto("13-progresso");
  assert(obter().etapa == 8 && obter().tela == E21_MIGRANDO);
  trecho(38);
  assert(obter().tela == E21_COMPARAR && !obter().editado);
  foto("14-comparar");
  trecho(36);
  tecla(SDLK_RIGHT);
  trecho(25);
  assert(obter().foco == E21_BOTOES + 1);
  foto("15-anterior");
  tecla(SDLK_LEFT);
  trecho(28);
  if (video) { assert(!fclose(video)); video = NULL; }
  assert(avatar_store_carregar_receita(2,NULL) && !avatar_store_carregar_3d(2,NULL));
}

static void revisar(void) {
  E21Quadro antigo = obter();
  apontar(1);
  tecla(SDLK_RETURN);
  assert(obter().tela == E21_AJUSTES && obter().nLinhas == 5);
  antigo.ativar(E21_BOTOES, antigo.geracao);
  assert(obter().tela == E21_AJUSTES && estreia21_aberta());
  avancar(460);
  foto("16-ajustes");
  int idioma = e21_ajustes_valor(E21_AUDIO);
  tecla(SDLK_RIGHT);
  assert(e21_ajustes_valor(E21_AUDIO) != idioma);
  tecla(SDLK_ESCAPE);
  assert(e21_ajustes_valor(E21_AUDIO) == idioma && obter().foco == 1);
  tecla(SDLK_RETURN);
  apontar(E21_MOVIMENTO);
  tecla(SDLK_RIGHT);
  assert(e21_ajustes_valor(E21_MOVIMENTO) == 2); // Automático
  tecla(SDLK_RIGHT);
  assert(obter().reduzido);
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(obter().tela == E21_COMPARAR && ajustes_animacoes_reduzidas());
  tecla(SDLK_v);
  assert(obter().manual && obter().tela == E21_MIGRANDO);
  for (int i=0; i<8; i++) {
    assert(obter().etapa == i);
    tecla(SDLK_RETURN);
    if (i == 2) foto("17-etapas");
  }
  assert(obter().etapa == 8);
  tecla(SDLK_RETURN);
  assert(obter().tela == E21_COMPARAR);
  e21_biblioteca_estado_teste(E21_ALERTA);
  passo(16);
  assert(obter().tela == E21_PENDENTE);
  foto("18-pendente");
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(obter().tela == E21_COMPARAR && obter().linhas[2].estado == E21_ALERTA);
  e21_biblioteca_estado_teste(E21_OK);
  passo(16);
  apontar(0);
  tecla(SDLK_RETURN);
  assert(avatar_studio_aberto());
  avancar(400);
  foto("19-studio");
  tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  for (int i=0;i<6;i++) tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(!avatar_studio_aberto() && obter().editado);
  assert(avatar_store_carregar_receita(2,NULL) && !avatar_store_carregar_3d(2,NULL));
  foto("20-personalizado");
  tecla(SDLK_v);
  apontar(E21_BOTOES + 1);
  tecla(SDLK_RETURN);
  assert(obter().tela == E21_COMPARAR && obter().editado);
  apontar(E21_BOTOES + 2);
  tecla(SDLK_RETURN);
  assert(novidades21_aberto());
  avancar(1100);
  foto("21-novidades");
  novidades21_fechar();
  apontar(E21_BOTOES);
  avancar(390);
  desenhar();
  // A atualização parcial não deve oferecer a imagem anterior como novidade.
  // Repor os recursos e repetir tenta a prévia, sem adotar ou perder o rascunho.
  char arte[PATH_MAX];
  assert(realpath("deploy/app/art", arte));
  avatar_studio_liberar_previas();
  avatar_kit_dir(dados_dir());
  foto("23-studio-indisponivel");
  assert(obter().erro[0] && !strcmp(obter().botoes[0].rotulo,"Tentar de novo"));
  assert(!strcmp(obter().botoes[1].rotulo,"Manter o anterior"));
  avatar_kit_dir(arte);
  tecla(SDLK_RETURN);
  avancar(320);
  desenhar();
  assert(estreia21_aberta() && !obter().erro[0] && obter().editado);
  assert(!strcmp(obter().botoes[0].rotulo,"Usar novo avatar"));
  assert(avatar_store_carregar_receita(2,NULL) && !avatar_store_carregar_3d(2,NULL));
  // Uma falha do marcador nunca pode destruir o par PNG+receita clássico.
  char bloqueio[1024];
  assert(dados_caminho(bloqueio,sizeof bloqueio,"estreia-21.txt.tmp"));
  assert(!mkdir(bloqueio,0700));
  tecla(SDLK_RETURN);
  assert(estreia21_aberta() && obter().erro[0] && !estreia21_pediu_inicio());
  assert(avatar_store_carregar_receita(2,NULL) && !avatar_store_carregar_3d(2,NULL));
  assert(!rmdir(bloqueio));
  tecla(SDLK_RETURN);
  assert(!estreia21_aberta() && estreia21_pediu_inicio());
  NvLook3D novo;
  assert(avatar_store_carregar_3d(2,&novo) && novo.id == 0);
  assert(!estreia21_perfil(agora));
}

static void preservar(void) {
  ligarConta(1);
  dadosTV(0);
  assert(avatar_store_salvar(1,avatar_kit_exemplo(3)) == 0);
  assert(estreia21_perfil(agora));
  assert(obter().tela == E21_MIGRANDO);
  // OK não pula a transformação. Segurado até o fim, também não aceita a foto.
  chave(SDL_KEYDOWN, SDLK_RETURN);
  assert(obter().tela == E21_MIGRANDO);
  for (int i=0; i<45; i++) avancar(250);
  assert(obter().tela == E21_COMPARAR);
  for (int i=0; i<8; i++) chave(SDL_KEYDOWN, SDLK_RETURN);
  chave(SDL_KEYUP, SDLK_RETURN);
  assert(estreia21_aberta());
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(!estreia21_aberta() && avatar_store_carregar_receita(1,NULL));
  assert(!estreia21_perfil(agora));
  ligarConta(3);
  assert(perfil_infantil_definir(3,1) && !estreia21_perfil(agora));
  assert(perfil_ajustes_travar(3,1) && perfil_ajustes_travados(3) && !estreia21_perfil(agora));
  assert(perfil_ajustes_travar(3,0));
  assert(perfil_infantil_definir(3,0));
  assert(estreia21_perfil(agora));
  // Se o servidor exigir outra autorização durante a migração, o rascunho
  // deve desaparecer junto com o convite. A escolha continua pendente.
  tecla(SDLK_ESCAPE);
  assert(obter().tela == E21_COMPARAR);
  apontar(3);
  tecla(SDLK_RETURN);
  app_teste_convite_estreia();
  assert(estreia21_companion_ativo());
  perfis_exigir_escolha();
  assert(app_teste_comp_restrito());
  passo(10);
  assert(!estreia21_aberta() && !companionui_aberta() && !estreia21_perfil(agora));
  perfis_manter_ativo();
  assert(estreia21_perfil(agora));
  perfis_invalidar_token();
  passo(50);
  assert(estreia21_aberta());
  perfis_invalidar_sessao();
  passo(50);
  assert(!estreia21_aberta() && !avatar_store_existe(3));
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  const char *base = getenv("NUVIO_DADOS");
  assert(base && *base);
  char dir[1024];
  assert(snprintf(dir,sizeof dir,"%s/estreia-XXXXXX",base) < (int)sizeof dir);
  assert(mkdtemp(dir) && !setenv("NUVIO_DADOS",dir,1));
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(),dir));
  dadosTV(0);
  shot = fluxo00_shot_iniciar("Fluxo 00 · Estreia 2.1");
  pixels = malloc(SHOT_W*SHOT_H*4);
  assert(pixels);
  if (getenv("NV_ESTREIA_VIDEO_FD3")) { video = fdopen(3,"wb"); assert(video); }
  char arte[PATH_MAX];
  assert(realpath("deploy/app/art",arte));
  gfx_icones_dir(arte);
  logoapp_iniciar(arte);
  login_recursos(arte);
  novidades21_dir(arte);
  avatar_kit_dir(arte);
  ponteiro_iniciar();
  instalar();
  dispensaAutomatica();
  atualizar();
  revisar();
  preservar();
  estreia21_liberar();
  avatar_store_liberar();
  login_soltar();
  free(pixels);
  fluxo00_shot_encerrar(shot);
  puts("estreia21_shot: fluxo nativo, persistência, animação e perfis OK");
  return 0;
}
