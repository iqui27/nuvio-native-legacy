#include "fluxo00_shot_common.h"
#include "../src/ajustes.c"
#include "dados.h"
#include "companionui.h"
#include "idiomacod.h"
#include "gpunivel.h"
#include "nvtmp.h"
#include <time.h>

#include "perfis.h"
static const ContaPerfil anfitriao = {.nome = "Alex"};
#define perfis_item_ativo() (&anfitriao)
#define time(p) ((time_t)77580)
#include "../src/salaui.c"
#undef time
#undef perfis_item_ativo

static Fluxo00Shot shot;
static const char *assets, *outDir;

static void prepararSala(void) {
  static const char *nomes[] = {"Arrival", "Interstellar", "Blade Runner 2049", "Nope"};
  static const char *metas[] = {"2016 · Ficção", "2014 · Ficção", "2017 · Ficção", "2022 · Mistério"};
  static const char *arquivos[] = {"arrival", "interstellar", "blade-runner-2049", "nope"};
  aberta = 1;
  semRede = semBaralho = suFoco = viaCompanion = 0;
  transicaoMs = SU_TRANSICAO_MS;
  verificarEm = 2000;
  tempoMs = 1;
  nCartas = 12;
  sala_iniciar(&sala, nCartas);
  assert(sala_mensagem(&sala,"j:111111111111:Alex") == SALA_OK);
  assert(sala_mensagem(&sala,"j:222222222222:Rin") == SALA_OK);
  assert(sala_mensagem(&sala,"j:333333333333:Sam") == SALA_OK);
  strcpy(suConvite,"Jo");
  strcpy(suUrl,"http://192.0.2.1:47802/ABCD4821");
  strcpy(suCodigo,"4821");
  for (int i=0; i<4; i++) {
    strcpy(cartas[i].titulo,nomes[i]);
    strcpy(cartas[i].meta,metas[i]);
    snprintf(cartas[i].poster,sizeof cartas[i].poster,"%s/%s-poster.jpg",assets,arquivos[i]);
  }
  assert(abrirTela());
  if (!reduzido()) {
    assert(suTela.durMs == 500);
    for (int i = 0; i < 32; i++) modal21_p5_atualizar(&suTela, 0.016f);
  }
  assert(suTela.estado == M21_ABERTO);
}

static void quadro(const char *estado, int vidro) {
  char caminho[1024], fundo[512];
  snprintf(fundo,sizeof fundo,"%s/l1-conta-e-servicos-nivel-1-limpo-%s.png",assets,vidro ? "vidro" : "solido");
  int folha = estado[0] == 'E';
  if (folha) snprintf(fundo, sizeof fundo, "%s/BPG9N-limpo.png", assets);
  /* Só grave a folha quando o fundo real e as texturas já estiverem na GPU. */
  Uint32 inicio = SDL_GetTicks();
  int pronta = 0;
  for (int i=0; i<16 || SDL_GetTicks() - inicio < 20000u; i++) {
    fluxo00_shot_quadro(shot, 1000);
    unsigned faltas = tex_n_falta;
    int textos = txt_pendentes;
    GLuint tex = tex_obter_larg(fundo, SHOT_W);
    if (tex) gfx_textura((GfxRect){0,0,SHOT_W,SHOT_H}, tex);
    gfx_modal_blur_invalidar();
    if (folha) {
      int enviado = !strcmp(estado, "E03a");
      companionui_busca_previa(enviado ? "Alex" : NULL, suUrl, "21:33", "A", NV_C_PROFILE_1, 0, enviado ? 424u : 0u);
    } else salaui_desenhar();
    if (i >= 15 && tex && tex_n_falta == faltas && txt_pendentes == textos) {
      pronta = 1;
      break;
    }
    SDL_Delay(8);
  }
  assert(pronta && "Cena de Sala ou Companion incompleta");
  assert(gfx_modal_blur_passadas <= (vidro ? 2 : 0));
  snprintf(caminho,sizeof caminho,"%s/%s-%s.png",outDir,estado,vidro ? "G" : "S");
  fluxo00_shot_png(shot,caminho);
  puts(caminho);
}

