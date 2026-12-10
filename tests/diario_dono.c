// Protecao de identidade do Diario: contas ficticias, mesmo numero de perfil,
// cabecalho estrito, migracao segura e preservacao de arquivo incerto. Teste
// pequeno de proposito: pode rodar com ASan/UBSan sem o limite de desempenho
// do harness grande tests/diario.c.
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
  printf("  %-66s %s (%d/%d)\n", o_que, ok ? "ok" : "FALHOU", obtido, esperado);
  if (!ok) falhas++;
}

static char pasta[256];
static int perfilAtivo = 1;
static int falharGravacao;
int perfis_ativo(void) { return perfilAtivo; }

static void caminho(const char *nome, char out[512]) { snprintf(out, 512, "%s/%s", pasta, nome); }
int dados_gravar(const char *nome, const char *conteudo) {
  char c[512]; FILE *f;
  if (falharGravacao) return 0;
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
char *dados_ler_estado(const char *nome, DadosLerEstado *estado) {
  char c[512], *b; FILE *f; long n;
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
  if (estado) *estado = DADOS_LER_OK;
  return b;
}
int dados_apagar(const char *nome) {
  char c[512]; caminho(nome, c);
  return remove(c) == 0;
}
static int arqExiste(const char *nome) {
  char c[512]; FILE *f;
  caminho(nome, c);
  f = fopen(c, "rb");
  if (!f) return 0;
  fclose(f);
  return 1;
}

static void nomeDono(const char *conta, int perfil, char *out, size_t tam) {
  Sha sh; unsigned char resumo[32], hx[65];
  sha_ini(&sh);
  sha_add(&sh, (const unsigned char *)conta, (unsigned long)strlen(conta));
  sha_fim(&sh, resumo);
  hex(resumo, 32, (char *)hx);
  snprintf(out, tam, "diario-u%s-p%d.txt", hx, perfil);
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
static unsigned hash32(const char *s) {
  unsigned h = 2166136261u;
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h;
}

static DiarioEntrada ent(const char *id, long long quando) {
  DiarioEntrada e;
  memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "%s", id);
  e.tipo = DIARIO_FILME;
  e.origem = DIARIO_ORIG_PLAYER;
  e.quando = quando;
  e.hora = -1;
  return e;
}
static void entrar(const char *conta, int perfil) {
  perfilAtivo = perfil;
  diario_dono(conta);
}
static void copiar(const char *de, const char *para) {
  char *b = dados_ler(de);
  if (!b) { falhas++; printf("  %-66s FALHOU (copia sem origem)\n", de); return; }
  if (!dados_gravar(para, b)) { falhas++; printf("  %-66s FALHOU (copia sem destino)\n", para); }
  free(b);
}

int main(void) {
  const char *dir = getenv("NUVIO_DIARIO_DONO_DADOS");
  const long long T0 = 1791000000LL;
  DiarioEntrada e;
  char a1[96], b1[96], contaHex[180], fraco[512];
  char *antes;

  if (!dir || !dir[0]) dir = "/tmp/nuvio-diario-dono";
  snprintf(pasta, sizeof pasta, "%s", dir);

  printf("duas contas ficticias no mesmo perfil 1:\n");
  entrar("conta-a", 1);
  e = ent("tt9100001", T0);
  confere("conta A grava no perfil 1", diario_adicionar(1, &e), 1);
  diario_gravar_agora();
  nomeDono("conta-a", 1, a1, sizeof a1);
  nomeDono("conta-b", 1, b1, sizeof b1);
  confere("arquivo da conta A existe", arqExiste(a1), 1);

  entrar("conta-b", 1);
  confere("conta B nao le o Diario da conta A", diario_n(1), 0);
  e = ent("tt9200001", T0 + 10);
  confere("conta B grava no mesmo perfil 1", diario_adicionar(1, &e), 1);
  diario_gravar_agora();
  confere("arquivo da conta B existe", arqExiste(b1), 1);
  confere("arquivo da conta A continua existindo", arqExiste(a1), 1);

  entrar("conta-a", 1);
  confere("conta A recupera o proprio item", diario_por_titulo(1, "tt9100001", NULL, 0), 1);
  confere("conta A nao contem o item da conta B", diario_por_titulo(1, "tt9200001", NULL, 0), 0);

  printf("\nlegado antigo/fraco nao entra automaticamente:\n");
  hexConta("conta-a", contaHex, sizeof contaHex);
  snprintf(fraco, sizeof fraco, "# nuvio diario v1 dono=%08x\ntt9399999\tm\tp\t%lld\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\n", hash32("conta-a"), T0 + 20);
  confere("grava legado com apenas hash de 32 bits", dados_gravar("diario-p3.txt", fraco), 1);
  perfilAtivo = 3;
  confere("legado de 32 bits nao e atribuido", diario_n(3), 0);
  confere("legado de 32 bits permanece intacto", arqExiste("diario-p3.txt"), 1);

  printf("\nmigracao so com identidade forte exata e falha de gravacao:\n");
  { char nome[96];
    entrar("mig-a", 2);
    e = ent("tt9300002", T0 + 30);
    confere("conta mig-a grava perfil 2", diario_adicionar(2, &e), 1);
    diario_gravar_agora();
    nomeDono("mig-a", 2, nome, sizeof nome);
    copiar(nome, "diario-p2.txt");
    confere("remove a copia forte para simular legado", dados_apagar(nome), 1);
    diario_dono("mig-b");
    diario_dono("mig-a");
    perfilAtivo = 2;
    confere("legado forte exato e lido pela mesma conta", diario_por_titulo(2, "tt9300002", NULL, 0), 1);
    falharGravacao = 1;
    diario_gravar_agora();
    confere("gravacao falhada nao apaga o legado", arqExiste("diario-p2.txt"), 1);
    confere("gravacao falhada nao cria copia forte", arqExiste(nome), 0);
    falharGravacao = 0;
    diario_gravar_agora();
    confere("gravacao confirmada recria a copia forte", arqExiste(nome), 1);
    confere("gravacao confirmada remove o legado migrado", arqExiste("diario-p2.txt"), 0);
  }

  printf("\narquivo forte incerto/corrompido nunca e sobrescrito:\n");
  { char nome4[96], nome5[96], *corrompido;
    entrar("incerto-a", 4);
    nomeDono("incerto-a", 4, nome4, sizeof nome4);
    hexConta("incerto-a", contaHex, sizeof contaHex);
    snprintf(fraco, sizeof fraco, "# nuvio diario v1 dono=%08x\ntt9499999\tm\tp\t%lld\t0\t0\t0\t0\t0\t0\t0\t0\t0\t0\n", hash32("incerto-a"), T0 + 40);
    confere("grava arquivo forte com cabecalho fraco", dados_gravar(nome4, fraco), 1);
    antes = dados_ler(nome4);
    confere("cabecalho fraco no arquivo forte nao e lido", diario_n(4), 0);
    e = ent("tt9400004", T0 + 50);
    confere("entrada nova ainda entra em memoria", diario_adicionar(4, &e), 1);
    diario_gravar_agora();
    { char *depois = dados_ler(nome4);
      confere("arquivo com cabecalho incerto ficou byte a byte intacto", depois && antes && !strcmp(depois, antes), 1);
      free(depois); }
    free(antes);

    // Sufixo hexadecimal depois de um token valido nunca pode passar: o
    // leitor compara o cabecalho inteiro, nao apenas um prefixo numerico.
    { char nome6[96];
      entrar("incerto-b", 6);
      nomeDono("incerto-b", 6, nome6, sizeof nome6);
      hexConta("incerto-b", contaHex, sizeof contaHex);
      snprintf(fraco, sizeof fraco, "# nuvio diario v1 dono=%s00\n", contaHex);
      confere("grava arquivo com token valido seguido de sufixo", dados_gravar(nome6, fraco), 1);
      antes = dados_ler(nome6);
      confere("token com sufixo nao e aceito por prefixo", diario_n(6), 0);
      e = ent("tt9600006", T0 + 55);
      confere("entrada nova do token longo entra em memoria", diario_adicionar(6, &e), 1);
      diario_gravar_agora();
      { char *depois = dados_ler(nome6);
        confere("arquivo com token longo ficou byte a byte intacto", depois && antes && !strcmp(depois, antes), 1);
        free(depois); }
      free(antes);
    }

    entrar("incerto-a", 5);
    nomeDono("incerto-a", 5, nome5, sizeof nome5);
    e = ent("tt9500005", T0 + 60);
    perfilAtivo = 5;
    confere("perfil 5 grava uma entrada valida", diario_adicionar(5, &e), 1);
    diario_gravar_agora();
    corrompido = dados_ler(nome5);
    if (corrompido) {
      size_t n = strlen(corrompido);
      char *parcial = malloc(n + 32);
      if (parcial) {
        memcpy(parcial, corrompido, n);
        strcpy(parcial + n, "tt9599999\tm\tp\tLINHA-CORTADA");
        free(corrompido);
        corrompido = parcial;
      }
      confere("grava copia truncada/corrompida do perfil 5", dados_gravar(nome5, corrompido), 1);
      antes = corrompido;
    } else {
      antes = NULL;
      confere("leu copia valida antes de corromper", 0, 1);
    }
    diario_dono("incerto-b");
    diario_dono("incerto-a");
    perfilAtivo = 5;
    confere("parte valida do arquivo corrompido ainda aparece", diario_por_titulo(5, "tt9500005", NULL, 0), 1);
    e = ent("tt9600005", T0 + 70);
    confere("nova entrada do perfil corrompido entra em memoria", diario_adicionar(5, &e), 1);
    diario_gravar_agora();
    { char *depois = dados_ler(nome5);
      confere("arquivo corrompido ficou byte a byte intacto", depois && antes && !strcmp(depois, antes), 1);
      free(depois); }
    free(antes);
  }

  diario_dono("");
  printf(falhas ? "diario_dono: %d falha(s)\n" : "diario_dono: ok\n", falhas);
  return falhas ? 1 : 0;
}
