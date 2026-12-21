// Fluxo 07 · G-14 a G-16. Folhas de produção, com os perfis e as regras locais.
#include "fluxo00_shot_common.h"
#include "fluxo07_shot_texturas.h"
#include "admin.h"
#include "ajustes.h"
#include "dados.h"
#include "nv_tokens.h"
#include "perfilinfantil.h"
#include "perfilregras.h"
#include "perfis.h"
#include "teclado.h"

extern void perfis_teste_definir(const char *const *, const int *, int, int);
extern void ajustes_teste_perfil_origem(void);
extern int ajustes_teste_perfil_na_origem(void);
extern int ajustes_teste_perfil_foco(int *tela, int *perfil, int *regra, int *total);
extern void ajustes_teste_perfil_hora(const char *hhmm);
extern void teclado_teste_sistema(const char *texto);

// IDs devolvidos por ajustes_ux_perfil.inc em AJUSTES_TESTE.
enum { PF_MENU = 1, PF_EDITAR, PF_COPIAR, PF_INFANTIL, PF_CONFIRMA };
enum { PL_EDITAR_OUTRO = 2, PL_COPIAR, PL_RESTAURAR, PL_INFANTIL, PL_TERMINAR,
       PL_RESTAURAR_ED, PL_PERFIL, PL_COPIAR_AGORA, PL_SIM, PL_NAO, PL_REGRA = 14 };
enum { ANA = 1, BRUNO, CLARA, KIDS };

static Fluxo00Shot shot;
static Uint32 agora;
static const char *saida;
static int vidro;

static void passo(void) {
  agora += 32;
  fluxo00_shot_quadro(shot, agora);
  ajustes_atualizar(0.032f, agora);
}

static void tecla(SDL_Keycode codigo) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = codigo;
  ajustes_evento(&e);
  e.type = SDL_KEYUP;
  ajustes_evento(&e);
  passo();
}

static void origem(void) {
  assert(ajustes_teste_perfil_na_origem());
  assert(!ajustes_quer_sair() && !ajustes_pediu_trocar_perfil() && !teclado_aberto());
  assert(perfis_ativo() == ANA);
}

static void foco(int tela, int id, int perfil, int regra, int total) {
  int atual, alvo, marca, linhas;
  int linha = ajustes_teste_perfil_foco(&atual, &alvo, &marca, &linhas);
  assert(atual == tela && linha == id && linhas == total);
  assert(alvo == perfil && marca == regra);
  assert(!teclado_aberto() && !ajustes_quer_sair() && perfis_ativo() == ANA);
}

static void menu(int id) {
  foco(PF_MENU, id, 0, -1, ajustes_edicao_perfil() ? 2 : 5);
}

static void capturar(const char *nome, const char *chave) {
  char caminho[1024];
  // Cada ação pode ter agendado um aviso pelo relógio real da SDL.
  Uint32 aposAvisos = SDL_GetTicks() + 5000;
  if (!SDL_TICKS_PASSED(agora, aposAvisos)) agora = aposAvisos;
  for (int i = 0; i < 28; i++) passo();
  // A rasterização tem orçamento por quadro e os ícones carregam em segundo plano.
  enum { QUADROS_COMPLETOS = 4 };
  int completos = 0;
  for (int i = 0; i < 120; i++) {
    passo();
    int antes = txt_pendentes;
    ajustes_desenhar(agora);
    int texturas = fluxo07_aguardar_texturas(nome);
    completos = txt_pendentes == antes && !texturas ? completos + 1 : 0;
    if (completos == QUADROS_COMPLETOS) break;
    SDL_Delay(4);
  }
  assert(completos == QUADROS_COMPLETOS);
  assert(ajustes_idioma() == 1 && ajustes_vidro() == vidro && ajustes_relogio_ligado());
  assert(ajustes_tamanho_ui() == 1.0f && ajustes_escala_texto() == 1.0f);
  if (!vidro || gfx_efeitos_minimos())
    assert(!gfx_modal_blur_capturas && !gfx_modal_blur_passadas);
  char *config = dados_ler("ajustes.txt");
  assert(config && strstr(config, "tamanhoUiLocal 0\n") && strstr(config, "escalaTextoVersaoLocal 2\n"));
  assert(strstr(config, "escalaTextoLocal 2\n") && strstr(config, vidro ? "vidroLocal 0\n" : "vidroLocal 1\n"));
  assert(snprintf(caminho, sizeof caminho, "%s/ajustes-folhas.txt", saida) < (int)sizeof caminho);
  FILE *arquivo = fopen(caminho, "w");
  assert(arquivo && fputs(config, arquivo) >= 0 && fclose(arquivo) == 0);
  free(config);
  assert(snprintf(caminho, sizeof caminho, "%s/after-g-%s.png", saida, nome) < (int)sizeof caminho);
  fluxo00_shot_png(shot, caminho);
  printf("G-%s locale=en foco=%s material=%s tamanhoUiLocal=0 UI=%.0f%% escalaTextoLocal=2 Texto=%.0f%% "
         "effectsLevel=%s blur=%dx%d capturasModal=%d passadasModal=%d\n",
         nome, chave, vidro ? "vidro" : "solido", 100 * ajustes_tamanho_ui(), 100 * ajustes_escala_texto(),
         gfx_efeitos_minimos() ? "minimos" : gfx_efeitos_leves() ? "leves" : "completos",
         gfx_modal_blur_w, gfx_modal_blur_h, gfx_modal_blur_capturas, gfx_modal_blur_passadas);
}

