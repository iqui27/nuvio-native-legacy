// Celulares nos Ajustes: conectar, permitir ou recusar, gerenciar e desconectar. Sem janela e
// sem rede: os celulares sao os de tests/ajustes_celular_falso.inc.
#define NV_TESTE_TECLADOCEL 1
#include "../src/ajustes.c"
#include <assert.h>
#include <unistd.h>
static int item(const PsPagina *p, int t, int op) { for (int i = 0; i < 20 && p->it[i].t; i++) if (p->it[i].t == t && (op == -1 || p->it[i].op == op)) return i; return -1; }
static int conta(const PsPagina *p, int t) { int n = 0; for (int i = 0; i < 20 && p->it[i].t; i++) n += p->it[i].t == t; return n; }
int main(void) {
  char dir[] = "/tmp/nuvio-aj-cel.XXXXXX";
  const PsPagina *p;
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0); unsetenv("NUVIO_CEL");
  dados_iniciar(dir); player_dir(dir); ajustes_dir(dir); layout_modo_definir(0); ajustes_iniciar(); montarTela();
  assert(!strcmp(CHAVE[AJ_CEL_CONECTAR], "-celulares") && OPCOES[AJ_CEL_CONECTAR].tipo == OP_ACAO && AJ_CEL_CONECTAR == AJ_FUNDO_ACENTO + 1);
  assert(psItemDe(AJ_CEL_CONECTAR) >= 0 && r2Ativo());
  // Sem celular: os passos e o que da para fazer. Com celulares: a lista de verdade.
  clLer(1); p = clPagina();
  assert(conta(p, PS_PASSO) == 3 && conta(p, PS_NOTA) == 4 && item(p, PS_BOTAO, AJ_CEL_CONECTAR) >= 0 && item(p, PS_LINHA, CL_LINHA) < 0);
  // Sem conta ou em perfil infantil nada abre, e a pagina diz por que.
  for (int m = 1; m <= 3; m++) { CK.impede = m; clConectar(); assert(!clAberta() && !CK.iniciou && !strcmp(clPagina()->res, clMotivo(m))); }
  CK.impede = 0;
  // Conectar: o alcance muda pede outro codigo; Voltar com o pedido na tela recusa.
  clConectar(); clPasso();
  assert(clAberta() && ajustes_celular_pareando() && CK.iniciou == 1 && CL.foco == CL_F_CANCELAR);
  clEvento(SDLK_RIGHT); assert(CL.foco == CL_F_PERFIL);
  clEvento(SDLK_RETURN); assert(CK.iniciou == 1);   // ja era este
  clEvento(SDLK_DOWN); clEvento(SDLK_RETURN); assert(CK.iniciou == 2 && CK.escopo == 1);
  CK.estado = COMP_PAR_PENDENTE; clPasso();
  assert(CL.pendente && CL.foco == CL_F_NAO);        // nunca comeca em Permitir
  clEvento(SDLK_ESCAPE); assert(CK.decidiu == 0);
  clPasso(); assert(!CL.pendente && clFalhou() && CL.foco == CL_F_OUTRO);
  clEvento(SDLK_RETURN); clPasso(); assert(CK.iniciou == 3 && CL.foco == CL_F_CANCELAR);
  CK.estado = COMP_PAR_EXPIRADO; clPasso(); assert(CL.foco == CL_F_OUTRO);
  clEvento(SDLK_RETURN); CK.estado = COMP_PAR_PENDENTE; clPasso();
  clEvento(SDLK_RIGHT); clEvento(SDLK_RETURN); assert(CK.decidiu == 1);
  CK.estado = COMP_PAR_CONFIRMANDO; clPasso();
  assert(CL.pendente && clAberta());
  clEvento(SDLK_LEFT); clEvento(SDLK_RETURN);
  assert(CK.estado == COMP_PAR_CONFIRMANDO);
  CK.estado = COMP_PAR_EXPIRADO; clPasso();
  assert(!CL.pendente && clFalhou() && CL.foco == CL_F_OUTRO);
  clEvento(SDLK_RETURN); CK.estado = COMP_PAR_PENDENTE; clPasso();
  clEvento(SDLK_RIGHT); clEvento(SDLK_RETURN);
  clPasso(); assert(!clAberta() && !ajustes_celular_pareando());
  // Gerenciar: chamar, e desconectar so no segundo OK.
  CK.n = 3; clLer(1); p = clPagina();
  assert(item(p, PS_LINHA, CL_LINHA) >= 0 && item(p, PS_LINHA, CL_LINHA - 2) >= 0 && !conta(p, PS_PASSO));
  clGerir(1); assert(clAberta() && !ajustes_celular_pareando() && !strcmp(CL.id, "cel-2"));
  clEvento(SDLK_RETURN); assert(CK.chamou == 1 && clAberta());
  clEvento(SDLK_DOWN); clEvento(SDLK_RETURN); assert(CL.armado && !CK.revogou);
  clEvento(SDLK_UP); assert(!CL.armado);
  clEvento(SDLK_DOWN); clEvento(SDLK_RETURN); clEvento(SDLK_RETURN);
  assert(CK.revogou == 1 && !clAberta() && clN == 2 && !strcmp(clD[1].celId, "cel-3"));
  // O celular saiu por outro lado: a pagina dele fecha sozinha.
  clGerir(0); CK.n = 0; CL.lido = 0; clPasso(); assert(!clAberta());
  // Perfil infantil no meio do pareamento: fecha.
  clConectar(); CK.impede = 2; clPasso(); assert(!clAberta() && CK.estado == COMP_PAR_NENHUM);
  puts("ajustes_celular: PASS");
  return 0;
}
