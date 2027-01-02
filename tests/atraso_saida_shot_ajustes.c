// Ajustes › Esta TV › Equipamentos › Saídas de áudio com o atraso por saída
// (O29-2): navegação, Zerar atraso e a captura. Ver tests/atraso_saida_shot.sh.
#include "../src/ajustes.c"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "menu.h"
#include "atraso_saida_shot.h"

static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    ajustes_atualizar(1.f / 60, SDL_GetTicks());
    glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, 1920, 1080);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    ajustes_desenhar(SDL_GetTicks());
    menu_definir_destino(MENU_AJUSTES);
    menu_desenhar(SDL_GetTicks());
    SDL_Delay(12);   // o toque do OK anda no relogio
  }
}

static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ajustes_evento(&e);
  e.type = SDL_KEYUP;   // o OK só age ao soltar (toque da linha)
  ajustes_evento(&e);
  quadros(20);
}
int main(int argc, char **argv) {
  const char *dir = argc > 1 ? argv[1] : "/tmp";
  const char *dados = getenv("NUVIO_DADOS");
  abrirGl();
  dados_iniciar(dados);
  { char caminho[700]; FILE *f;
    snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dados);
    f = fopen(caminho, "w"); assert(f); fprintf(f, "idioma 0\n"); fclose(f); }
  player_dir(dados);
  ajustes_dir(dados);
  ajustes_recursos("deploy/app/art");
  layout_modo_definir(0);
  ajustes_iniciar();
  montarTela();

  { const int t[] = { 2, 29, 8 };
    const char *n[] = { "", "Soundbar da sala", "Fone Bluetooth" };
    som_lista_definir(t, n, 3, 29); }
  som_atraso_definir(SOM_SOUNDBAR, 100);
  som_atraso_definir(SOM_FONE, 150);

  int op = psItemDe(AJ_EQUIPAMENTOS), m = triDono(op);
  focarSecao(secDoItem[m]);
  triIlha = TRI_LISTA; triUtil = 0; triPai = paiDoItem[m]; triSubmenu = m;
  focar(op);
  psL = 1.0f; psPag = psDoMenu(m);
  assert(psAtiva() && eqEh(psQuer()));
  eqGarantir(1);
  tecla(SDLK_RETURN);
  assert(eqPag == EQ_PAG_SAIDAS && eqEst.sonda.saidasN == 3);
  assert(!strcmp(eqEst.sonda.saidas[0].nome, "Soundbar da sala") && eqEst.sonda.saidas[0].ativa);
  assert(eqSomGrupo[0] == SOM_SOUNDBAR && eqSomGrupo[1] == SOM_TV && eqSomGrupo[2] == SOM_FONE);
  assert(eqBotoesN() == 4);
  quadros(90); salvar(dir, "O29-2-ajustes");

  // OK na linha leva a "Zerar atraso" sem trocar a saída escolhida; subir volta nela.
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RETURN);
  assert(eqZona == 1 && eqListaFoco == 2 && eqBotaoFoco == 1);
  quadros(40); salvar(dir, "O29-2-ajustes-zerar-foco");
  tecla(SDLK_RETURN);
  assert(!som_atraso(SOM_FONE) && som_atraso(SOM_SOUNDBAR) == 100);
  quadros(40); salvar(dir, "O29-2-ajustes-zerado");
  tecla(SDLK_UP); assert(eqZona == 0 && eqListaFoco == 2);

  // A saída em uso muda: o foco segue o aparelho, não o número da linha.
  { const int t[] = { 2, 29, 8 };
    const char *n[] = { "", "Soundbar da sala", "Fone Bluetooth" };
    tecla(SDLK_UP); tecla(SDLK_UP); assert(eqZona == 0 && eqListaFoco == 0);   // Soundbar
    tecla(SDLK_RETURN); assert(eqZona == 1);
    som_lista_definir(t, n, 3, 8); eqAtualizar(0);   // fone em uso: a soundbar desce
    assert(eqZona == 1 && eqListaFoco == 2 && !strcmp(eqEst.sonda.saidas[2].nome, "Soundbar da sala"));
    // Ela sai: o foco volta para a lista.
    const int t2[] = { 2, 8 };
    const char *n2[] = { "", "Fone Bluetooth" };
    som_lista_definir(t2, n2, 2, 8); eqAtualizar(0);
    assert(eqZona == 0 && eqListaFoco >= 0 && eqListaFoco < 2);
    // Lista vazia: o foco não vai para -1.
    som_lista_definir(t2, n2, 0, 0); eqAtualizar(0);
    assert(eqListaFoco == 0);
    som_lista_definir(t, n, 3, 29); eqAtualizar(0);
    eqZona = 0; eqListaFoco = 2; eqBotaoFoco = 1; }

  // Os outros botões seguem nos seus lugares, com o Zerar no meio.
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT);
  assert(eqBotaoFoco == 3); tecla(SDLK_RETURN); assert(eqPag == EQ_PAG_INICIO);

  // O id é do aparelho, não da posição: ligar ou tirar outro não muda.
  { const int t[] = { 2, 29, 8 };
    const char *n[] = { "", "Soundbar da sala", "Fone Bluetooth" };
    char soundbar[64], fone[64];
    som_lista_definir(t, n, 3, 29); eqAtualizar(0);
    snprintf(soundbar, sizeof soundbar, "%s", eqEst.sonda.saidas[0].id);
    snprintf(fone, sizeof fone, "%s", eqEst.sonda.saidas[2].id);
    assert(strcmp(soundbar, fone) && strncmp(soundbar, "dev-", 4));
    const int t2[] = { 8, 29 };
    const char *n2[] = { "Fone Bluetooth", "Soundbar da sala" };
    som_lista_definir(t2, n2, 2, 29); eqAtualizar(0);
    assert(!strcmp(eqEst.sonda.saidas[0].id, soundbar) && !strcmp(eqEst.sonda.saidas[1].id, fone)); }

  // Um teste salvo na soundbar: sem rota, ele não pode aparecer como desta saída.
  { const int t[] = { 29, 2, 8 };
    const char *n[] = { "Soundbar da sala", "", "Fone Bluetooth" };
    som_lista_definir(t, n, 3, 29); eqAtualizar(0);
    equip_teste_preparar(&eqEst, EQUIP_TESTE_51, 0, 0);
    assert(equip_teste_comecar(&eqEst));
    while (eqEst.teste.estado == EQUIP_TS_TOCANDO) equip_teste_responder(&eqEst, 1, "01/01 21:00");
    equip_teste_fechar(&eqEst); }

  // Sem rota informada: nenhuma saída em uso, em nenhuma página.
  { const int t[] = { 29, 2, 8 };
    const char *n[] = { "Soundbar da sala", "", "Fone Bluetooth" };
    som_lista_definir(t, n, 0, 0);
    som_lista_definir(t, n, 3, 0); }
  assert(!som_rota());
  eqAtualizar(0);
  assert(eqEst.sonda.saidasN == 3);
  for (int i = 0; i < eqEst.sonda.saidasN; i++) assert(!eqEst.sonda.saidas[i].ativa);
  for (int i = 0; i < eqEst.sonda.acessN; i++) assert(eqEst.sonda.acess[i].tipo != EQUIP_ACESS_AUDIO_EXT);
  assert(!strcmp(eqResumo(), i18n("Saída não informada")));
  eqIrPara(EQ_PAG_SAIDAS); quadros(40); salvar(dir, "O29-2-sem-rota-saidas");
  assert(eqPag == EQ_PAG_SAIDAS);
  eqIrPara(EQ_PAG_INICIO); quadros(40); salvar(dir, "O29-2-sem-rota-inicio");
  eqIrPara(EQ_PAG_ACESSORIOS); quadros(40); salvar(dir, "O29-2-sem-rota-acessorios");
  eqIrPara(EQ_PAG_FORMATOS); quadros(40); salvar(dir, "O29-2-sem-rota-formatos");
  eqIrPara(EQ_PAG_TESTE); quadros(40); salvar(dir, "O29-2-sem-rota-testar");
  assert(!equip_resultado_atual(&eqEst));
  eqIrPara(EQ_PAG_RESULTADOS); quadros(40); salvar(dir, "O29-2-sem-rota-resultados");
  // Lista vazia e sem rota: a linha de reserva também não fica "em uso".
  { const int t[] = { 2 };
    const char *n[] = { "" };
    som_lista_definir(t, n, 0, 0); }
  eqAtualizar(0);
  assert(eqEst.sonda.saidasN == 1 && !eqEst.sonda.saidas[0].ativa);
  { const int t[] = { 2, 29, 8 };
    const char *n[] = { "", "Soundbar da sala", "Fone Bluetooth" };
    som_lista_definir(t, n, 3, 29); }
  eqAtualizar(0);
  assert(!strncmp(eqResumo(), "Soundbar da sala", 16));
  eqIrPara(EQ_PAG_INICIO); quadros(40); salvar(dir, "O29-2-com-rota-inicio");
  eqIrPara(EQ_PAG_ACESSORIOS); quadros(40); salvar(dir, "O29-2-com-rota-acessorios");
  eqIrPara(EQ_PAG_SAIDAS); eqListaFoco = 0; quadros(40); salvar(dir, "O29-2-com-rota-saidas");
  eqIrPara(EQ_PAG_INICIO);

  // Saída que não dá para classificar: sem atraso e sem botão.
  { const int t[] = { 11 };
    const char *n[] = { "USB DAC" };
    som_lista_definir(t, n, 1, 11); }
  eqAtualizar(0);
  tecla(SDLK_RETURN);
  assert(eqPag == EQ_PAG_SAIDAS && eqBotoesN() == 3 && !eqSomFoco());
  quadros(40); salvar(dir, "O29-2-ajustes-sem-grupo");
  puts("atraso_saida_shot_ajustes: ok");
  return 0;
}