static void perfisDaConta(int infantil) {
  static const char *const nomes[] = { "Ana", "Bruno", "Clara", "Kids" };
  static const unsigned cores[] = { NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3, NV_C_PROFILE_4 };
  static const int pins[] = { 0, 1, 0, 0 };
  // A prancha G-16 mostra apenas Kids e Clara abaixo de Ana. Kids continua com índice 4.
  static const char *const reduzida[] = { "Ana", "Kids", "Clara" };
  if (infantil) {
    perfis_teste_definir(reduzida, NULL, 3, ANA);
    ((ContaPerfil *)perfis_item(1))->indice = KIDS;
  } else {
    perfis_teste_definir(nomes, pins, 4, ANA);
  }
  for (int i = 0; i < perfis_n(); i++) {
    ContaPerfil *p = (ContaPerfil *)perfis_item(i);
    snprintf(p->corHex, sizeof p->corHex, "#%06X", cores[p->indice - 1] >> 8);
  }
  assert(perfis_principal() == ANA && perfis_ativo() == ANA);
  assert(perfil_infantil_definir(KIDS, 1) && perfil_ajustes_travar(KIDS, 1));
  assert(!perfil_infantil(CLARA) && perfil_ajustes_travados(KIDS));
}

static void testarPerfil(void) {
  ajustes_teste_perfil_origem();
  origem();
  tecla(SDLK_RETURN);
  menu(PL_EDITAR_OUTRO);
  tecla(SDLK_UP); // A linha informativa de Ana não recebe foco.
  menu(PL_EDITAR_OUTRO);
  capturar("14-V2zeM", "ajustes:perfil:editar-outro");
  menu(PL_EDITAR_OUTRO);
  tecla(SDLK_RETURN);
  foco(PF_EDITAR, PL_PERFIL, BRUNO, -1, 3);
  tecla(SDLK_ESCAPE);
  menu(PL_EDITAR_OUTRO);
  tecla(SDLK_DOWN);
  menu(PL_COPIAR);
  tecla(SDLK_RETURN);
  foco(PF_COPIAR, PL_PERFIL, BRUNO, -1, 4);
  tecla(SDLK_RETURN);
  for (int i = 0; i < 3; i++) tecla(SDLK_DOWN);
  foco(PF_COPIAR, PL_COPIAR_AGORA, 0, -1, 4);
  tecla(SDLK_RETURN);
  foco(PF_CONFIRMA, PL_NAO, 0, -1, 2);
  tecla(SDLK_ESCAPE);
  foco(PF_COPIAR, PL_COPIAR_AGORA, 0, -1, 4);
  tecla(SDLK_ESCAPE);
  menu(PL_COPIAR);
  tecla(SDLK_DOWN);
  menu(PL_RESTAURAR);
  tecla(SDLK_RETURN);
  foco(PF_CONFIRMA, PL_NAO, 0, -1, 2);
  tecla(SDLK_ESCAPE);
  menu(PL_RESTAURAR);
  tecla(SDLK_ESCAPE);
  origem();
}