static void transicao(int vidro, int unanime, int rm) {
  const int votos[][4] = {{2,3,1,2}, {4,2,1,0}};
  const char *nome = unanime ? "T1" : "T2";
  char id[32], msg[64];
  valor[AJ_ANIM] = rm;
  prepararSala();
  // Uma rodada completa entre dois desenhos da TV. A transição começa
  // no quadro de entrada que estava na tela quando os votos chegaram.
  Sala inicio = sala;
  assert(sala_mensagem(&sala, "j:444444444444:Jo") == SALA_OK);
  assert(sala_comecar(&sala));
  for (int c = 3; c >= 0; c--) {
    for (int i = 0; i < 4; i++) {
      snprintf(msg, sizeof msg, "v:%s%s:%d:%d", sala.g[i].pub, sala.g[i].seg, c, i < votos[unanime][c]);
      assert(sala_mensagem(&sala, msg) == SALA_OK);
    }
  }
  if (!unanime) sala_encerrar(&sala);
  publicarMudanca(&inicio);
  assert(sala.fase == (unanime ? SALA_DECIDIDO : SALA_SEM_ACORDO));
  if (rm) {
    assert(transicaoMs == 160 && interativa());
    snprintf(id, sizeof id, "%s-RM", nome);
    quadro(id, vidro);
    return;
  }
  assert(transicaoMs == 0 && !interativa());
  snprintf(id, sizeof id, "%s-00", nome);
  quadro(id, vidro);
  salaui_atualizar(0.080f);
  assert(transicaoMs == 80 && !interativa());
  snprintf(id, sizeof id, "%s-50", nome);
  quadro(id, vidro);
  salaui_atualizar(0.080f);
  assert(transicaoMs == 160 && interativa());
  snprintf(id, sizeof id, "%s-100", nome);
  quadro(id, vidro);
  quadro(unanime ? "S02" : "S03", vidro);
}

static void tecla(SDL_Keycode codigo) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = codigo;
  assert(salaui_evento(&e));
  e.type = SDL_KEYUP;
  // Escape fecha a sala no KEYDOWN, antes de receber o KEYUP.
  assert(salaui_evento(&e) == (codigo != SDLK_ESCAPE));
}

static void estados(int vidro) {
  valor[AJ_ANIM] = 0;
  prepararSala();
  viaCompanion = 1;
  quadro("S01a", vidro);
  tecla(SDLK_RIGHT);
  assert(suFoco == 1);
  tecla(SDLK_RETURN);
  assert(!viaCompanion && suFoco == 0);
  quadro("S01", vidro);
  suConvite[0] = 0;
  semBaralho = 1;
  nCartas = sala.nCartas = 0;
  quadro("S04", vidro);
  semRede = 1;
  const char *convidados[SALA_GENTE_MAX];
  assert(suConvidados(&sala, convidados) == 2);
  assert(!strcmp(convidados[0], "Rin") && !strcmp(convidados[1], "Sam"));
  quadro("S05", vidro);
  suAtivar(0, 0);
  assert(salaui_pediu_ajustes() == SALAUI_REDE);
  salaui_verificar_destino(SALAUI_REDE);
  assert(aberta && suspensa);
  salaui_verificar_destino(0); // Outra rota, por exemplo Busca pelo Companion.
  assert(!aberta && !suspensa);
  salaui_atualizar(0.2f);
  for (int i = 0; i < 2; i++) {
    transicao(vidro, 1, i);
    transicao(vidro, 0, i);
  }
  tecla(SDLK_ESCAPE);
  assert(!aberta && suTela.estado == M21_FECHADO);
  valor[AJ_ANIM] = 0;
  quadro("E03a", vidro);
  quadro("E03", vidro);
}

int main(void) {
  char dir[1024];
  assets = getenv("F09_C4_ASSETS");
  outDir = getenv("F09_C4_STAGE");
  assert(assets && outDir);
  snprintf(dir,sizeof dir,"%s/f09-c4-XXXXXX",nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS",dir,1);
  setenv("TZ","UTC",1);
  tzset();
  dados_iniciar(dir);
  shot = fluxo00_shot_iniciar("F09 C4");
  layout_tela_definir(SHOT_W,SHOT_H);
  gfx_icones_dir("deploy/app/art");
  ajustes_recursos("deploy/app/art");
  snprintf(dirAjustes,sizeof dirAjustes,"%s",dir);
  ajustes_iniciar();
  gpun_definir_nivel(0);
  valor[AJ_VIDRO_FOSCO] = 1;
  valor[AJ_VIDRO_QUALIDADE] = 2;
  valor[AJ_VIDRO_CONTORNO] = 0;
  valor[AJ_TEMA] = AJ_TEMA_SEGURO;
  ajustes_acento_entrada(1);
  valor[AJ_IDIOMA] = IDIOMA_PT + 1;
  for (int vidro=1; vidro>=0; vidro--) {
    ajustes_definir_vidro(vidro);
    estados(vidro);
  }
  fluxo00_shot_fechar(shot);
  return 0;
}
