// O disco daqui demora 300 ms por gravacao, como o fsync de um cartao ocupado.
#include "progresso.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static char *arquivo;
static int gravacoes, falhar, demora = 300;
char *dados_ler(const char *nome) {
  char *r;
  if (strcmp(nome, "progresso.txt")) return NULL;
  pthread_mutex_lock(&trava); r = arquivo ? strdup(arquivo) : NULL; pthread_mutex_unlock(&trava);
  return r;
}
int dados_gravar(const char *nome, const char *texto) {
  if (strcmp(nome, "progresso.txt")) return 1;
  usleep((unsigned)demora * 1000);
  pthread_mutex_lock(&trava);
  gravacoes++;
  if (!falhar) { free(arquivo); arquivo = strdup(texto); }
  pthread_mutex_unlock(&trava);
  return !falhar;
}
int dados_apagar(const char *nome) {
  if (strcmp(nome, "progresso.txt")) return 1;
  pthread_mutex_lock(&trava); free(arquivo); arquivo = NULL; pthread_mutex_unlock(&trava);
  return 1;
}
int perfis_ativo(void) { return 1; }
static double ms(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1e3 + t.tv_nsec / 1e6; }
static double pos(const char *id) { ProgRegistro r; return prog_por_chave(id, &r) ? r.posSeg : -1; }
static void *gravador(void *u) { (void)u; assert(prog_gravar_local("tt0000001", 0, 0, 100, 6000, 1)); return NULL; }

int main(void) {
  ProgRegistro r[4];
  pthread_t t;
  double t0;
  prog_ler(r, 4);
  // Outro fio gravando: quem le nao espera e ja ve o ponto novo.
  assert(!pthread_create(&t, NULL, gravador, NULL));
  usleep(100000);
  t0 = ms();
  assert(prog_ler(r, 4) == 1 && r[0].posSeg == 100);
  t0 = ms() - t0;
  printf("leitura durante a gravacao: %.0f ms\n", t0);
  assert(t0 < 100);
  pthread_join(t, NULL);
#ifndef SO_LEITURA
  // Sem adiar: volta so com o arquivo gravado (saida, fundo).
  unsigned rev = prog_revisao();
  assert(prog_gravar_local("tt0000001", 0, 0, 150, 6000, 1) && strstr(arquivo, "\t150\t"));
  assert(prog_revisao() != rev);
  // Adiado: volta na hora, a memoria ja sabe, o disco recebe o ultimo.
  rev = prog_revisao(); gravacoes = 0;
  prog_disco_adiado(1);
  t0 = ms();
  for (int i = 1; i <= 5; i++) assert(prog_gravar_local("tt0000001", 0, 0, 200 + i, 6000, 1));
  t0 = ms() - t0;
  prog_disco_adiado(0);
  printf("cinco pontos adiados: %.0f ms\n", t0);
  assert(t0 < 100 && pos("tt0000001") == 205 && prog_revisao() != rev);
  // A gravacao normal logo depois vence a adiada que ainda esta no disco.
  usleep(50000);
  assert(prog_gravar_local("tt0000001", 0, 0, 900, 6000, 1) && strstr(arquivo, "\t900\t"));
  usleep(1000000);
  // Uma so se o fio do disco acorda tarde (maquina cheia): a adiada ja foi junto.
  assert(strstr(arquivo, "\t900\t") && gravacoes >= 1 && gravacoes <= 3);
  // Adiada e reabertura: a releitura espera o disco.
  prog_disco_adiado(1); assert(prog_gravar_local("tt0000001", 0, 0, 1000, 6000, 1)); prog_disco_adiado(0);
  prog_invalidar();
  assert(pos("tt0000001") == 1000);
  // Disco que recusa: sem adiar diz que nao gravou; a proxima gravacao leva tudo.
  falhar = 1; assert(!prog_gravar_local("tt0000001", 0, 0, 1100, 6000, 1)); falhar = 0;
  assert(prog_gravar_local("tt0000002", 0, 0, 50, 6000, 1) && strstr(arquivo, "\t1100\t"));
  // Sair da conta com ponto adiado no caminho: o arquivo nao volta.
  prog_disco_adiado(1); assert(prog_gravar_local("tt0000001", 0, 0, 1200, 6000, 1)); prog_disco_adiado(0);
  prog_esquecer_tudo();
  usleep(700000);
  assert(!arquivo && prog_ler(r, 4) == 0);
  // Marcas do Continuar tambem mudam a resposta.
  rev = prog_revisao(); prog_marcar_removido("tt0000001"); assert(prog_revisao() != rev);
  rev = prog_revisao(); prog_ocultar_continuar("tt0000001"); assert(prog_revisao() != rev);
  rev = prog_revisao(); prog_ler(r, 4); assert(prog_revisao() == rev);
#endif
  puts("progresso_disco: ok");
  return 0;
}
