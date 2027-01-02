// Intencoes de envio a provedores no MESMO registro duravel da edicao do
// Diario (diario.h, DiarioProvedores). Transporte ficticio: os "destinos"
// sao callbacks de bancada que capturam (destino, perfil, id, nota, rev) em
// arquivo; restart de processo real prova a recuperacao pelo journal.
//
// Provas exigidas:
//  A) edicao aceita grava rev+bits no journal e dispara na hora;
//  B) 8 -> 6 -> 8 na mesma exibicao: a conclusao do PRIMEIRO 8 (rev antiga)
//     nao apaga a edicao mais nova — bits do ultimo 8 so saem pela rev dele;
//  C) flush do arquivo principal NAO encerra pendencia de provedor;
//  D) restart imediatamente apos o unico registro duravel recupera as
//     intencoes permitidas — sem nenhuma outra gravacao no meio;
//  E) destino revogado (desconexao/identidade nao demonstravel): nada sai.
#include "diario.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

// ---- dados em arquivos de verdade ----
static char dirDados[512];
static int falharDel, falharJournal, pendLeituras;
static void caminho(const char *n, char *dst, size_t tam) { snprintf(dst, tam, "%s/%s", dirDados, n); }
char *dados_ler(const char *n) {
  char cam[600]; FILE *f; long sz; char *buf;
  if (n && !strncmp(n, "diario-pend-", 12)) pendLeituras++;
  caminho(n, cam, sizeof cam);
  f = fopen(cam, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
  buf = malloc((size_t)sz + 1);
  if (buf && fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); buf = NULL; }
  else if (buf) buf[sz] = 0;
  fclose(f);
  return buf;
}
int dados_gravar(const char *n, const char *c) {
  char cam[600]; FILE *f; int ok;
  if ((falharDel && !strncmp(n, "diario-del", 10)) ||
      (falharJournal && !strncmp(n, "diario-pend-u", 13))) return 0;
  caminho(n, cam, sizeof cam);
  f = fopen(cam, "wb");
  if (!f) return 0;
  ok = fputs(c ? c : "", f) >= 0;
  if (fclose(f) != 0) ok = 0;
  return ok;
}
int dados_apagar(const char *n) {
  char cam[600];
  if (falharJournal && !strncmp(n, "diario-pend-u", 13)) return 0;
  caminho(n, cam, sizeof cam);
  unlink(cam);
  return 1;
}

int perfis_ativo(void) { return 1; }

static char *lerCaptura(void);

// ---- destinos ficticios ----
static int gAtivo0 = 1, gAtivo1 = 1;
static int gCapturaLigada = 1;
static int gRecusar;
static void captura(const char *linha) {
  char cam[600]; FILE *f;
  if (!gCapturaLigada) return;
  snprintf(cam, sizeof cam, "%s/captura.txt", dirDados);
  f = fopen(cam, "a");
  if (f) { fputs(linha, f); fclose(f); }
}
static int cbVinculo(int destino, int perfil, char *out) {
  (void)perfil;
  if (destino ? !gAtivo1 : !gAtivo0) return 0;
  memset(out, 'a' + destino, DIARIO_PROV_VINCULO_TAM - 1);
  out[DIARIO_PROV_VINCULO_TAM - 1] = 0;
  return 1;
}
static int cbAplicavel(int destino, char tipo, int t, int e, int nota) {
  (void)nota;
  if (destino == 0) return 1;
  // contrato do simkl na bancada: sem episodio
  return !(tipo == DIARIO_SERIE && e > 0) || t == -999;
}
static int cbEnviar(int destino, int perfil, const char *id, char tipo, int t, int e,
                    int nota, unsigned long long rev, const char *hexDono, const char *vinculo,
                    int conferirRemota) {
  char linha[300];
  (void)tipo;
  (void)conferirRemota;
  assert(vinculo && vinculo[0] == 'a' + destino);
  if (gRecusar & (1 << destino)) return 0;
  // a identidade do dono atravessa o despacho — a captura prova que chega
  snprintf(linha, sizeof linha, "ENVIO d%d p%d %s:%d:%d nota=%d rev=%llu dono=%s\n",
           destino, perfil, id, t, e, nota, rev, hexDono ? hexDono : "?");
  captura(linha);
  return 1;
}

