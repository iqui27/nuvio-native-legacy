// Sair da conta apaga MESMO o usuario anterior?
//
// O defeito: sessao_sair() apagava so o token. Este teste monta um estado de
// usuario logado de verdade (sessao, addons vindos da conta, perfil ativo
// gravado, progresso no disco), sai, e confere item a item. Compilar nao prova
// nada aqui — o defeito era justamente codigo ausente, que compila perfeito.
//
// OFFLINE: o "servidor" e o fixture loopback de tests/nuvem_fixture.py
// (Supabase sintetico e descartavel; veja tests/conta.sh). O transporte real
// (rede.c/curl) e exercitado do mesmo jeito, apontado para 127.0.0.1 (a
// unica URL de servidor compilada e a do fixture). O shell confere no log do
// fixture que todo pedido que CHEGOU la usou rota conhecida; esse log nao
// prova ausencia de pedido para outro host. Dados, HOME e XDG ficam numa raiz
// temporaria; a raiz de dados e conferida antes de qualquer escrita.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "dados.h"
#include "nuvem.h"
#include "sessao.h"
#include "perfis.h"
#include "sync.h"
#include "addons.h"
#include "trakt.h"
#include "js.h"

static int falhas;
static void confere(const char *o_que, int ok, const char *detalhe) {
  printf("  %-42s %s%s%s\n", o_que, ok ? "ok" : "FALHOU",
         detalhe && *detalhe ? "  " : "", detalhe ? detalhe : "");
  if (!ok) falhas++;
}
static int existe(const char *nome) {
  char *b = dados_ler(nome);
  int e = b != NULL;
  free(b);
  return e;
}

int main(void) {
  char *r, acesso[3000] = {0}, renov[3000] = {0}, arq[6400];
  int st = 0, i;

  const char *raiz = getenv("NUVIO_DADOS");
  if (!raiz || !*raiz) { printf("FALHOU: NUVIO_DADOS vazio\n"); return 2; }
  dados_iniciar(raiz);
  // Fail closed: logout apaga sessao/perfil/progresso; nunca fora da raiz.
  if (strncmp(dados_dir(), raiz, strlen(raiz)) != 0) {
    printf("FALHOU: dados fora da raiz temporaria (%s)\n", dados_dir());
    return 2;
  }
  if (!nuvem_configurar(NULL)) return 2;
  r = nuvem_post("/auth/v1/signup", "{\"data\":{\"tv_client\":\"webos\"}}", NULL, &st);
  if (!r || st >= 300) { printf("sessao anonima falhou\n"); return 3; }
  js_texto(r, r + strlen(r), "access_token", acesso, sizeof acesso);
  js_texto(r, r + strlen(r), "refresh_token", renov, sizeof renov);
  free(r);
  snprintf(arq, sizeof arq, "%s\n%s\n0\n", acesso, renov);
  dados_gravar("sessao.txt", arq);
  sessao_iniciar();

  // Estado de "usuario usando o app": sync traz addons, ele escolhe perfil e
  // assiste alguma coisa.
  sync_iniciar();
  for (i = 0; i < 60 && sync_estado() == SYNC_RODANDO; i++) usleep(500000);
  sync_passo(1000);
  // Como no app, o primeiro ciclo pode parar na escolha de perfil.
  if (perfis_precisa_escolher()) {
    perfis_definir_ativo(1);
    sync_iniciar();
    for (i = 0; i < 60 && sync_estado() == SYNC_RODANDO; i++) usleep(500000);
    sync_passo(2000);
  }
  perfis_definir_ativo(3);
  trakt_definir("token-de-quem-estava-logado", "cliente-do-app");
  dados_gravar("progresso.txt", "tt0111161\t1200\t8520\n");
  // O cache da home da conta tem de sair junto: semeia um binario qualquer
  // para a remocao ser PROVADA, e nao presumida de um arquivo que nunca houve.
  dados_gravar("catalogo-rede.bin", "cache-sintetico-do-teste\n");

  printf("\nANTES de sair:\n");
  printf("  addons=%d  trakt=%d  perfil ativo=%d  perfil.txt=%d  progresso.txt=%d  catalogo=%d\n",
         addons_n(), trakt_ativo(), perfis_ativo(),
         existe("perfil.txt"), existe("progresso.txt"), existe("catalogo-rede.bin"));
  if (addons_n() == 0)
    printf("  AVISO: a fixture nao semeou addon; o item de addons nao prova nada\n");
  confere("fixture semeou addons da conta", addons_n() > 0, "");
  confere("catalogo-rede.bin semeado",     existe("catalogo-rede.bin"), "");
  confere("dono = usuario sintetico",
          !strcmp(perfis_dono(), "fixture-user-00000000-0000-4000-8000-000000000001"),
          perfis_dono());

  char slot[32];
  for (i = 0; i < 12; i++) {
    snprintf(slot, sizeof slot, "ialeg-%02d.bin", i);
    confere("cache de traducao semeado", dados_gravar(slot, "fala"), slot);
  }
  sessao_sair();
  sync_esquecer_usuario();
  for (i = 0; i < 12; i++) {
    snprintf(slot, sizeof slot, "ialeg-%02d.bin", i);
    confere("cache de traducao apagado", !existe(slot), slot);
  }

  printf("\nDEPOIS de sair:\n");
  confere("sessao encerrada",              !sessao_logada(), "");
  confere("sessao.txt apagado",            !existe("sessao.txt"), "");
  confere("lista de addons vazia",         addons_n() == 0, "");
  confere("Trakt desligado",               !trakt_ativo(), "");
  confere("nenhum perfil em memoria",      perfis_n() == 0, "");
  confere("perfil ativo de volta ao 1",    perfis_ativo() == 1, "");
  confere("perfil.txt apagado",            !existe("perfil.txt"), "");
  confere("progresso.txt apagado",         !existe("progresso.txt"), "");
  confere("dono da conta esquecido",       perfis_dono()[0] == 0, "");
  // O cache do catalogo guarda a home montada da conta que saiu, e dentro
  // dele a `base` de cada fileira — que no Xperience leva um JWT no caminho.
  // Sair da conta tem de tirar o arquivo do aparelho, nao so recusa-lo na
  // proxima leitura.
  confere("cache do catalogo apagado",     !existe("catalogo-rede.bin"), "");

  // O ciclo seguinte NAO pode reaplicar o que ficou na caixa do fio.
  sync_passo(2000);
  confere("sync_passo nao ressuscita addons", addons_n() == 0, "");

  printf("\n%s\n", falhas ? "TEM FALHA" : "TUDO APAGADO");
  return falhas ? 1 : 0;
}
