// "Conecte seu serviço pelo celular" pela pagina da conta, sem janela e sem rede:
// so a conta do servico escolhido confirma o pedido.
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int rodando, folha = 1;
static int semServidorLocal(void) { return 0; }
static const char *paginaDaConta(void) { return "https://conta.example.test/tv"; }
static int pedirSync(void) { rodando = 1; return 1; }
static int syncRodando(void) { return rodando; }
static int naFolha(void) { return folha; }
#define celb_disponivel semServidorLocal
#define nuvem_base_login paginaDaConta
#define sync_manual_addons pedirSync
#define sync_manual_addons_rodando syncRodando
#define ajustes_tv naFolha
#include "../src/addonguia.c"

enum { RD = 0, PM = 2 };
static void sincronizar(void) { addonguia_atualizar(0); assert(!agRecebido); rodando = 0; addonguia_atualizar(0); }

int main(void) {
  debrid_definir_chave("premiumize", "x");
  assert(debrid_ativo());

  // Aberto dos Ajustes: o Premiumize ja ativo nao vale pelo Real-Debrid pedido.
  addonguia_abrir(AG_CONECTAR, -1, NULL);
  foco = RD; agOk(); sincronizar();
  assert(tela == AG_CONECTAR && serv == RD && !agRecebido && syncDebridPedido);
  // A chave chega depois, por outro ciclo: confirma.
  debrid_definir_chave("realdebrid", "x");
  addonguia_atualizar(0);
  assert(agRecebido && foco == AGF_CONCLUIR);
  addonguia_fechar();
  debrid_esquecer();

  // O servico pedido e o que esta ativo: confirma ao fim da sincronizacao.
  debrid_definir_chave("premiumize", "x");
  addonguia_abrir(AG_CONECTAR, -1, NULL);
  foco = PM; agOk(); sincronizar();
  assert(agRecebido);
  addonguia_fechar();

  // Reconectar para repetir a fonte segue a mesma regra, na folha e no cartao.
  for (folha = 0; folha < 2; folha++) {
    addonguia_reconectar_debrid(-1);
    foco = RD; if (folha) agOk(); else ativar();
    sincronizar();
    assert(tela == AG_CONECTAR && addonguia_pedido() == AGP_NADA);
    foco = PM; if (folha) agOk(); else ativar();
    sincronizar();
    assert(pedido == AGP_REPETIR);
    addonguia_fechar(); pedido = 0;
  }
  puts("addonguia_debrid: PASS");
  return 0;
}
