// A folha "Conectar celular" de verdade (companionui.c) com o pareamento de mentira,
// para tests/celular_visita.c.
#include "companion.h"
#include <stdio.h>
#include <string.h>

CompPareamentoInfo t_par;
int t_par_cancelados, t_par_pedidos;
static int t_iniciar(int casa) {
  (void)casa;
  t_par = (CompPareamentoInfo){ .estado = COMP_PAR_PRONTO, .restanteS = 272 };
  snprintf(t_par.codigo, sizeof t_par.codigo, "%06d", 731904 + t_par_pedidos++);
  snprintf(t_par.url, sizeof t_par.url, "https://example.invalid/companion/teste/%s", t_par.codigo);
  return 1;
}
int t_celdig(void);
#define companion_iniciar_pareamento t_iniciar
#define companion_estado_pareamento(out) (*(out) = t_par)
#define companion_cancelar_pareamento() (t_par_cancelados++, t_par.estado = COMP_PAR_NENHUM)
#define companion_recarregar_dispositivos() ((void)0)
#define celb_digitar_disponivel t_celdig
#include "../src/companionui.c"

int t_folha_col(void) { return U.parCol; }
// Os botoes que o ponteiro enxerga, da esquerda para a direita (quadro ja desenhado).
int t_folha_botoes(GfxRect *r, int max) {
  const PonteiroAlvo *v;
  int n = ponteiro_teste_lista(&v), q = 0;
  for (int i = 0; i < n && q < max; i++)
    if (v[i].ativar == digitar_ativar) r[q++] = (GfxRect){ v[i].x, v[i].y, v[i].w, v[i].h };
  return q;
}
// Passa o ponteiro pelo botao `b` e, com `ok`, clica.
void t_folha_ponteiro(int b, int ok) {
  const PonteiroAlvo *v;
  int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++)
    if (v[i].ativar == digitar_ativar && v[i].a == b) {
      PonteiroAlvo a = v[i];
      a.focar(a.a, a.b);
      if (ok) a.ativar(a.a, a.b);
      return;
    }
}
