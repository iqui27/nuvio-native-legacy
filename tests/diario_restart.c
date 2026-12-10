// Prova pequena de continuidade do Diario em dois processos. Usa apenas conta
// e perfil ficticios; o shell executa `gravar` e depois `ler` no mesmo diretorio,
// como uma reinicializacao do app.
#include "diario.h"
#include "dados.h"
#include "sha256.h"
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
static char pasta[256];
static int perfilAtivo = 2;
int perfis_ativo(void) { return perfilAtivo; }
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
static int arqExiste(const char *nome) {
  char c[512]; FILE *f;
  caminho(nome, c); f = fopen(c, "rb");
  if (!f) return 0;
  fclose(f); return 1;
}
static void hexConta(const char *conta, char *out, size_t tam) {
  static const char H[] = "0123456789abcdef";
  size_t i, n = strlen(conta);
  if (tam < n * 2 + 1) { if (tam) out[0] = 0; return; }
  for (i = 0; i < n; i++) {
    out[i * 2] = H[(unsigned char)conta[i] >> 4];
    out[i * 2 + 1] = H[(unsigned char)conta[i] & 15];
  }
  out[n * 2] = 0;
}
static void nomeDono(const char *conta, int perfil, int novo, char *out, size_t tam) {
  Sha sh; unsigned char resumo[32], hx[65];
  sha_ini(&sh); sha_add(&sh, (const unsigned char *)conta, (unsigned long)strlen(conta));
  sha_fim(&sh, resumo); hex(resumo, 32, (char *)hx);
  snprintf(out, tam, novo ? "diario-u%s-p%d-novo.txt" : "diario-u%s-p%d.txt", hx, perfil);
}
static unsigned hash32(const char *s) {
  unsigned h = 2166136261u;
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h;
}
static DiarioEntrada ent(const char *id, long long quando) {
  DiarioEntrada e;
  memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "%s", id);
  e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER; e.quando = quando; e.hora = -1;
  return e;
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DIARIO_RESTART_DADOS");
  const long long T0 = 1791000000LL;
  const char *conta = "reinicio-a";
  char nome[96], novo[96], hx[180], inicial[512];
  DiarioEntrada e;
  if (!dir || !dir[0]) dir = "/tmp/nuvio-diario-restart";
  snprintf(pasta, sizeof pasta, "%s", dir);
  nomeDono(conta, 2, 0, nome, sizeof nome);
  nomeDono(conta, 2, 1, novo, sizeof novo);
  perfilAtivo = 2;

  if (argc > 1 && !strcmp(argv[1], "gravar")) {
    char *antes;
    hexConta(conta, hx, sizeof hx);
    snprintf(inicial, sizeof inicial,
      "# nuvio diario v1 dono=%s\n"
      "tt9700001\tm\tp\t0\t0\t%lld\t0\t-1\t0\t0\t0\t0\t0\t000000\t0\t0\n"
      "LINHA-CORTADA-SEM-CAMPOS",
      hx, T0);
    confere("prepara principal valido seguido de linha ruim", dados_gravar(nome, inicial), 1);
    antes = dados_ler(nome);
    diario_dono(conta);
    confere("parte valida antiga aparece antes da entrada nova", diario_por_titulo(2, "tt9700001", NULL, 0), 1);
    e = ent("tt9700002", T0 + 10);
    confere("entrada nova entra em memoria", diario_adicionar(2, &e), 1);
    diario_gravar_agora();
    { char *depois = dados_ler(nome);
      confere("principal incerto ficou byte a byte intacto", antes && depois && !strcmp(antes, depois), 1);
      free(depois); }
    free(antes);
    confere("copia lateral de continuidade foi gravada", arqExiste(novo), 1);
    printf("processo gravar: fim\n");
  } else if (argc > 1 && !strcmp(argv[1], "ler")) {
    diario_dono(conta);
    confere("depois de reiniciar, parte valida antiga continua", diario_por_titulo(2, "tt9700001", NULL, 0), 1);
    confere("depois de reiniciar, entrada nova sobreviveu", diario_por_titulo(2, "tt9700002", NULL, 0), 1);
    confere("copia lateral continua preservada", arqExiste(novo), 1);
    printf("processo ler: fim\n");
  } else if (argc > 1 && !strcmp(argv[1], "gravar-legado")) {
    const char *contaLeg = "legado-a";
    char nomeLeg[96], fraco[512], *antes;
    perfilAtivo = 3;
    nomeDono(contaLeg, 3, 0, nomeLeg, sizeof nomeLeg);
    snprintf(fraco, sizeof fraco,
      "# nuvio diario v1 dono=%08x\n"
      "tt9800001\tm\tp\t0\t0\t%lld\t0\t-1\t0\t0\t0\t0\t0\t000000\t0\t0\n",
      hash32(contaLeg), T0 + 100);
    confere("prepara legado real de 32 bits", dados_gravar("diario-p3.txt", fraco), 1);
    antes = dados_ler("diario-p3.txt");
    diario_dono(contaLeg);
    confere("legado nao entra na primeira leitura", diario_n(3), 0);
    e = ent("tt9800002", T0 + 110);
    confere("entrada nova da atualizacao entra em memoria", diario_adicionar(3, &e), 1);
    diario_gravar_agora();
    { char *depois = dados_ler("diario-p3.txt");
      confere("legado ficou byte a byte intacto", antes && depois && !strcmp(antes, depois), 1);
      free(depois); }
    free(antes);
    confere("arquivo forte da conta foi criado", arqExiste(nomeLeg), 1);
    printf("processo gravar-legado: fim\n");
  } else if (argc > 1 && !strcmp(argv[1], "ler-legado")) {
    const char *contaLeg = "legado-a";
    perfilAtivo = 3;
    diario_dono(contaLeg);
    confere("depois de reiniciar, entrada nova da atualizacao continua", diario_por_titulo(3, "tt9800002", NULL, 0), 1);
    confere("depois de reiniciar, legado incerto continua fora", diario_por_titulo(3, "tt9800001", NULL, 0), 0);
    confere("depois de reiniciar, legado continua preservado", arqExiste("diario-p3.txt"), 1);
    printf("processo ler-legado: fim\n");
  } else {
    fprintf(stderr, "uso: diario_restart gravar|ler|gravar-legado|ler-legado\n");
    return 2;
  }
  diario_dono("");
  printf(falhas ? "diario_restart %s: %d falha(s)\n" : "diario_restart %s: ok\n", argc > 1 ? argv[1] : "?", falhas);
  return falhas ? 1 : 0;
}
