// Fluxo 11: a previa responde a duas escolhas independentes. So OK altera o perfil.
#include "../src/ajustes.c"
#include <assert.h>

static void tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  ajustes_evento(&e);
  for (int i = 0; i < 90; i++) ajustes_atualizar(1.0f / 60, 0);
}

static int item(int op) {
  for (int i = 0; i < AJ_N_TELA; i++) if (TELA[i].tipo == IT_OPC && TELA[i].op == op) return i;
  return -1;
}

static unsigned previa(int op) {
  PvEst e;
  pgPrevia(&e, op, pcAlvo(op), PV_H21);
  assert(e.peca && e.opFoco == op && !strcmp(PECAS[e.peca - 1].nome, "revela"));
  return pcChave(&e);
}

static void editar(int op) {
  char nome[128];
  float y, h;
  int i = item(op);
  assert(i > 0 && ajOpcaoDisponivel(op) && !inativa(op));
  int menu = triDono(i);
  assert(menu > 0 && visivel(menu) && visivel(i));
  assert(!strcmp(TELA[menu].titulo, "Botões do player") && !strcmp(uxCaminho(op), "Reprodução"));
  assert(ajustes_escopo(op) == ESC_PERFIL_LOCAL && !ajustePortavel(op));
  assert(ajTipo(op) == AJL_ESC && nValores(op) == 2 && valorPadrao[op] == 0);
  assert(emDoItem(menu) && rpEmblema(op, 0) && rpEmblema(op, 1) && rpEmblema(op, 0) != rpEmblema(op, 1));
  unsigned antes = previa(op);
  assert(ajustes_teste_escolha(i, 1, nome, sizeof nome, &y, &h));
  assert(pcAlvo(op) == 1 && valor[op] == 0 && previa(op) != antes);
  tecla(SDLK_ESCAPE);
  assert(!uxEditor && valor[op] == 0 && previa(op) == antes);
  assert(ajustes_teste_escolha(i, 1, nome, sizeof nome, &y, &h));
  tecla(SDLK_RETURN);
  assert(!uxEditor && valor[op] == 1 && previa(op) != antes);
}

static void verificarAusencia(int lado, int info) {
  assert(!ajOpcaoDisponivel(lado) && !ajOpcaoDisponivel(info));
  assert(!visivel(item(lado)) && !visivel(item(info)) && !visivel(triDono(item(info))));
  assert(!visivelSemMaisDep(item(lado), 1) && !visivelSemMaisDep(item(info), 1));
  assert(!ajustes_op_definir(lado, 1) && !ajustes_op_definir(info, 1));
}

int main(int argc, char **argv) {
  assert(argc == 2 && SDL_Init(SDL_INIT_TIMER) == 0);
  assert(setenv("NUVIO_DADOS", argv[1], 1) == 0);
  dados_iniciar(argv[1]);
  snprintf(dirAjustes, sizeof dirAjustes, "%s", argv[1]);
  player_dir(argv[1]); fontefalha_dir(argv[1]);
  ajustes_iniciar();
  const int lado = AJ_PLR_BOTOES_LADO, info = AJ_PLR_INFO_POS;
#ifdef NV_DESKTOP_UI
  assert(layout_desktop_ativo());
  verificarAusencia(lado, info);
  SDL_Quit();
  puts("PASS: controles exclusivos da TV ausentes no desktop.");
  return 0;
#endif
  assert(!strcmp(CHAVE[lado], "plrBotoesLadoLocal") && !strcmp(CHAVE[info], "plrInfoPosLocal"));
  assert(!strcmp(CHAVE[AJ_RELOGIO_PESO], "relogioPesoLocal"));
  assert(rpEmblema(AJ_RELOGIO_PESO, 0) && rpEmblema(AJ_RELOGIO_PESO, 1));
  assert(rpEmblema(AJ_RELOGIO_PESO, 0) != rpEmblema(AJ_RELOGIO_PESO, 1));
  assert(rpEmblema(AJ_FONTE_TEXTO, 3) && rpEmblema(AJ_FONTE_TEXTO, 1) != rpEmblema(AJ_FONTE_TEXTO, 3));
  assert(!ajustes_relogio_negrito());
  assert(ajustes_op_definir(AJ_RELOGIO_PESO, 1) && ajustes_relogio_negrito());
  assert(!ajustes_player_botoes_esquerda() && !ajustes_player_info_acima());
  assert(ajustes_plr_formato() == PLR_FMT_MARCAS && ajustes_plr_formato_pos() == PLR_POS_CANTO);
  assert(ajustes_op_definir(AJ_PLR_FORMATO_POS, PLR_POS_ABAIXO));
  editar(lado);
  assert(ajustes_player_botoes_esquerda() && !ajustes_player_info_acima());
  editar(info);
  assert(ajustes_player_botoes_esquerda() && ajustes_player_info_acima());
  assert(ajustes_relogio_negrito());
  assert(ajustes_op_definir(AJ_RELOGIO_PESO, 0) && !ajustes_relogio_negrito());
  assert(ajustes_player_botoes_esquerda() && ajustes_player_info_acima());
  assert(ajustes_plr_formato_pos() == PLR_POS_ABAIXO);

  unsigned chaves[4];
  for (int k = 0; k < 4; k++) {
    assert(ajustes_op_definir(lado, k & 1) && ajustes_op_definir(info, k >> 1));
    ajustes_perfil_guardar(k + 1);
    chaves[k] = previa(lado);
    for (int j = 0; j < k; j++) assert(chaves[j] != chaves[k]);
  }
  ajustes_teste_layout(1);
  for (int k = 3; k >= 0; k--) {
    ajustes_perfil_padrao();
    ajustes_perfil_restaurar(k + 1);
    assert(ajustes_plr_formato_pos() == PLR_POS_ABAIXO);
    assert(ajustes_player_botoes_esquerda() == (k & 1) && ajustes_player_info_acima() == (k >> 1));
    assert(previa(info) == chaves[k]);
  }
  layout_modo_definir(1);
  verificarAusencia(lado, info);
  SDL_Quit();
  puts("PASS: botoes e informacoes do player, previa, Voltar, OK e quatro perfis locais.");
  return 0;
}
