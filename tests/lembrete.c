// Lembretes de programa do guia (src/lembrete.c): marcar, desmarcar, casar
// com a grade que mudou de horario, avisar uma vez, expirar, sobreviver ao
// reinicio (arquivo por perfil) e nao misturar perfis.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/lembrete.h"
#include "../src/f05_mov.h"

// Disco de mentira: o que dados_gravar escreveu, dados_ler devolve.
static char arqNome[4][64], *arqCorpo[4];
static int acharArq(const char *nome, int criar) {
  int i;
  for (i = 0; i < 4; i++) if (arqCorpo[i] && !strcmp(arqNome[i], nome)) return i;
  if (!criar) return -1;
  for (i = 0; i < 4; i++) if (!arqCorpo[i]) { snprintf(arqNome[i], 64, "%s", nome); return i; }
  return -1;
}
int dados_gravar(const char *nome, const char *c) {
  int i = acharArq(nome, 1);
  free(arqCorpo[i]); arqCorpo[i] = strdup(c); return 1;
}
char *dados_ler(const char *nome) {
  int i = acharArq(nome, 0);
  return i < 0 ? NULL : strdup(arqCorpo[i]);
}
int dados_apagar(const char *nome) {
  int i = acharArq(nome, 0);
  if (i < 0) return 0;
  free(arqCorpo[i]); arqCorpo[i] = NULL; return 1;
}

static int falhas;
static void confere(const char *o, int ok) {
  printf("  %-60s %s\n", o, ok ? "ok" : "FALHOU");
  if (!ok) falhas++;
}