// Extrai o hex do dono gravado na captura — como o fio real, que o carrega
// desde a origem. Devolve "" se nao houver.
static void hexDaCaptura(char *hex, size_t tam) {
  char *cap = lerCaptura();
  char *dx = cap ? strstr(cap, "dono=") : NULL;
  hex[0] = 0;
  if (dx) {
    size_t k = 5;
    size_t i = 0;
    while (dx[k] && dx[k] != '\n' && dx[k] != ' ' && i + 1 < tam) hex[i++] = dx[k++];
    hex[i] = 0;
  }
  free(cap);
}

#include <dirent.h>
static char *lerJournal(void) {
  DIR *dp = opendir(dirDados);
  struct dirent *de;
  char nome[256] = "";
  if (!dp) return NULL;
  while ((de = readdir(dp)))
    if (!strncmp(de->d_name, "diario-pend-u", 13)) { snprintf(nome, sizeof nome, "%s", de->d_name); break; }
  closedir(dp);
  return nome[0] ? dados_ler(nome) : NULL;
}

static char *lerCaptura(void) { return dados_ler("captura.txt"); }


// Conclui como o fio real: com o hex do dono que atravessou o despacho.
static void concluirComHex(int destino, int perfil, unsigned long long rev) {
  char hex[65];
  hexDaCaptura(hex, sizeof hex);
  diario_provedor_concluir(destino, perfil, rev, hex);
}

// semear a ocorrencia: nota 0 inicial, aceita pelo caminho normal
static void semearPerfil(int perfil) {
  DiarioEntrada e;
  memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "tt6601");
  e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER;
  e.quando = 1790400000LL; e.seg = 100; e.hora = 50;
  assert(diario_adicionar(perfil, &e) >= 0);
  diario_gravar_agora();
}
static void semear(void) { semearPerfil(0); }

static void passo(int vezes) {
  for (int i = 0; i < vezes; i++) diario_passo();
}

