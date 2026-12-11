// Prova de reinicio DE PROCESSO do journal do Diario, com persistencia real
// em diretorio de teste (diferente do reinicio simulado de diariopend.c, que
// usa diario_esquecer com dubles em memoria). O shell executa o binario tres
// vezes no mesmo diretorio, como desligar e ligar o app:
//   fase1  diario no teto, marcacao manual recusada -> journal em disco; sai
//   fase2  entrada ausente, libera vaga, passo -> replay entrega; sai
//   fase3  entrada continua no diario real; journal consumido
// DIARIO_MAX vem pequeno por -D na linha de compilacao (a guarda do header).
#include "diario.h"
#include "dados.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int falhas, falharLeituraJournal, leiturasComErro;
extern long long diario_relogio_teste;
int diario_nuvem_lote(int perfil, DiarioEntrada *v, int max);
static void confere(const char *o_que, int obtido, int esperado) {
  int ok = obtido == esperado;
  printf("  %-62s %s (%d/%d)\n", o_que, ok ? "ok" : "FALHOU", obtido, esperado);
  if (!ok) falhas++;
}
static void confereMaiorZero(const char *o_que, int obtido) {
  printf("  %-62s %s (%d)\n", o_que, obtido > 0 ? "ok" : "FALHOU", obtido);
  if (obtido <= 0) falhas++;
}

static char pasta[256];
int perfis_ativo(void) { return 1; }
static void caminho(const char *nome, char out[512]) { snprintf(out, 512, "%s/%s", pasta, nome); }
int dados_gravar(const char *nome, const char *conteudo) {
  char c[512]; FILE *f;
  // injecao de falha do principal (NAO do journal) por variavel de ambiente:
  // cada fase roda num processo novo, entao o shell controla a falha fora.
  if (getenv("NUVIO_FALHAR_GRAV") && !strncmp(nome, "diario-u", 8) && strncmp(nome, "diario-pend-u", 13))
    return 0;
  caminho(nome, c); f = fopen(c, "wb");
  if (!f) return 0;
  fputs(conteudo ? conteudo : "", f);
  return fclose(f) == 0;
}
char *dados_ler(const char *nome) {
  char c[512], *b; FILE *f; long n;
  caminho(nome, c); f = fopen(c, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  b = malloc((size_t)n + 1);
  if (!b) { fclose(f); return NULL; }
  if (n > 0 && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); fclose(f); return NULL; }
  b[n] = 0; fclose(f); return b;
}
char *dados_ler_bytes(const char *nome, size_t *tam, DadosLerEstado *estado) {
  char c[512], *b; FILE *f; long n;
  if (tam) *tam = 0;
  if (estado) *estado = DADOS_LER_ERRO;
  if (falharLeituraJournal && !strncmp(nome, "diario-pend-u", 13)) {
    leiturasComErro++;
    return NULL;
  }
  if (getenv("NUVIO_FALHAR_LEITURA") && !strncmp(nome, "diario-u", 8)) return NULL;
  caminho(nome, c);
  f = fopen(c, "rb");
  if (!f) {
    if (errno == ENOENT && estado) *estado = DADOS_LER_AUSENTE;
    return NULL;
  }
  if (fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET)) { fclose(f); return NULL; }
  b = malloc((size_t)n + 1);
  if (!b) { fclose(f); return NULL; }
  if (n > 0 && fread(b, 1, (size_t)n, f) != (size_t)n) { free(b); fclose(f); return NULL; }
  b[n] = 0; fclose(f);
  if (tam) *tam = (size_t)n;
  if (estado) *estado = DADOS_LER_OK;
  return b;
}
char *dados_ler_estado(const char *nome, DadosLerEstado *estado) {
  return dados_ler_bytes(nome, NULL, estado);
}
int dados_apagar(const char *nome) {
  char c[512];
  if (getenv("NUVIO_FALHAR_CANCELAR") && !strncmp(nome, "diario-pend-u", 13)) return 0;
  caminho(nome, c);
  return remove(c) == 0;
}