int main(void) {
  time_t agora = 1800000000;   // fixo: o teste nao depende do relogio
  time_t ini = agora + 3600, fim = ini + 1800;

  lembrete_carregar(1);
  confere("perfil sem arquivo comeca vazio", lembrete_n() == 0);
  confere("marcar devolve 1",
          lembrete_alternar("c1", "Globo RJ", "Jornal\tda Noite", "https://a", ini, fim) == 1);
  confere("tabulacao do titulo nao quebra o arquivo",
          lembrete_achar("c1", ini, "Jornal da Noite") == 0);
  confere("grade que atrasou 10 min ainda casa",
          lembrete_achar("c1", ini + 600, "Jornal da Noite") == 0);
  confere("outro titulo no mesmo horario nao casa",
          lembrete_achar("c1", ini, "Novela") < 0);
  confere("outro canal nao casa", lembrete_achar("c2", ini, "Jornal da Noite") < 0);
  lembrete_ajustar(0, ini + 600, fim + 600);
  confere("ajustar leva o lembrete para o horario novo", lembrete_item(0)->ini == ini + 600);

  confere("nada vence uma hora antes", lembrete_vencido(agora) < 0);
  confere("vence um minuto antes do inicio",
          lembrete_vencido(ini + 600 - LEMBRETE_ANTECEDE_S) == 0);
  lembrete_marcar_avisado(0);
  confere("avisado nao vence de novo", lembrete_vencido(ini + 700) < 0);

  // Reinicio: o arquivo do perfil traz a lista e o "avisado".
  lembrete_carregar(1);
  confere("reinicio le a lista do perfil", lembrete_n() == 1 && lembrete_item(0)->avisado);
  lembrete_carregar(2);
  confere("outro perfil tem a propria lista", lembrete_n() == 0);
  lembrete_alternar("c9", "SporTV", "Futebol", "", ini, fim);
  lembrete_carregar(1);
  confere("voltar ao perfil 1 nao traz o do perfil 2",
          lembrete_n() == 1 && !strcmp(lembrete_item(0)->canal, "c1"));

  confere("desmarcar devolve 0",
          lembrete_alternar("c1", "Globo RJ", "Jornal da Noite", "", ini + 600, fim) == 0);
  confere("desmarcado some", lembrete_n() == 0);

  lembrete_alternar("c1", "Globo RJ", "A", "", ini, fim);
  lembrete_alternar("c1", "Globo RJ", "B", "", fim, fim + 1800);
  confere("podar antes do fim nao tira nada", lembrete_podar(fim - 1) == 0);
  confere("podar tira o que acabou", lembrete_podar(fim) == 1 && lembrete_n() == 1 &&
          !strcmp(lembrete_item(0)->titulo, "B"));

  { int k, r = 0;
    for (k = 0; k < LEMBRETE_MAX + 2; k++) {
      char t[16]; snprintf(t, sizeof t, "P%d", k);
      r = lembrete_alternar("c3", "X", t, "", ini + k * 60, ini + k * 60 + 30);
    }
    confere("lista cheia devolve -1", r == -1 && lembrete_n() == LEMBRETE_MAX); }

  { char buf[256]; int m;
    snprintf(buf, sizeof buf, "lixo\n%lld\t%lld\t0\tc5\tCanal\tProg\t\n",
             (long long)ini, (long long)fim);
    m = lembrete_de_texto(buf);
    confere("linha quebrada no arquivo e pulada", m == 1 && !strcmp(lembrete_item(0)->canal, "c5")); }

  // T10 (E-04): barra linear de 6 s e contagem arredondada para cima.
  confere("T10 barra em t=0 ms vale 1.0", f05_t10_barra(0.0) == 1.0);
  confere("T10 barra em t=2000 ms vale 2/3 (4 s restantes)",
          f05_t10_barra(2000.0) > 0.666 && f05_t10_barra(2000.0) < 0.667);
  confere("T10 barra em t=5999 ms ainda positiva", f05_t10_barra(5999.0) > 0.0);
  confere("T10 barra em t=6000 ms zera", f05_t10_barra(6000.0) == 0.0);
  confere("T10 segundos: 0->6, 2000->4, 5999->1, 6000->0",
          f05_t10_segundos(0) == 6 && f05_t10_segundos(2000) == 4 &&
          f05_t10_segundos(5999) == 1 && f05_t10_segundos(6000) == 0);

  // Adiamento durante PIN/confirmacao: lembrete nao consumido e reavaliado ao liberar.
  lembrete_esquecer_todos();
  lembrete_carregar(1);
  confere("marca jogo para teste de adiamento",
          lembrete_alternar("sport:ev1", "ESPN", "Everton x Sevilla", "sports|soccer", ini, fim) == 1);
  // Durante PIN, o chamador nao marca avisado; se o evento terminou antes de liberar, podar descarta.
  confere("vence no horario sem marcar avisado ainda", lembrete_vencido(ini) == 0);
  confere("ao liberar apos o fim do evento, podar descarta sem disparar",
          lembrete_podar(fim) == 1 && lembrete_vencido(fim) < 0);
  // Se ainda valido ao liberar (t < fim), segue elegivel.
  lembrete_alternar("sport:ev2", "ESPN", "Jogo 2", "sports|soccer", ini, fim);
  confere("ao liberar antes do fim, lembrete adiado reavalia valido",
          lembrete_podar(ini + 10) == 0 && lembrete_vencido(ini + 10) == 0);

  // "Lembrar todo dia" do Sense: um so registro, que anda um dia por vez ate a data final.
  lembrete_esquecer_todos();
  lembrete_carregar(1);
  confere("lembrete diario liga", lembrete_diario_alternar("tt100", "Silo", 3, agora) == 1 && lembrete_diario_ativo("tt100"));
  { time_t um = lembrete_item(0)->ini;
    confere("comeca no dia seguinte, na mesma hora", um > agora + 22 * 3600 && um < agora + 26 * 3600);
    confere("vence no horario", lembrete_vencido(um) == 0);
    lembrete_marcar_avisado(0);
    (void)lembrete_podar(um + 7200);
    confere("depois de avisar vai para o dia seguinte", lembrete_n() == 1 && lembrete_item(0)->ini > um + 22 * 3600 && !lembrete_item(0)->avisado);
    lembrete_carregar(1);
    confere("o dia seguinte sobrevive ao reinicio", lembrete_n() == 1 && lembrete_item(0)->ini > um + 22 * 3600);
    (void)lembrete_podar(um + 10 * 86400);
    confere("acaba na data final", lembrete_n() == 0 && !lembrete_diario_ativo("tt100")); }
  (void)lembrete_diario_alternar("tt100", "Silo", 5, agora);
  confere("apertar de novo desliga", lembrete_diario_alternar("tt100", "Silo", 5, agora) == 0 && lembrete_n() == 0);
  confere("sem dias a lembrar nao cria", lembrete_diario_alternar("tt100", "Silo", 0, agora) == -1 && lembrete_n() == 0);

  lembrete_esquecer_todos();
  lembrete_carregar(1);
  confere("logout apaga as listas", lembrete_n() == 0);

  if (falhas) { printf("FALHOU: %d\n", falhas); return 1; }
  puts("PASS: lembretes de programa (marcar, casar, avisar, expirar, perfis).");
  return 0;
}
