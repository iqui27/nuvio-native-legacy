#include "perfilvaga.h"
#include "dados.h"
#include "diario.h"
#include "perfis.h"
#include "sessao.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARQ_VAGOS "perfis-vagos.txt"

// Estes levam a conta no nome: varrer pela vaga apagaria tambem os de OUTRA
// conta que ja usou esta TV. O Diario tem limpeza propria (diario_perfil_apagar)
// e o avatar tambem (avatar_store_apagar_perfil).
static const char *const COM_CONTA[] = { "diario-", "avatar-", "conquistas-", "addon-modes-" };

int perfil_vaga_arquivo(const char *nome, int indice) {
  char alvo[16];
  int n;
  if (!nome || indice < 1 || indice > CONTA_PERFIL_MAX) return 0;
  for (size_t i = 0; i < sizeof COM_CONTA / sizeof *COM_CONTA; i++)
    if (!strncmp(nome, COM_CONTA[i], strlen(COM_CONTA[i]))) return 0;
  n = snprintf(alvo, sizeof alvo, "-p%d", indice);
  for (const char *s = nome; (s = strstr(s, alvo)); s += n)
    if (s > nome && !isalnum((unsigned char)s[n])) return 1;   // -p2 nao casa -p21
  return 0;
}

// As conquistas DESTA conta nesta vaga (conquistasdados.c, arquivo()).
static void prefixoConquistas(char *dst, size_t cap, int indice) {
  char conta[160] = "";
  size_t n = 0;
  for (const unsigned char *u = (const unsigned char *)sessao_usuario(); *u && n + 2 < sizeof conta; u++, n += 2)
    snprintf(conta + n, 3, "%02x", *u);
  snprintf(dst, cap, "conquistas-%s-p%d", n ? conta : "anon", indice);
}

static int varrer(int indice) {
  char conquistas[192];
  char pasta[600], (*nomes)[256] = NULL, *barra;
  int n = 0, cap = 0, apagados = 0;
  struct dirent *item;
  DIR *d;
  if (!dados_caminho(pasta, sizeof pasta, "x")) return 0;
  barra = strrchr(pasta, '/');
  if (!barra) return 0;
  barra[barra == pasta] = 0;
  prefixoConquistas(conquistas, sizeof conquistas, indice);
  d = opendir(pasta);
  if (!d) return 0;
  // Junta antes de apagar: remover no meio do readdir pode pular nomes.
  while ((item = readdir(d))) {
    if (strlen(item->d_name) >= sizeof *nomes ||
        (!perfil_vaga_arquivo(item->d_name, indice) &&
         strncmp(item->d_name, conquistas, strlen(conquistas)))) continue;
    if (n == cap) {
      int nova = cap ? cap * 2 : 32;
      void *v = realloc(nomes, (size_t)nova * sizeof *nomes);
      if (!v) break;
      nomes = v; cap = nova;
    }
    snprintf(nomes[n++], sizeof *nomes, "%s", item->d_name);
  }
  closedir(d);
  for (int i = 0; i < n; i++) apagados += dados_apagar(nomes[i]) != 0;
  free(nomes);
  return apagados;
}

// Bits das vagas a varrer de novo no proximo arranque.
static unsigned vagosLer(void) {
  char *b = dados_ler(ARQ_VAGOS);
  unsigned v = b ? (unsigned)strtoul(b, NULL, 10) : 0;
  free(b);
  return v;
}

static void vagosGravar(unsigned v) {
  char b[16];
  if (!v) { dados_apagar(ARQ_VAGOS); return; }
  snprintf(b, sizeof b, "%u\n", v);
  dados_gravar(ARQ_VAGOS, b);
}

static int valida(int p) { return p >= 1 && p <= CONTA_PERFIL_MAX; }

void perfil_vaga_removida(int indice) {
  if (!valida(indice)) return;
  // A marca vem antes: uma queda no meio termina no proximo arranque.
  vagosGravar(vagosLer() | 1u << indice);
  diario_perfil_apagar(indice, 0);
  printf("[perfis] vaga %d limpa (%d arquivos)\n", indice, varrer(indice));
}

void perfil_vaga_ocupada(int indice) {
  if (!valida(indice)) return;
  diario_perfil_apagar(indice, 1);
  printf("[perfis] vaga %d pronta para o perfil novo (%d arquivos antigos)\n", indice, varrer(indice));
  vagosGravar(vagosLer() & ~(1u << indice));
}

void perfil_vagas_arranque(void) {
  unsigned v = vagosLer();
  if (!v) return;
  for (int p = 1; p <= CONTA_PERFIL_MAX; p++) {
    int existe = 0;
    if (!(v & 1u << p)) continue;
    // Se a vaga ja tem dono de novo, os arquivos podem ser dele.
    for (int i = 0; i < perfis_n(); i++) {
      const ContaPerfil *c = perfis_item(i);
      if (c && c->indice == p) existe = 1;
    }
    if (!existe) varrer(p);
  }
  vagosGravar(0);
}
