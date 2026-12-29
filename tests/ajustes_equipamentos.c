// Contrato de navegacao, preferencias, persistencia e modais de Equipamentos e capacidades
// (Fluxo 08 · EQ A1..L6) dentro dos Ajustes em colunas (src/ajustes.c).
#define NV_TESTE_TECLADOCEL 1
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>

static void eqTecla(SDL_Keycode k) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = k;
  ajustes_evento(&e);
}

int main(void) {
  char dir[] = "/tmp/nuvio-aj-eq.XXXXXX";
  int op, m;
  assert(mkdtemp(dir));
  assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(setenv("NUVIO_EQUIP_SEM_AUDIO", "1", 1) == 0);

  dados_iniciar(dir);
  player_dir(dir);
  ajustes_dir(dir);
  layout_modo_definir(0);
  ajustes_iniciar();
  montarTela();

  op = psItemDe(AJ_EQUIPAMENTOS);
  assert(op >= 0);
  assert(!strcmp(CHAVE[AJ_EQUIPAMENTOS], "-equipamentos"));
  m = triDono(op);
  assert(m >= 0 && TELA[m].peca && !strcmp(TELA[m].peca, "equipamentos"));

  // Entra na pagina Equipamentos e capacidades (nivel 3).
  focarSecao(secDoItem[m]);
  triIlha = TRI_LISTA; triUtil = 0; triPai = paiDoItem[m]; triSubmenu = m;
  focar(op);
  psL = 1.0f; psPag = psDoMenu(m);
  assert(psAtiva() && eqEh(psQuer()));
  eqGarantir(1);
  assert(eqPag == EQ_PAG_INICIO && eqZona == 0 && eqListaFoco == 0);

  // 1. Navega em cada uma das 5 entradas principais (Saidas, Formatos, Tela, Acessorios, Prefs) e volta.
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_SAIDAS);
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);

  eqTecla(SDLK_DOWN); assert(eqListaFoco == 1);
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_FORMATOS);
  eqTecla(SDLK_DOWN); assert(eqListaFoco == 1);
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);

  eqTecla(SDLK_DOWN); eqTecla(SDLK_DOWN); assert(eqListaFoco == 2);
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_TELA);
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);

  eqTecla(SDLK_DOWN); eqTecla(SDLK_DOWN); eqTecla(SDLK_DOWN); assert(eqListaFoco == 3);
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_ACESSORIOS);
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);

  eqTecla(SDLK_DOWN); eqTecla(SDLK_DOWN); eqTecla(SDLK_DOWN); eqTecla(SDLK_DOWN); assert(eqListaFoco == 4);
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_PREFS);

  // 2. Gira preferencias com Direita/OK e confere getters publicos + persistencia.
  assert(ajustes_equip_modo_audio() == EQUIP_MODO_AUTO);
  eqTecla(SDLK_RIGHT); assert(ajustes_equip_modo_audio() == EQUIP_MODO_COMPAT);
  eqTecla(SDLK_RIGHT); assert(ajustes_equip_modo_audio() == EQUIP_MODO_DIRETO);

  eqTecla(SDLK_DOWN); assert(eqListaFoco == 1);
  assert(ajustes_equip_ao_falhar() == EQUIP_FALHA_PCM);
  eqTecla(SDLK_RETURN); assert(ajustes_equip_ao_falhar() == EQUIP_FALHA_AVISAR);

  eqTecla(SDLK_DOWN); assert(eqListaFoco == 2);
  assert(ajustes_equip_deve_avisar(0) == 1 && ajustes_equip_deve_avisar(1) == 1);
  eqTecla(SDLK_RIGHT);
  assert(ajustes_equip_deve_avisar(0) == 0 && ajustes_equip_deve_avisar(1) == 1);

  eqTecla(SDLK_DOWN); assert(eqListaFoco == 3);
  assert(ajustes_equip_pausar_ao_perder_fones() == 1);
  eqTecla(SDLK_RIGHT); assert(ajustes_equip_pausar_ao_perder_fones() == 0);

  // 3. Vai para Testar audio pela barra de botoes do Inicio e conclui teste 5.1 (EQ F1 -> F2 -> F3 -> F6).
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);
  for (int i = 0; i < 5; i++) eqTecla(SDLK_DOWN);
  assert(eqZona == 1 && eqBotaoFoco == 0);
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_TESTE);

  eqTecla(SDLK_DOWN); assert(eqListaFoco == 1); // Canais 5.1
  eqTecla(SDLK_RETURN);
  assert(eqModalAberta() && eqModal == EQ_MOD_TESTE && eqEst.teste.estado == EQUIP_TS_PREPARAR);
  eqTecla(SDLK_RETURN); // Comecar
  assert(eqEst.teste.estado == EQUIP_TS_TOCANDO && eqEst.teste.canalIdx == 0);
  for (int i = 0; i < 6; i++) eqTecla(SDLK_RETURN); // 6x Ouvi
  assert(eqEst.teste.estado == EQUIP_TS_RESULTADO && eqEst.teste.totalOuvidos == 6);
  eqTecla(SDLK_RIGHT); eqTecla(SDLK_RETURN); // Concluir
  assert(!eqModalAberta());

  // Confirma que resultado foi salvo para a saida ativa.
  assert(equip_resultado_atual(&eqEst) != NULL);
  assert(equip_resultado_atual(&eqEst)->c51Ouvidos == 6);

  // 4. Abre Detectar novamente (4 etapas) e Origem dos dados + Resultados.
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);
  for (int i = 0; i < 5; i++) eqTecla(SDLK_DOWN);
  eqTecla(SDLK_RIGHT); assert(eqZona == 1 && eqBotaoFoco == 1); // Detectar novamente
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_DETECTAR && eqEst.detectando == 1);
  for (int i = 0; i < 10; i++) eqAtualizar(0.25f);
  assert(eqEst.detectando == 0 && eqEst.etapa == 4);
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);

  for (int i = 0; i < 5; i++) eqTecla(SDLK_DOWN);
  eqTecla(SDLK_RIGHT); eqTecla(SDLK_RIGHT); assert(eqBotaoFoco == 2); // Resultados
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_RESULTADOS);
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);

  for (int i = 0; i < 5; i++) eqTecla(SDLK_DOWN);
  eqTecla(SDLK_RIGHT); eqTecla(SDLK_RIGHT); eqTecla(SDLK_RIGHT); assert(eqBotaoFoco == 3); // Origem dos dados
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_ORIGEM);
  eqTecla(SDLK_ESCAPE); assert(eqPag == EQ_PAG_INICIO);

  // 5. Restaurar padroes em Preferencias: comeca focado em Cancelar (seguro); confirmar reseta prefs mas MANTEM teste 5.1!
  for (int i = 0; i < 4; i++) eqTecla(SDLK_DOWN);
  eqTecla(SDLK_RETURN); assert(eqPag == EQ_PAG_PREFS);
  for (int i = 0; i < 4; i++) eqTecla(SDLK_DOWN);
  assert(eqListaFoco == 4);
  eqTecla(SDLK_RETURN);
  assert(eqModalAberta() && eqModal == EQ_MOD_RESTAURAR && eqModalFoco == 1); // foco seguro em Cancelar
  eqTecla(SDLK_RETURN); // Cancelar -> nao reseta!
  assert(!eqModalAberta() && ajustes_equip_modo_audio() == EQUIP_MODO_DIRETO);

  eqTecla(SDLK_RETURN); // Abre novamente
  eqTecla(SDLK_LEFT); assert(eqModalFoco == 0); // Restaurar
  eqTecla(SDLK_RETURN);
  assert(!eqModalAberta());
  assert(ajustes_equip_modo_audio() == EQUIP_MODO_AUTO);
  assert(ajustes_equip_ao_falhar() == EQUIP_FALHA_PCM);
  assert(ajustes_equip_deve_avisar(0) == 1);
  assert(ajustes_equip_pausar_ao_perder_fones() == 1);
  assert(equip_resultado_atual(&eqEst) != NULL && equip_resultado_atual(&eqEst)->c51Ouvidos == 6);

  // 6. Encerrar Ajustes com modal aberta fecha modal com seguranca.
  eqIrPara(EQ_PAG_TESTE);
  eqTecla(SDLK_RETURN);
  assert(eqModalAberta());
  ajustes_encerrar();
  assert(!eqModalAberta());

  puts("ajustes_equipamentos: PASS");
  return 0;
}