int main(int argc, char **argv) {
  const char *d = getenv("PROV_DIR");
  DiarioProvedores cb;
  assert(d && argc >= 2);
  snprintf(dirDados, sizeof dirDados, "%s/dados", d);
  mkdir(dirDados, 0755);
  diario_dono("prov-owner");
  cb.vinculo = cbVinculo; cb.aplicavel = cbAplicavel; cb.enviar = cbEnviar;
  diario_provedores_registrar(&cb);

  if (!strcmp(argv[1], "semeia")) { semear(); printf("SEMEIA-OK\n"); return 0; }

  if (!strcmp(argv[1], "A1")) {
    // edicao aceita: dispara na hora com a rev no fecho, crash antes da conclusao
    semear();
    if (!diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8)) { fprintf(stderr, "A1: edicao recusada\n"); return 1; }
    usleep(50000);
    fprintf(stderr, "A1: morrendo com o envio em voo (sem concluir)\n");
    fflush(NULL);
    _exit(0);
  }
  if (!strcmp(argv[1], "A2")) {
    // arranque: o replay refaz o envio — e a conclusao desta rev limpa o bit.
    // tocar o Diario antes: o replay so roda com a loja carregada (como no app)
    (void)diario_nuvem_pendentes(0);
    passo(3);
    usleep(100000);
    printf("A2-OK\n");
    return 0;
  }

  if (!strcmp(argv[1], "B")) {
    // 8 -> 6 -> 8 na mesma exibicao, tudo em processo vivo:
    // concluir o PRIMEIRO 8 por ultimo nao pode apagar o ultimo
    unsigned long long rev1 = 0, rev2 = 0, rev3 = 0;
    char *txt, *p;
    semear();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 6));
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    // as tres revs sao distintas — lidas da captura na ordem
    { char cam[600]; FILE *f; static char big[4096]; size_t nrd;
      snprintf(cam, sizeof cam, "%s/captura.txt", dirDados);
      f = fopen(cam, "rb"); assert(f);
      nrd = fread(big, 1, sizeof big - 1, f); big[nrd] = 0; fclose(f);
      // so as linhas do destino 0: cada edicao dispara os dois destinos
      p = strstr(big, "ENVIO d0 "); assert(p); p = strstr(p, "rev="); rev1 = strtoull(p + 4, NULL, 10);
      p = strstr(p + 4, "ENVIO d0 "); assert(p); p = strstr(p, "rev="); rev2 = strtoull(p + 4, NULL, 10);
      p = strstr(p + 4, "ENVIO d0 "); assert(p); p = strstr(p, "rev="); rev3 = strtoull(p + 4, NULL, 10);
      assert(rev1 != rev2 && rev2 != rev3 && rev1 != rev3);
    }
    // conclui o primeiro 8 e o 6 — o ultimo 8 NAO pode ser confirmado por eles
    concluirComHex(0, 1, rev1);
    concluirComHex(0, 1, rev2);
    // o journal ainda tem bit do destino 0 para a rev3
    { char *j;
      j = lerJournal();
      assert(j);
      char alvo[64];
      snprintf(alvo, sizeof alvo, "R%llu", rev3);
      assert(strstr(j, alvo) != NULL);   // a edicao mais nova continua pendente
      // e a rev1 ja nao tem bit: ou sumiu do journal ou perdeu o bit
      free(j);
    }
    printf("B-OK rev1=%llu rev2=%llu rev3=%llu\n", rev1, rev2, rev3);
    return 0;
  }

  if (!strcmp(argv[1], "C1")) {
    // edicao aceita + flush confirmado do arquivo principal; bit continua
    semear();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 7));
    diario_gravar_agora();
    passo(4);   // replay + limpeza de persistidas
    // pendencia NAO pode ter saido do journal: o bit de provedor segue aberto
    { char *j;
      j = lerJournal();
      { char *pb = j ? strstr(j, "\tP") : NULL;
        if (!pb || pb[2] < '1' || pb[2] > '9') { fprintf(stderr, "C1: flush encerrou pendencia de provedor\n"); free(j); return 1; } }
      free(j);
    }
    fprintf(stderr, "C1: flush nao encerrou — morrendo sem concluir\n");
    fflush(NULL);
    _exit(0);
  }
  if (!strcmp(argv[1], "C2")) {
    // restart imediatamente apos o flush: o replay recupera a intencao
    (void)diario_nuvem_pendentes(0);
    passo(3);
    usleep(100000);
    printf("C2-OK\n");
    return 0;
  }

  if (!strcmp(argv[1], "D1")) {
    // restart IMEDIATO apos o unico registro duravel: sem flush, sem conclusao,
    // sem nenhuma outra gravacao — so o journal existe
    semear();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 9));
    fprintf(stderr, "D1: crash imediato apos o write-ahead\n");
    fflush(NULL);
    _exit(0);
  }
  if (!strcmp(argv[1], "D2")) {
    (void)diario_nuvem_pendentes(0);
    passo(3);
    usleep(100000);
    printf("D2-OK\n");
    return 0;
  }

  if (!strcmp(argv[1], "E1")) {
    // destino revogado depois do crash: bits morrem, arranque nao reenvia
    semear();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    assert(diario_provedor_revogar(0, 0));
    fprintf(stderr, "E1: revogado e crash\n");
    fflush(NULL);
    _exit(0);
  }
  if (!strcmp(argv[1], "E2")) {
    (void)diario_nuvem_pendentes(0);
    passo(3);
    usleep(100000);
    printf("E2-OK\n");
    return 0;
  }
  if (!strcmp(argv[1], "F")) {
    // vinculo ao dono original: edicao despachada sob o dono A; a conta troca
    // para B no MESMO processo; a conclusao tardia limpa o bit no journal DE A
    // — nunca no journal da conta nova nem por engano na edicao de outra conta
    char *cap, *r1, linha[64];
    unsigned long long rev1;
    FILE *f;
    semear();
    if (!diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8)) return 1;
    usleep(150000);
    cap = lerCaptura();
    r1 = cap ? strstr(cap, "rev=") : NULL;
    if (!r1) { fprintf(stderr, "F: sem despacho\n"); return 1; }
    rev1 = strtoull(r1 + 4, NULL, 10);
    free(cap);
    // guarda o caminho do journal do dono A antes da troca
    { char *j = lerJournal();
      snprintf(linha, sizeof linha, "%s", j ? "ok" : "");
      free(j); }
    diario_dono("prov-owner-B");   // a conta muda no meio do processo
    concluirComHex(0, 1, rev1);
    // o journal do dono A (arquivo que tem tt6601) ficou sem o bit do destino 0
    { char *j = lerJournal();
      char *pb;
      if (!j) { fprintf(stderr, "F: journal de A sumiu\n"); return 1; }
      pb = strstr(j, "\tP");
      if (!pb) { fprintf(stderr, "F: pendencia ilegivel\n"); free(j); return 1; }
      { int bits = atoi(pb + 2);
        if (bits & 1) { fprintf(stderr, "F: conclusao nao limpou o bit no dono original\n"); free(j); return 1; }
        if (!(bits & 2)) { fprintf(stderr, "F: limpou bit alem do destino concluido\n"); free(j); return 1; } }
      if (!strstr(j, "\tR")) { fprintf(stderr, "F: revisao perdida\n"); free(j); return 1; }
      free(j); }
    printf("F-OK rev=%llu\n", rev1);
    return 0;
  }

  if (!strcmp(argv[1], "G1")) {
    // journal ilegivel = desconhecido: revogar NAO reporta sucesso, o arquivo
    // corrompido fica intocado e o replay suspenso — so o reenvio incerto morre
    FILE *f;
    char cam[600];
    DIR *dp; struct dirent *de; char nome[256] = "";
    semear();
    if (!diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8)) return 1;
    usleep(150000);
    dp = opendir(dirDados);
    while ((de = readdir(dp)))
      if (!strncmp(de->d_name, "diario-pend-u", 13)) { snprintf(nome, sizeof nome, "%s", de->d_name); break; }
    closedir(dp);
    if (!nome[0]) { fprintf(stderr, "G: sem journal\n"); return 1; }
    snprintf(cam, sizeof cam, "%s/%s", dirDados, nome);
    f = fopen(cam, "wb");
    fputs("# nuvio diario v1 dono=xx\nlinha corrompida sem campos\n", f);
    fclose(f);
    // estado fresco de leitura: nova tentativa de limpeza le o arquivo ruim
    if (diario_provedor_revogar(0, 0)) { fprintf(stderr, "G: revogar reportou sucesso com journal ilegivel\n"); return 1; }
    // o arquivo corrompido NAO foi regravado nem apagado
    { char *j = dados_ler(nome);
      if (!j || !strstr(j, "corrompida")) { fprintf(stderr, "G: journal ruim foi tocado\n"); free(j); return 1; }
      free(j); }
    printf("G1-OK\n");
    return 0;
  }

  if (!strcmp(argv[1], "G2")) {
    // restart com journal ilegivel: o reenvio incerto fica suspenso — nada sai
    usleep(400000);
    for (int i = 0; i < 3; i++) diario_passo();
    usleep(400000);
    { char *cap = lerCaptura();
      if (cap && strstr(cap, "ENVIO")) { fprintf(stderr, "G2: reenviou com journal ilegivel\n"); free(cap); return 1; }
      free(cap); }
    printf("G2-OK\n");
    return 0;
  }

  if (!strcmp(argv[1], "H")) {
    // contador de revisao por DONO: edicao sob A, troca para B, edicao sob B
    // (contador proprio, comeca do zero), volta para A — a proxima revisao
    // continua a sequencia de A, nunca herda a de B nem reinicia
    unsigned long long revA1 = 0, revB1 = 0, revA2 = 0;
    char *cap, *r;
    semear();
    if (!diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8)) return 1;
    usleep(150000);
    cap = lerCaptura();
    r = cap ? strstr(cap, "rev=") : NULL;
    if (r) revA1 = strtoull(r + 4, NULL, 10);
    free(cap);
    // B: semeia a ocorrencia no diario dele e edita
    diario_dono("prov-owner-B");
    { DiarioEntrada e;
      memset(&e, 0, sizeof e);
      snprintf(e.id, sizeof e.id, "tt7702");
      e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER;
      e.quando = 1790400000LL; e.seg = 100; e.hora = 50;
      if (diario_adicionar(0, &e) < 0) return 1;
      diario_gravar_agora(); }
    if (!diario_definir_nota(0, "tt7702", 0, 0, 1790400000LL, 7)) return 1;
    usleep(150000);
    cap = lerCaptura();
    { char *ult = cap, *p2 = cap;
      while (p2 && (p2 = strstr(p2, "rev="))) { ult = p2; p2 += 4; }
      if (ult) revB1 = strtoull(ult + 4, NULL, 10); }
    free(cap);
    // volta para A e edita de novo — tem de continuar a sequencia de A
    diario_dono("prov-owner");
    if (!diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 6)) return 1;
    usleep(150000);
    cap = lerCaptura();
    { char *ult = cap, *p2 = cap;
      while (p2 && (p2 = strstr(p2, "rev="))) { ult = p2; p2 += 4; }
      if (ult) revA2 = strtoull(ult + 4, NULL, 10); }
    free(cap);
    if (revA1 != 1) { fprintf(stderr, "H: revA1=%llu esperado 1\n", revA1); return 1; }
    if (revB1 != 1) { fprintf(stderr, "H: revB1=%llu esperado 1 (contador proprio de B)\n", revB1); return 1; }
    if (revA2 != 2) { fprintf(stderr, "H: revA2=%llu esperado 2 (sequencia de A)\n", revA2); return 1; }
    printf("H-OK revA1=%llu revB1=%llu revA2=%llu\n", revA1, revB1, revA2);
    return 0;
  }
  if (!strcmp(argv[1], "I1")) {
    gRecusar = 3;
    for (int p = 1; p <= 2; p++) {
      semearPerfil(p);
      assert(diario_definir_nota(p, "tt6601", 0, 0, 1790400000LL, 8));
    }
    diario_dono("prov-owner-B");
    semear();
    assert(diario_definir_nota(1, "tt6601", 0, 0, 1790400000LL, 7));
    return 0;
  }
  if (!strcmp(argv[1], "I2")) {
    gRecusar = 1;
    (void)diario_nuvem_pendentes(1);
    (void)diario_nuvem_pendentes(2);
    extern long long diario_relogio_teste;
    diario_relogio_teste = 1800000000LL;
    passo(1);
    gRecusar = 0;
    diario_relogio_teste += 3600;
    passo(1);
    diario_dono("prov-owner-B");
    (void)diario_nuvem_pendentes(1);
    passo(1);
    diario_dono("prov-owner");
    (void)diario_nuvem_pendentes(1);
    (void)diario_nuvem_pendentes(2);
    diario_relogio_teste += 3600;
    passo(1);
    return 0;
  }
  if (!strcmp(argv[1], "J1")) {
    // Outra sessao do mesmo titulo impede a inferencia por titulo unico.
    DiarioEntrada outra;
    semear();
    assert(diario_entrada(0, 0, &outra));
    outra.quando -= 2 * 86400;
    assert(diario_adicionar(0, &outra) == 1);
    diario_gravar_agora();
    gRecusar = 3;
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    assert(diario_definir_tags(0, "tt6601", 0, 0, 1790400000LL, 1));
    // Cai entre o journal com a nova data e a gravacao do tombstone antigo.
    falharDel = 1;
    assert(diario_definir_data(0, "tt6601", 0, 0, 1790400000LL, 1790600000LL));
    assert(!lerCaptura());
    return 0;
  }
  if (!strcmp(argv[1], "J2")) {
    DiarioEntrada d;
    extern long long diario_relogio_teste;
    diario_relogio_teste = 1800000000LL;
    assert(diario_n(0) == 2);
    passo(1);
    assert(diario_entrada(0, 0, &d) && d.quando == 1790400000LL - 2 * 86400 && !d.nota10);
    assert(diario_entrada(0, 1, &d) && d.quando == 1790600000LL && d.nota10 == 8 && d.tags == 1);
    diario_gravar_agora();
    diario_relogio_teste += 20;
    passo(1);
    concluirComHex(0, 1, 1);
    concluirComHex(1, 1, 1);
    return 0;
  }
  if (!strcmp(argv[1], "K1")) {
    semear();
    gRecusar = 3;
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    falharJournal = 1;
    assert(diario_apagar(0, "tt6601", 0, 0, 1790400000LL));
    // Tombstone local persistido e journal antigo ainda no disco.
    char *s = lerJournal();
    assert(s && strstr(s, "\tR1\tP3"));
    free(s);
    return 0;
  }
  if (!strcmp(argv[1], "K2")) {
    assert(diario_n(0) == 0);
    passo(2);
    assert(diario_nuvem_pendentes(0) == 0);
    assert(!lerJournal() && !lerCaptura());
    return 0;
  }
  if (!strcmp(argv[1], "L1")) {
    semear();
    gRecusar = 3;
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    gRecusar = 0;
    assert(diario_definir_nota_local(0, "tt6601", 0, 0, 1790400000LL, 6));
    assert(!lerCaptura());
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 0));
    return 0;
  }
  if (!strcmp(argv[1], "L2")) {
    DiarioEntrada d;
    (void)diario_n(0);
    passo(2);
    assert(diario_entrada(0, 0, &d) && d.nota10 == 0);
    assert(!lerCaptura());
    return 0;
  }
  if (!strcmp(argv[1], "M")) {
    // P2-1: recibo concluido (J_CONFIRMACAO, provPend==0) nao dispara releitura a cada 10 s,
    // mantem idempotencia (r==2) e continua removivel por exclusao.
    extern long long diario_relogio_teste;
    char vinculo[DIARIO_PROV_VINCULO_TAM], hex[65];
    DiarioEntrada e;
    diario_relogio_teste = 1800000000LL;
    semear();
    assert(diario_definir_nota_local(0, "tt6601", 0, 0, 1790400000LL, 7));
    diario_gravar_agora();
    assert(diario_entrada(0, 0, &e) && e.nota10 == 7);
    assert(cbVinculo(0, 1, vinculo));
    unsigned dono = diario_dono_geracao();
    assert(diario_provedor_confirmar(0, 1, dono, &e, vinculo) == 1);
    { char *cap = lerCaptura();
      assert(cap);
      char *p = strstr(cap, "rev=");
      assert(p);
      unsigned long long rev = strtoull(p + 4, NULL, 10);
      free(cap);
      hexDaCaptura(hex, sizeof hex);
      diario_provedor_concluir(0, 1, rev, hex);
    }
    pendLeituras = 0;
    diario_relogio_teste += 60;
    passo(10);
    assert(pendLeituras == 0);
    assert(diario_provedor_confirmar(0, 1, dono, &e, vinculo) == 2);

    // Reinicio em processo: le uma vez na carga inicial, depois nao rele a cada 10 s.
    diario_esquecer();
    diario_dono("prov-owner");
    (void)diario_nuvem_pendentes(0);
    pendLeituras = 0;
    diario_relogio_teste += 60;
    passo(1);
    assert(pendLeituras == 1);
    pendLeituras = 0;
    diario_relogio_teste += 60;
    passo(10);
    assert(pendLeituras == 0);
    dono = diario_dono_geracao();
    assert(diario_provedor_confirmar(0, 1, dono, &e, vinculo) == 2);

    // Exclusao continua limpando o recibo mesmo com pendN == 0.
    assert(diario_apagar(0, "tt6601", 0, 0, 1790400000LL));
    assert(!lerJournal());
    return 0;
  }
  if (!strcmp(argv[1], "N1") || !strcmp(argv[1], "N1-explicita")) {
    DiarioEntrada antiga, nova;
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    extern long long diario_relogio_teste;
    diario_relogio_teste = 1800000000LL;
    semear();
    assert(diario_entrada(0, 0, &nova));
    nova.quando += 86400;
    assert(diario_adicionar(0, &nova) == 1);
    assert(diario_definir_nota_local(0, "tt6601", 0, 0, 1790400000LL, 5));
    assert(diario_entrada(0, 0, &antiga) && antiga.nota10 == 5);
    gRecusar = 3;  // A nota antiga fica no journal, sem chegar aos provedores.
    for (int dest = 0; dest < 2; dest++) {
      assert(cbVinculo(dest, 1, vinculo));
      assert(diario_provedor_confirmar(dest, 1, diario_dono_geracao(), &antiga, vinculo) == 1);
    }
    assert(!lerCaptura());
    gRecusar = 0;
    gAtivo1 = 0;  // O destino 1 nao recebe a nota nova: sua pendencia continua valida.
    if (!strcmp(argv[1], "N1-explicita")) {
      assert(diario_definir_nota_local(0, nova.id, 0, 0, nova.quando, 8));
      assert(diario_entrada(0, 1, &nova) && nova.nota10 == 8);
      assert(cbVinculo(0, 1, vinculo));
      assert(diario_provedor_confirmar(0, 1, diario_dono_geracao(), &nova, vinculo) == 1);
    } else {
      assert(diario_definir_nota(0, nova.id, 0, 0, nova.quando, 8));
    }
    char *cap = lerCaptura();
    assert(cap && strstr(cap, "ENVIO d0 p1 tt6601:0:0 nota=8 rev="));
    unsigned long long rev = strtoull(strstr(cap, "rev=") + 4, NULL, 10);
    free(cap);
    concluirComHex(0, 1, rev);
    diario_gravar_agora();
    return 0;
  }
  if (!strcmp(argv[1], "N2")) {
    DiarioEntrada e;
    extern long long diario_relogio_teste;
    diario_relogio_teste = 1800001000LL;
    assert(diario_n(0) == 2);
    passo(1);
    assert(diario_entrada(0, 0, &e) && e.nota10 == 5);
    assert(diario_entrada(0, 1, &e) && e.nota10 == 8);
    return 0;
  }
  return 9;
}