static void testarEdicao(void) {
  assert(admin_pin_definir("4821"));
  teclado_teste_modos(0, 0, 0);
  tecla(SDLK_RETURN);
  menu(PL_EDITAR_OUTRO);
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  foco(PF_EDITAR, PL_PERFIL, KIDS, -1, 3);
  tecla(SDLK_RETURN);
  assert(teclado_aberto() && teclado_mascarado() && !ajustes_edicao_perfil());
  tecla(SDLK_ESCAPE);
  foco(PF_EDITAR, PL_PERFIL, KIDS, -1, 3);
  assert(!ajustes_edicao_perfil());
  tecla(SDLK_RETURN);
  assert(teclado_aberto() && teclado_mascarado());
  teclado_teste_sistema("4821");
  for (int i = 0; i < 12 && teclado_foco_tipo() != TECLADO_FOCO_ACOES; i++) tecla(SDLK_DOWN);
  assert(teclado_foco_tipo() == TECLADO_FOCO_ACOES);
  for (int i = 0; i < 3; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  origem();
  assert(ajustes_edicao_perfil() == KIDS);
  tecla(SDLK_RETURN);
  menu(PL_TERMINAR);
  capturar("15-qr8MN", "ajustes:perfil:terminar");
  menu(PL_TERMINAR);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  menu(PL_RESTAURAR_ED);
  tecla(SDLK_RETURN);
  foco(PF_CONFIRMA, PL_NAO, 0, -1, 2);
  tecla(SDLK_ESCAPE);
  menu(PL_RESTAURAR_ED);
  tecla(SDLK_ESCAPE);
  origem();
  assert(ajustes_edicao_perfil() == KIDS);
  tecla(SDLK_RETURN);
  menu(PL_TERMINAR);
  tecla(SDLK_RETURN);
  origem();
  assert(!ajustes_edicao_perfil() && perfil_ajustes_travados(KIDS));
}

static void testarInfantil(void) {
  static const int regras[PR_N] = { 120, 10, 0, 1, 0 };
  // A lista é republicada com Kids em primeiro. O foco acompanha o perfil.
  tecla(SDLK_RETURN);
  menu(PL_EDITAR_OUTRO);
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  foco(PF_EDITAR, PL_PERFIL, KIDS, -1, 3);
  perfisDaConta(1);
  passo();
  foco(PF_EDITAR, PL_PERFIL, KIDS, -1, 2);
  tecla(SDLK_DOWN);
  foco(PF_EDITAR, PL_PERFIL, CLARA, -1, 2);
  tecla(SDLK_ESCAPE);
  menu(PL_EDITAR_OUTRO);
  for (int i = 0; i < PR_N; i++) assert(perfil_regra_definir(KIDS, i, regras[i]));
  for (int i = 0; i < 4; i++) tecla(SDLK_DOWN);
  menu(PL_INFANTIL);
  tecla(SDLK_RETURN);
  foco(PF_INFANTIL, PL_PERFIL, KIDS, -1, 7);
  capturar("16-wjnri", "ajustes:infantil:kids");
  foco(PF_INFANTIL, PL_PERFIL, KIDS, -1, 7);
  tecla(SDLK_DOWN);
  foco(PF_INFANTIL, PL_PERFIL, CLARA, -1, 7);
  for (int i = 0; i < PR_N; i++) {
    tecla(SDLK_DOWN);
    foco(PF_INFANTIL, PL_REGRA, KIDS, i, 7);
    assert(perfil_regra(KIDS, i) == regras[i]);
  }
  tecla(SDLK_DOWN);
  foco(PF_INFANTIL, PL_REGRA, KIDS, PR_FILMES, 7);
  // O primeiro Back descarta a alteração e volta à mesma regra.
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  tecla(SDLK_ESCAPE);
  foco(PF_INFANTIL, PL_REGRA, KIDS, PR_FILMES, 7);
  assert(perfil_regra(KIDS, PR_FILMES) == 0);

  int filmesAna = perfil_regra(ANA, PR_FILMES);
  int filmesClara = perfil_regra(CLARA, PR_FILMES);
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  foco(PF_INFANTIL, PL_REGRA, KIDS, PR_FILMES, 7);
  assert(perfil_regra(KIDS, PR_FILMES) == 10);
  assert(perfil_regra(ANA, PR_FILMES) == filmesAna && perfil_regra(CLARA, PR_FILMES) == filmesClara);

  // A publicação remove Kids antes do OK. O rascunho não pode atingir Clara.
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT);
  const char *const restantes[] = { "Ana", "Clara" };
  perfis_teste_definir(restantes, NULL, 2, ANA);
  ((ContaPerfil *)perfis_item(1))->indice = CLARA;
  tecla(SDLK_RETURN);
  foco(PF_INFANTIL, PL_PERFIL, CLARA, -1, 1);
  assert(!perfil_infantil(CLARA) && perfil_regra(CLARA, PR_FILMES) == filmesClara);
  assert(perfil_regra(KIDS, PR_FILMES) == 10 && perfil_regra(ANA, PR_FILMES) == filmesAna);
  tecla(SDLK_ESCAPE);
  menu(PL_INFANTIL);
  tecla(SDLK_ESCAPE);
  origem();
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  vidro = getenv("NV_F07_SOLIDO") == NULL;
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  char conf[512];
  snprintf(conf, sizeof conf, "idioma 1\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\n"
           "tamanhoUiLocal 0\nescalaTextoVersaoLocal 2\nescalaTextoLocal 2\nrelogioTelaLocal 0\n"
           "vidroLocal %d\nvidroFoscoLocal 1\nvidroQualidadeLocal 2\n", !vidro);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("ajustes.txt", conf));
  ajustes_dir(dados);
  shot = fluxo00_shot_iniciar("fluxo07-lote4-folhas");
  char pasta[4096];
  assert(realpath("deploy/app/art", pasta));
  gfx_icones_dir(pasta);
  perfisDaConta(0);
  assert(ajustes_iniciar());
  ajustes_teste_perfil_hora("20:14");
  agora = SDL_GetTicks();
  passo();
  testarPerfil();
  testarEdicao();
  testarInfantil();
  ajustes_encerrar();
  fluxo00_shot_fechar(shot);
  return 0;
}
