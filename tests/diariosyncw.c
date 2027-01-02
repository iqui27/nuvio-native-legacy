// Janela crash-entre-journal-e-sync, teste independente com restart de
// processo real e transporte ficticio. Fase 1: nota velha ja sincronizada,
// zero pendencias, edicao aceita, morte real (_exit, sem flush nem limpeza).
// Fase 2: processo novo — carga, replay, consumidor normal de nuvem; o
// transporte ficticio grava url/cabecalhos/corpo de cada POST em arquivo
// para verificacao do payload (titulo, data, conta/perfil, nota).
#include "diarionuvem.h"
#include "ilha.h"
#include "perfis.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include "../src/diarionuvem.c"
int layout_modo_mobile(void) { return 0; }   // TV: a folha de 640 da ilha

extern long long diario_relogio_teste;

static int active = 2, logged = 1;
static ContaPerfil profiles[2] = {{.indice = 1, .primario = 1}, {.indice = 2}};
int perfis_ativo(void) { return active; }
int perfis_n(void) { return 2; }
const ContaPerfil *perfis_item(int i) { return i >= 0 && i < 2 ? &profiles[i] : NULL; }
const ContaPerfil *perfis_item_ativo(void) { return &profiles[active - 1]; }
const char *i18n(const char *s) { return s; }
int sessao_logada(void) { return logged; }
int sessao_token_copiar(char *dst, size_t n) { snprintf(dst, n, "%s", logged ? "tok-conta-ficticia" : ""); return logged; }
void ilha_avisar_ex(const IlhaAvisoEx *a) { (void)a; }
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned ms, int k) { (void)c; (void)t; (void)i; (void)x; (void)ms; (void)k; }
int ilha_tem(const char *c) { (void)c; return 0; }

static char dirDados[512];
static void caminho(const char *n, char *dst, size_t tam) {
  snprintf(dst, tam, "%s/%s", dirDados, n);
}
char *dados_ler(const char *n) {
  char cam[600]; FILE *f; long sz; char *buf;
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
  caminho(n, cam, sizeof cam);
  f = fopen(cam, "wb");
  if (!f) return 0;
  ok = fputs(c ? c : "", f) >= 0;
  if (fclose(f) != 0) ok = 0;
  return ok;
}
int dados_apagar(const char *n) {
  char cam[600];
  caminho(n, cam, sizeof cam);
  unlink(cam);
  return 1;
}

// transporte ficticio: registra cada POST em captura.txt — url, autenticacao
// da conta, cabecalho de perfil e o corpo — e responde sucesso vazio valido.
static void capturar(const char *u, const char *const *c, const char *b) {
  char cam[600]; FILE *f;
  snprintf(cam, sizeof cam, "%s/captura.txt", dirDados);
  f = fopen(cam, "a");
  if (!f) return;
  fprintf(f, "POST url=%s\n", u ? u : "?");
  if (c) for (int i = 0; c[i]; i++) fprintf(f, "  cab=%s\n", c[i]);
  fprintf(f, "  corpo=%s\n", b ? b : "");
  fclose(f);
}
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) {
  (void)s;
  capturar(u, c, b);
  *st = 200;
  return strdup("{\"rev\":7}");
}
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c;
  *st = 200;
  return strdup("{\"itens\":[],\"apagados\":[],\"mais\":0,\"ate\":0,\"rev\":7}");
}

static void bombear(int ms) {
  for (int i = 0; i < ms; i++) { diarionuvem_passo(); usleep(1000); }
}
static void bombearAteZerar(void) {
  for (int i = 0; i < 8000; i++) {
    diarionuvem_passo();
    if (!diario_nuvem_pendentes(2) && !atomic_load(&ocupado)) { usleep(20000); diarionuvem_passo(); if (!diario_nuvem_pendentes(2)) return; }
    usleep(1000);
  }
}
static void marcarCaptura(const char *rotulo) {
  char cam[600]; FILE *f;
  snprintf(cam, sizeof cam, "%s/captura.txt", dirDados);
  f = fopen(cam, "a");
  if (f) { fprintf(f, "== %s ==\n", rotulo); fclose(f); }
}

int main(int argc, char **argv) {
  const char *d = getenv("SYNCW_DIR");
  assert(d && argc >= 2);
  snprintf(dirDados, sizeof dirDados, "%s/dados", d);
  mkdir(dirDados, 0755);
  diario_relogio_teste = 1790400000LL;
  diario_iniciar();
  diario_dono("syncw-owner");

  if (!strcmp(argv[1], "1")) {
    DiarioEntrada e;
    memset(&e, 0, sizeof e);
    snprintf(e.id, sizeof e.id, "tt6601");
    e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER;
    e.quando = 1790400000LL; e.hora = -1; e.nota10 = 5;
    diario_nuvem_definir(2, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(2, DIARIO_NUVEM_SIM);
    assert(diario_adicionar_lote(2, &e, 1) >= 0);
    diario_relogio_teste += 3;
    diario_gravar_agora();   // nota 5 duravel no arquivo principal
    marcarCaptura("fase1-antes-do-primeiro-envio");
    bombearAteZerar();
    if (diario_nuvem_pendentes(2) != 0) { fprintf(stderr, "FASE1: pendencias nao zeraram\n"); return 1; }
    // estado inicial do teste: nota velha 5 ja sincronizada, zero pendencias
    marcarCaptura("fase1-nota5-sincronizada-zero-pendencias");
    diario_relogio_teste += 3;
    // edicao aceita: write-ahead no journal, sincrono
    if (diario_definir_nota(2, "tt6601", 0, 0, 1790400000LL, 8) != 1) { fprintf(stderr, "FASE1: edicao recusada\n"); return 1; }
    fprintf(stderr, "FASE1: nota 8 aceita e jornalizada; morrendo sem flush nem sync\n");
    marcarCaptura("fase1-crash");
    fflush(NULL);
    _exit(0);   // morte real: sem diario_esquecer, sem flush, sem sync
  }

  if (!strcmp(argv[1], "2")) {
    DiarioEntrada x; int i, n, achou = 0;
    marcarCaptura("fase2-arranque");
    // consulta carrega a loja; passo roda o replay do journal
    n = diario_n(2);
    for (i = 0; i < n; i++)
      if (diario_entrada(2, i, &x) && !strcmp(x.id, "tt6601")) achou = 1;
    diario_relogio_teste += 10;
    diario_passo();
    bombear(30);
    n = diario_n(2);
    for (i = 0; i < n; i++)
      if (diario_entrada(2, i, &x) && !strcmp(x.id, "tt6601") && x.nota10 == 8) achou = 2;
    if (achou != 2) { fprintf(stderr, "FASE2: replay nao devolveu a nota 8 (achou=%d)\n", achou); return 1; }
    fprintf(stderr, "FASE2: nota 8 recuperada pelo replay; consumidor normal rodando\n");
    bombearAteZerar();
    if (diario_nuvem_pendentes(2) != 0) {
      fprintf(stderr, "FASE2-SEM-ENVIO: pendencias=%d — a nota recuperada nunca sairia\n", diario_nuvem_pendentes(2));
      return 2;
    }
    marcarCaptura("fase2-fim");
    printf("FASE2-OK\n");
    return 0;
  }
  return 9;
}
