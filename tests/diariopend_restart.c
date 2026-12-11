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

static int falhas;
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
int dados_apagar(const char *nome) { char c[512]; caminho(nome, c); return remove(c) == 0; }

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

  printf("fase desconhecida: %s\n", fase);
  return 1;
}