static int arqComPrefixo(const char *prefixo) {
  // procura arquivo real do diretorio com o prefixo (o nome tem o sha do dono)
  char cmd[600];
  snprintf(cmd, sizeof cmd, "ls '%s'/%s* >/dev/null 2>&1", pasta, prefixo);
  return system(cmd) == 0;
}

static void encherDiario(void) {
  DiarioEntrada cheio[DIARIO_MAX];
  for (int i = 0; i < DIARIO_MAX; i++) {
    memset(&cheio[i], 0, sizeof cheio[i]);
    snprintf(cheio[i].id, sizeof cheio[i].id, "tt77%05d", i);
    cheio[i].tipo = DIARIO_FILME;
    cheio[i].origem = DIARIO_ORIG_PLAYER;
    cheio[i].quando = 1790000000LL + i;
    cheio[i].hora = -1;
  }
  if (diario_adicionar_lote(1, cheio, DIARIO_MAX) != DIARIO_MAX) {
    printf("  falha ao encher o diario\n");
    exit(1);
  }
}

int main(int argc, char **argv) {
  const char *fase = argc > 1 ? argv[1] : "";
  const char *dir = getenv("NUVIO_DIARIO_RESTART_DADOS");
  if (!dir || !*dir) { printf("sem NUVIO_DIARIO_RESTART_DADOS\n"); return 1; }
  snprintf(pasta, sizeof pasta, "%s", dir);

  if (!strcmp(fase, "fase1")) {
    DiarioEntrada m;
    printf("fase1 (processo 1: recusa gravada em disco real)\n");
    diario_iniciar();
    diario_dono("pend-restart-owner");
    encherDiario();
    memset(&m, 0, sizeof m);
    snprintf(m.id, sizeof m.id, "ttreal1");
    m.tipo = DIARIO_SERIE;
    m.temporada = 2;
    m.episodio = 5;
    m.origem = DIARIO_ORIG_MANUAL;
    m.quando = 1790101000LL;
    m.hora = -1;
    m.flags = DIARIO_F_DATA_APROX;
    confere("manual recusada no teto devolve erro", diario_adicionar(1, &m), -1);
    confere("entrada NAO aparece enquanto cheio", diario_por_titulo(1, "ttreal1", NULL, 0), 0);
    confereMaiorZero("journal gravado em arquivo real", arqComPrefixo("diario-pend-u"));
    diario_gravar_agora();
    // fim do processo sem nenhuma limpeza extra: como o app sendo desligado.
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "fase2")) {
    printf("fase2 (processo 2: arranque, libera vaga, replay)\n");
    diario_iniciar();
    diario_dono("pend-restart-owner");
    confere("entrada ainda ausente antes do replay", diario_por_titulo(1, "ttreal1", NULL, 0), 0);
    confereMaiorZero("journal sobreviveu ao fim do processo 1", arqComPrefixo("diario-pend-u"));
    confere("liberar uma vaga", diario_apagar(1, "tt7700000", 0, 0, 1790000000LL), 1);
    diario_passo();
    diario_gravar_agora();
    {
      DiarioEntrada out;
      memset(&out, 0, sizeof out);
      confere("replay entregou a vez sem acao da pessoa", diario_por_titulo(1, "ttreal1", &out, 1), 1);
      confere("temporada preservada", out.temporada, 2);
      confere("episodio preservado", out.episodio, 5);
      confere("instante exato preservado", (int)(out.quando == 1790101000LL), 1);
      confere("origem manual preservada", (int)(out.origem == DIARIO_ORIG_MANUAL), 1);
    }
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "fase3")) {
    printf("fase3 (processo 3: persistencia real da entrega)\n");
    diario_iniciar();
    diario_dono("pend-restart-owner");
    confere("entrada continua no diario de disco", diario_por_titulo(1, "ttreal1", NULL, 0), 1);
    confere("journal consumido (arquivo removido)", arqComPrefixo("diario-pend-u"), 0);
    confere("teto respeitado", diario_n(1) <= DIARIO_MAX, 1);
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "fase4")) {
    // edicao aceita com journal gravado mas o flush principal falhando:
    // o processo morre sem que a nota nova chegue ao arquivo principal.
    printf("fase4 (processo: edicao write-ahead, flush principal falha, morre)\n");
    diario_iniciar();
    diario_dono("pend-restart-owner");
    confere("edicao aceita (journal duravel)", diario_definir_nota(1, "ttreal1", 2, 5, 1790101000LL, 9), 1);
    confere("nota nova em memoria", ({
      DiarioEntrada o; memset(&o, 0, sizeof o);
      diario_por_titulo(1, "ttreal1", &o, 1) ? o.nota10 : -1; }), 9);
    diario_gravar_agora();   // falha injetada: principal nao grava
    confereMaiorZero("journal com a edicao em disco real", arqComPrefixo("diario-pend-u"));
    // morre sem flush vencedor — como fechar o app na hora.
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "fase5")) {
    // reinicio real 1: o replay devolve a edicao, mas o processo morre
    // DE NOVO antes de qualquer gravacao vencer.
    printf("fase5 (processo: reinicio, replay devolve nota, morre antes de gravar)\n");
    diario_iniciar();
    diario_dono("pend-restart-owner");
    confere("disco ainda tem a nota velha antes do replay", ({
      DiarioEntrada o; memset(&o, 0, sizeof o);
      diario_por_titulo(1, "ttreal1", &o, 1) ? o.nota10 : -1; }), 0);
    diario_passo();   // replay: edicao volta para a memoria
    confere("replay devolveu a nota 9", ({
      DiarioEntrada o; memset(&o, 0, sizeof o);
      diario_por_titulo(1, "ttreal1", &o, 1) ? o.nota10 : -1; }), 9);
    confereMaiorZero("journal NAO consumido pelo replay", arqComPrefixo("diario-pend-u"));
    // morre ANTES de gravar: segundo reinicio real a caminho.
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "fase6")) {
    // reinicio real 2: replay de novo, agora o flush vence e o journal limpa.
    printf("fase6 (processo: segundo reinicio, replay, flush confirma)\n");
    diario_iniciar();
    diario_dono("pend-restart-owner");
    // a loja so carrega na primeira consulta; o replay do passo seguinte e
    // o que vale no laco real do app — aqui a consulta vem antes do passo.
    confere("disco ainda tem a nota velha no segundo arranque", ({
      DiarioEntrada o; memset(&o, 0, sizeof o);
      diario_por_titulo(1, "ttreal1", &o, 1) ? o.nota10 : -1; }), 0);
    diario_passo();
    confere("replay devolveu a nota 9 de novo", ({
      DiarioEntrada o; memset(&o, 0, sizeof o);
      diario_por_titulo(1, "ttreal1", &o, 1) ? o.nota10 : -1; }), 9);
    diario_gravar_agora();   // sem falha injetada: principal grava
    confere("journal limpo apos flush confirmado", arqComPrefixo("diario-pend-u"), 0);
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "fase7")) {
    printf("fase7 (processo: persistencia real da edicao)\n");
    diario_iniciar();
    diario_dono("pend-restart-owner");
    confere("nota 9 duravel no arquivo principal", ({
      DiarioEntrada o; memset(&o, 0, sizeof o);
      diario_por_titulo(1, "ttreal1", &o, 1) ? o.nota10 : -1; }), 9);
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "nova-crash") || !strcmp(fase, "nova-crash-apagada")) {
    DiarioEntrada e = { .id = "tt880001", .tipo = DIARIO_SERIE,
                        .temporada = 2, .episodio = 8, .origem = DIARIO_ORIG_PLAYER,
                        .quando = 1790200000LL, .hora = -1, .seg = 1200 };
    diario_iniciar();
    diario_dono("pend-restart-owner");
    confere("sessao nova aceita", diario_adicionar(1, &e), 1);
    confere("nota 8 aceita antes do primeiro flush", diario_definir_nota(1, e.id, 2, 8, e.quando, 8), 1);
    if (!strcmp(fase, "nova-crash-apagada")) {
      confere("remocao local grava o tombstone mesmo sem limpar journal",
              diario_apagar(1, e.id, 2, 8, e.quando), 1);
    }
    confere("journal em disco antes da queda", arqComPrefixo("diario-pend-u"), 1);
    fflush(NULL);
    _exit(falhas ? 1 : 0);
  }

  if (!strcmp(fase, "nova-leitura-transitoria")) {
    DiarioEntrada lote[1] = {0};
    diario_relogio_teste = 1790200100LL;
    diario_iniciar();
    diario_dono("pend-restart-owner");
    diario_nuvem_definir_local(1, DIARIO_NUVEM_SIM);
    confere("sem envio pendente antes do replay", diario_nuvem_lote(1, lote, 1), 0);
    falharLeituraJournal = 1;
    diario_passo();
    diario_passo();
    confere("falha de leitura sem retentar a cada quadro", leiturasComErro, 1);
    confere("journal preservado durante a falha", arqComPrefixo("diario-pend-u"), 1);
    confere("nenhum envio com o journal ilegivel", diario_nuvem_lote(1, lote, 1), 0);
    falharLeituraJournal = 0;
    diario_relogio_teste += 2;
    diario_passo();  // Mesmo processo e dono, sem recarregar a loja.
    confere("lote de sincronizacao volta apos a leitura se recuperar",
            diario_nuvem_lote(1, lote, 1), 1);
    confere("lote recuperado conserva titulo, data e nota",
            !strcmp(lote[0].id, "tt880001") && lote[0].quando == 1790200000LL &&
            lote[0].nota10 == 8, 1);
    diario_gravar_agora();
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "nova-replay") || !strcmp(fase, "nova-disco")) {
    DiarioEntrada e = {0};
    diario_iniciar();
    diario_dono("pend-restart-owner");
    if (!strcmp(fase, "nova-replay")) {
      confere("sessao ainda ausente do arquivo principal", diario_por_titulo(1, "tt880001", NULL, 0), 0);
      diario_passo();
    }
    confere("sessao nova recuperada uma unica vez", diario_por_titulo(1, "tt880001", &e, 1), 1);
    confere("nota 8 preservada", e.nota10, 8);
    confere("ocorrencia exata preservada", e.temporada == 2 && e.episodio == 8 && e.quando == 1790200000LL, 1);
    confere("origem e progresso preservados", e.origem == DIARIO_ORIG_PLAYER && e.seg == 1200, 1);
    diario_gravar_agora();
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "nova-remocao-remota")) {
    diario_iniciar();
    diario_dono("pend-restart-owner");
    unsigned dono = diario_dono_geracao();
    confere("remocao remota aguarda cancelamento duravel",
            diario_apagar_nuvem(1, "tt880001", 2, 8, 1790200000LL, dono), -1);
    confere("journal preservado para retentar", arqComPrefixo("diario-pend-u"), 1);
    unsetenv("NUVIO_FALHAR_CANCELAR");
    confere("retentativa cancela a edicao", diario_apagar_nuvem(1, "tt880001", 2, 8, 1790200000LL, dono), 1);
    return falhas ? 1 : 0;
  }

  if (!strcmp(fase, "nova-ausente") || !strcmp(fase, "nova-incerta")) {
    diario_iniciar();
    diario_dono("pend-restart-owner");
    diario_n(1);
    diario_passo();
    int incerta = !strcmp(fase, "nova-incerta");
    confere(incerta ? "leitura incerta impede reconstruir a sessao" : "ocorrencia apagada nao reaparece no replay",
            diario_por_titulo(1, "tt880001", NULL, 0), 0);
    if (incerta) confere("journal preservado", arqComPrefixo("diario-pend-u"), 1);
    return falhas ? 1 : 0;
  }

  printf("fase desconhecida: %s\n", fase);
  return 1;
}
