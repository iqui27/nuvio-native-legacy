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
static int falharPrincipal;
static int falharLateral;
static int falharLeituraPrincipal;
static int falharLeituraNovo;
int perfis_ativo(void) { return perfilAtivo; }

static void caminho(const char *nome, char out[512]) { snprintf(out, 512, "%s/%s", pasta, nome); }
int dados_gravar(const char *nome, const char *conteudo) {
  char c[512]; FILE *f;
  if (falharGravacao ||
      (falharPrincipal && strstr(nome, "diario-u") && !strstr(nome, "-novo")) ||
      (falharLateral && strstr(nome, "-novo"))) return 0;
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
  if ((falharLeituraPrincipal && strstr(nome, "diario-u") && !strstr(nome, "-novo")) ||
      (falharLeituraNovo && strstr(nome, "-novo"))) return NULL;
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
static int entradaPublica(int perfil, const char *id, long long quando, DiarioEntrada *out) {
  int i, n = diario_n(perfil);
  DiarioEntrada e;
  for (i = 0; i < n; i++) {
    if (!diario_entrada(perfil, i, &e)) continue;
    if (!strcmp(e.id, id) && e.quando == quando) {
      if (out) *out = e;
      return 1;
    }
  }
  return 0;
}

static int gravarBinario(const char *nome, const char *b, size_t n) {
  char c[512]; FILE *f;
  caminho(nome, c);
  f = fopen(c, "wb");
  if (!f) return 0;
  if (n && fwrite(b, 1, n, f) != n) { fclose(f); return 0; }
  return fclose(f) == 0;
}
static void nomeNovoDono(const char *conta, int perfil, char *out, size_t tam) {
  char nome[96];
  size_t n;
  nomeDono(conta, perfil, nome, sizeof nome);
  n = strlen(nome);
  if (n > 4 && n + 5 < tam) {
    memcpy(out, nome, n - 4);
    memcpy(out + n - 4, "-novo.txt", 10);
  } else if (tam) out[0] = 0;
}

static void entrar(const char *conta, int perfil) {
  perfilAtivo = perfil;
  diario_dono(conta);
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

  printf("\nlegado anterior nunca migra automaticamente e original fica intacto:\n");
  { char nome[96], *atual;
    entrar("mig-a", 2);
    e = ent("tt9300002", T0 + 30);
    confere("conta mig-a grava perfil 2", diario_adicionar(2, &e), 1);
    diario_gravar_agora();
    nomeDono("mig-a", 2, nome, sizeof nome);
    atual = dados_ler(nome);
    confere("leu copia forte para fabricar legado ficticio", atual != NULL, 1);
    if (atual) confere("grava legado ficticio no nome antigo", dados_gravar("diario-p2.txt", atual), 1);
    confere("remove a copia forte para simular atualizacao", dados_apagar(nome), 1);
    diario_dono("mig-b");
    diario_dono("mig-a");
    perfilAtivo = 2;
    confere("conteudo no nome antigo nao e atribuido", diario_por_titulo(2, "tt9300002", NULL, 0), 0);
    { char *legadoDepois = dados_ler("diario-p2.txt");
      confere("legado original ficou byte a byte intacto", legadoDepois && atual && !strcmp(legadoDepois, atual), 1);
      free(legadoDepois); }
    e = ent("tt9300003", T0 + 31);
    confere("entrada nova apos atualizacao entra em memoria", diario_adicionar(2, &e), 1);
    diario_gravar_agora();
    confere("copia forte nova existe sem apagar legado", arqExiste(nome), 1);
    confere("legado continua preservado apos gravacao nova", arqExiste("diario-p2.txt"), 1);
    { char *forte = dados_ler(nome);
      confere("copia forte nova contem a entrada nova", forte && strstr(forte, "tt9300003") != NULL, 1);
      confere("copia forte nova nao importa o legado", forte && strstr(forte, "tt9300002") == NULL, 1);
      free(forte); }
    free(atual);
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

  printf("\nerro passageiro de leitura nao perde historico em nenhum arquivo:\n");
  { char nome10[96], novo10[96];
    entrar("erro-a", 4);
    nomeDono("erro-a", 4, nome10, sizeof nome10);
    nomeNovoDono("erro-a", 4, novo10, sizeof novo10);
    e = ent("tt9800001", T0 + 300);
    e.flags = DIARIO_F_CORACAO | DIARIO_F_REVIEW;
    e.nota10 = 7;
    e.hora = 21;
    e.seg = 5400;
    e.durSeg = 5400;
    confere("erro: primeira entrada base entra", diario_adicionar(4, &e), 1);
    e = ent("tt9800002", T0 + 301);
    confere("erro: segunda entrada base entra", diario_adicionar(4, &e), 1);
    diario_gravar_agora();

    entrar("erro-b", 4);
    entrar("erro-a", 4);
    falharLeituraPrincipal = 1;
    confere("erro no principal deixa historico fora da memoria", diario_n(4), 0);
    e = ent("tt9800003", T0 + 302);
    confere("entrada criada com principal ilegivel entra", diario_adicionar(4, &e), 1);
    e = ent("tt9800001", T0 + 300);
    e.origem = DIARIO_ORIG_TRAKT;
    e.flags = DIARIO_F_DATA_APROX | DIARIO_F_PARCIAL;
    e.hora = 3;
    e.seg = 100;
    e.durSeg = 100;
    confere("reimportacao com principal ilegivel entra na lateral", diario_adicionar(4, &e), 1);
    diario_gravar_agora();
    confere("entrada criada com principal ilegivel vai para lateral", arqExiste(novo10), 1);
    falharLeituraPrincipal = 0;

    entrar("erro-b", 4);
    entrar("erro-a", 4);
    confere("retorno do principal recupera historico antigo sem duplicar", diario_por_titulo(4, "tt9800001", NULL, 0), 1);
    { DiarioEntrada pub;
      confere("le entrada fundida para conferir marcas", entradaPublica(4, "tt9800001", T0 + 300, &pub), 1);
      confere("fusao da gemea preserva coracao", (pub.flags & DIARIO_F_CORACAO) != 0, 1);
      confere("fusao da gemea preserva review", (pub.flags & DIARIO_F_REVIEW) != 0, 1);
      confere("fusao da gemea preserva nota do principal", pub.nota10, 7);
      confere("gemea menos confiavel nao rebaixa hora", pub.hora, 21);
      confere("gemea menos confiavel nao rebaixa duracao", pub.seg, 5400);
      confere("gemea menos confiavel nao torna parcial", (pub.flags & DIARIO_F_PARCIAL) != 0, 0);
      confere("gemea menos confiavel nao torna aproximada", (pub.flags & DIARIO_F_DATA_APROX) != 0, 0); }
    confere("retorno do principal recupera segunda base", diario_por_titulo(4, "tt9800002", NULL, 0), 1);
    confere("retorno do principal recupera entrada lateral", diario_por_titulo(4, "tt9800003", NULL, 0), 1);
    e = ent("tt9800004", T0 + 303);
    confere("entrada seguinte com principal sao entra", diario_adicionar(4, &e), 1);
    falharPrincipal = 1;
    diario_gravar_agora();
    { char *latPend = dados_ler(novo10);
      confere("gemea lateral fica enquanto principal nao confirma", latPend && strstr(latPend, "tt9800001") != NULL, 1);
      free(latPend); }
    falharPrincipal = 0;
    diario_gravar_agora();
    { char *principalErr = dados_ler(nome10), *latLimpa = dados_ler(novo10);
      confere("principal ainda contem primeira base", principalErr && strstr(principalErr, "tt9800001") != NULL, 1);
      confere("principal ainda contem segunda base", principalErr && strstr(principalErr, "tt9800002") != NULL, 1);
      confere("lateral limpa gemea depois do principal confirmar", latLimpa && strstr(latLimpa, "tt9800001") == NULL, 1);
      free(principalErr); free(latLimpa); }

    entrar("erro-b", 4);
    entrar("erro-a", 4);
    falharLeituraNovo = 1;
    confere("erro na lateral esconde so a entrada lateral", diario_por_titulo(4, "tt9800003", NULL, 0), 0);
    confere("erro na lateral preserva base do principal", diario_por_titulo(4, "tt9800001", NULL, 0), 1);
    e = ent("tt9800005", T0 + 304);
    confere("entrada criada com lateral ilegivel entra no principal", diario_adicionar(4, &e), 1);
    diario_gravar_agora();
    falharLeituraNovo = 0;

    entrar("erro-b", 4);
    entrar("erro-a", 4);
    confere("retorno da lateral recupera entrada lateral", diario_por_titulo(4, "tt9800003", NULL, 0), 1);
    confere("retorno da lateral preserva entrada do principal", diario_por_titulo(4, "tt9800005", NULL, 0), 1);
    confere("historico completo sobrevive aos dois erros", diario_n(4), 5);
    confere("apagar entrada lateral funciona", diario_apagar(4, "tt9800003", 0, 0, 0), 1);
    confere("apagar entrada do principal funciona", diario_apagar(4, "tt9800001", 0, 0, 0), 1);
    diario_gravar_agora();
    entrar("erro-b", 4);
    entrar("erro-a", 4);
    confere("entrada lateral apagada nao ressurge", diario_por_titulo(4, "tt9800003", NULL, 0), 0);
    confere("entrada principal apagada nao ressurge", diario_por_titulo(4, "tt9800001", NULL, 0), 0);
    confere("particoes preservam o restante apos apagados", diario_n(4), 3);
  }

  printf("\nNUL dentro do arquivo forte marca incerteza sem apagar nada:\n");
  { char nome7[96], novo7[96], conteudo[512];
    int n;
    entrar("nul-a", 7);
    nomeDono("nul-a", 7, nome7, sizeof nome7);
    nomeNovoDono("nul-a", 7, novo7, sizeof novo7);
    hexConta("nul-a", contaHex, sizeof contaHex);
    n = snprintf(conteudo, sizeof conteudo,
      "# nuvio diario v1 dono=%s\n"
      "tt9700007\tm\tp\t0\t0\t%lld\t0\t-1\t0\t0\t0\t0\t0\t000000\t0\t0\n",
      contaHex, T0 + 80);
    confere("prepara arquivo valido com NUL final", n > 0 && gravarBinario(nome7, conteudo, (size_t)n + 1), 1);
    perfilAtivo = 7;
    confere("arquivo com NUL nao empresta prefixo incerto", diario_por_titulo(7, "tt9700007", NULL, 0), 0);
    e = ent("tt9700008", T0 + 90);
    confere("entrada nova com NUL no principal entra em memoria", diario_adicionar(7, &e), 1);
    diario_gravar_agora();
    confere("principal com NUL nao foi regravado", arqExiste(nome7), 1);
    confere("continuidade forte foi gravada para o NUL", arqExiste(novo7), 1);
  }

  printf("\nas duas particoes ilegiveis recusam entrada e importacao:\n");
  { char curTrakt[64], curSimkl[64];
    entrar("semdestino-a", 8);
    falharLeituraPrincipal = 1;
    falharLeituraNovo = 1;
    confere("erro nos dois arquivos deixa perfil vazio", diario_n(8), 0);
    e = ent("tt9900009", T0 + 500);
    confere("entrada sem particao gravavel e recusada", diario_adicionar(8, &e), -1);
    confere("lote sem particao gravavel devolve erro", diario_adicionar_lote(8, &e, 1), -1);
    confere("cursor Trakt nao avanca sem particao gravavel", diario_trakt_cursor(8, T0 + 501, diario_dono_geracao()), 0);
    confere("cursor Simkl nao avanca sem particao gravavel", diario_simkl_cursor(8, T0 + 501, diario_dono_geracao()), 0);
    snprintf(curTrakt, sizeof curTrakt, "diario-trakt-%08x-p8.txt", diario_dono_hash());
    snprintf(curSimkl, sizeof curSimkl, "diario-simkl-%08x-p8.txt", diario_dono_hash());
    confere("cursor Trakt recusado nao foi gravado", arqExiste(curTrakt), 0);
    confere("cursor Simkl recusado nao foi gravado", arqExiste(curSimkl), 0);
    falharLeituraPrincipal = 0;
    falharLeituraNovo = 0;
  }

  printf("\nedicao so e confirmada depois da limpeza da gemea:\n");
  { char nomeP[96], nomeL[96];
    entrar("reconcilia-a", 8);
    nomeDono("reconcilia-a", 8, nomeP, sizeof nomeP);
    nomeNovoDono("reconcilia-a", 8, nomeL, sizeof nomeL);
    e = ent("tt9820001", T0 + 700);
    e.nota10 = 7;
    confere("base da reconciliacao entra no principal", diario_adicionar(8, &e), 1);
    diario_gravar_agora();

    entrar("reconcilia-b", 8);
    entrar("reconcilia-a", 8);
    falharLeituraPrincipal = 1;
    confere("principal fora esconde base da reconciliacao", diario_n(8), 0);
    e = ent("tt9820001", T0 + 700);
    e.origem = DIARIO_ORIG_TRAKT;
    e.nota10 = 7;
    confere("reimportacao gemea entra na lateral", diario_adicionar(8, &e), 1);
    diario_gravar_agora();
    falharLeituraPrincipal = 0;

    entrar("reconcilia-b", 8);
    entrar("reconcilia-a", 8);
    confere("principal retorna com gemea reconciliada", entradaPublica(8, "tt9820001", T0 + 700, NULL), 1);
    confere("edicao durante limpeza pendente e recusada", diario_definir_nota(8, "tt9820001", 0, 0, T0 + 700, 9), 0);
    diario_gravar_agora();
    confere("edicao apos limpeza confirmada e aceita", diario_definir_nota(8, "tt9820001", 0, 0, T0 + 700, 9), 1);
    falharLateral = 1;
    diario_gravar_agora();
    falharLateral = 0;

    entrar("reconcilia-b", 8);
    entrar("reconcilia-a", 8);
    { DiarioEntrada pub;
      confere("entrada reconciliada sobrevive a falha da lateral", entradaPublica(8, "tt9820001", T0 + 700, &pub), 1);
      confere("nota confirmada nao volta apos reinicio", pub.nota10, 9); }
    (void)nomeP; (void)nomeL;
  }

  printf("\nteto de 20 mil preserva historico e recusa excesso:\n");
  { static DiarioEntrada muitos[DIARIO_MAX];
    int i;
    DiarioEntrada primeira;
    entrar("teto-a", 8);
    for (i = 0; i < DIARIO_MAX; i++) {
      char id[32];
      snprintf(id, sizeof id, "tt88%05d", i);
      muitos[i] = ent(id, T0 + 1000 + i);
    }
    confere("lote no teto entra inteiro", diario_adicionar_lote(8, muitos, DIARIO_MAX), DIARIO_MAX);
    confere("diario no teto mostra 20 mil", diario_n(8), DIARIO_MAX);
    e = ent("tt8899999", T0 + 99999);
    confere("entrada acima do teto e recusada", diario_adicionar(8, &e), -1);
    confere("lote acima do teto devolve erro", diario_adicionar_lote(8, &e, 1), -1);
    confere("teto continua em 20 mil sem descarte", diario_n(8), DIARIO_MAX);
    confere("primeira entrada continua visivel", diario_entrada(8, 0, &primeira) && !strcmp(primeira.id, "tt8800000"), 1);
    confere("edicao de entrada existente no teto ainda responde", diario_definir_nota(8, "tt8800000", 0, 0, T0 + 1000, 8), 1);
    diario_gravar_agora();

    // Com principal fora, uma lateral com uma entrada nova e uma gemea leva o
    // conjunto a 20.001. Ao voltar, os arquivos ficam preservados e o perfil
    // mostra apenas as 20 mil mais recentes, sem fingir edicao/escrita segura.
    entrar("teto-b", 8);
    entrar("teto-a", 8);
    e = ent("tt8899998", T0 + 99998);
    confere("entrada nova depois de recarregar o teto e recusada", diario_adicionar(8, &e), -1);
    confere("teto recarregado continua em 20 mil", diario_n(8), DIARIO_MAX);
    falharLeituraPrincipal = 1;
    entrar("teto-b", 8);
    entrar("teto-a", 8);
    confere("principal cheio fora esconde teto temporariamente", diario_n(8), 0);
    e = ent("tt8800000", T0 + 1000);
    e.origem = DIARIO_ORIG_TRAKT;
    confere("gemea de perfil cheio entra na lateral", diario_adicionar(8, &e), 1);
    e = ent("tt8900001", T0 + 100000);
    confere("entrada lateral acima do conjunto entra temporariamente", diario_adicionar(8, &e), 1);
    diario_gravar_agora();
    falharLeituraPrincipal = 0;

    entrar("teto-b", 8);
    entrar("teto-a", 8);
    { char *antP = NULL, *antL = NULL;
      char nomeP[96], nomeL[96];
      nomeDono("teto-a", 8, nomeP, sizeof nomeP);
      nomeNovoDono("teto-a", 8, nomeL, sizeof nomeL);
      antP = dados_ler(nomeP); antL = dados_ler(nomeL);
      confere("conjunto acima do teto mostra so 20 mil", diario_n(8), DIARIO_MAX);
      e = ent("tt8900002", T0 + 100001);
      confere("entrada nova acima do conjunto e recusada", diario_adicionar(8, &e), -1);
      confere("edicao acima do conjunto e recusada", diario_definir_nota(8, "tt8800001", 0, 0, T0 + 1001, 8), 0);
      diario_gravar_agora();
      { char *depP = dados_ler(nomeP), *depL = dados_ler(nomeL);
        confere("principal acima do teto ficou intacto", depP && antP && !strcmp(depP, antP), 1);
        confere("lateral acima do teto ficou intacta", depL && antL && !strcmp(depL, antL), 1);
        free(depP); free(depL); }
      free(antP); free(antL); }
  }

  printf("\nrewatch feito na lateral volta marcado depois do principal retornar:\n");
  { DiarioTitulo ag;
    entrar("rewatch-a", 8);
    e = ent("tt9810001", T0 + 400);
    e.tipo = DIARIO_SERIE; e.temporada = 1; e.episodio = 1;
    confere("primeira vez do episodio entra no principal", diario_adicionar(8, &e), 1);
    diario_gravar_agora();

    entrar("rewatch-b", 8);
    entrar("rewatch-a", 8);
    falharLeituraPrincipal = 1;
    confere("principal fora esconde primeira vez temporariamente", diario_n(8), 0);
    e = ent("tt9810001", T0 + 400 + 8 * 3600);
    e.tipo = DIARIO_SERIE; e.temporada = 1; e.episodio = 1;
    confere("rewatch com principal fora entra na lateral", diario_adicionar(8, &e), 1);
    diario_gravar_agora();
    falharLeituraPrincipal = 0;

    entrar("rewatch-b", 8);
    entrar("rewatch-a", 8);
    confere("titulo recuperado depois do rewatch", diario_titulo(8, "tt9810001", &ag), 1);
    confere("duas entradas continuam contando duas vezes", ag.vezes, 2);
    confere("rewatch nao conta episodio distinto de novo", ag.episodios, 1);
  }

  printf("\nlinha final sem LF na lateral e truncamento incerto:\n");
  { char nomeLat[96], linha[640];
    int n;
    entrar("trunc-a", 6);
    nomeNovoDono("trunc-a", 6, nomeLat, sizeof nomeLat);
    hexConta("trunc-a", contaHex, sizeof contaHex);
    n = snprintf(linha, sizeof linha,
      "# nuvio diario v1 dono=%s\n"
      "tt9910010	m	p	0	0	%lld	0	-1	0	0	0	0	0	000000	0	0",
      contaHex, T0 + 600);
    confere("prepara lateral com linha valida sem LF final", n > 0 && dados_gravar(nomeLat, linha), 1);
    antes = dados_ler(nomeLat);
    perfilAtivo = 6;
    confere("linha sem LF nao entra como lateral valida", diario_por_titulo(6, "tt9910010", NULL, 0), 0);
    e = ent("tt9910011", T0 + 601);
    confere("entrada nova usa principal com lateral incerta preservada", diario_adicionar(6, &e), 1);
    diario_gravar_agora();
    { char *depois = dados_ler(nomeLat);
      confere("lateral truncada ficou byte a byte intacta", depois && antes && !strcmp(depois, antes), 1);
      free(depois); }
    free(antes);
  }

  diario_dono("");
  printf(falhas ? "diario_dono: %d falha(s)\n" : "diario_dono: ok\n", falhas);
  return falhas ? 1 : 0;
}
