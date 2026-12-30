// Uma linha por fala. O texto faz parte da chave para sobreviver à reordenação da fonte.
#include "perfis.h"
#include "dados.h"
static char *falasPerfil;
static int falasDono = -1;
static uint64_t falasIdentidade;
static int falaSalva(const char *id, const char *texto, int alternar) {
  char nome[64], chave[384], *p, *nova;
  int perfil = perfis_ativo();
  if (!id || !*id || !texto || !*texto || strpbrk(id, "\r\n\t")) return 0;
  int n = snprintf(chave, sizeof chave, "%s\t%s", id, texto);
  if (n <= 0 || n >= (int)sizeof chave - 1) return 0;
  for (p = strchr(chave, '\t') + 1; *p; p++)
    if (*p == '\r' || *p == '\n' || *p == '\t') *p = ' ';
  chave[n++] = '\n'; chave[n] = 0;
  snprintf(nome, sizeof nome, "falas_%d.txt", perfil);
  // sync_esquecer_usuario invalida a identidade mesmo ao voltar ao perfil 1.
  uint64_t identidade = perfis_identidade_geracao();
  if (perfil != falasDono || identidade != falasIdentidade) {
    free(falasPerfil);
    falasPerfil = dados_ler(nome);
    falasDono = perfil;
    falasIdentidade = identidade;
  }
  const char *base = falasPerfil ? falasPerfil : "";
  p = strstr(base, chave);
  while (p && p != base && p[-1] != '\n') p = strstr(p + 1, chave);
  if (!alternar) return p != NULL;
  size_t tam = strlen(base);
  nova = malloc(tam + n + 1);
  if (!nova) return -1;
  int remover = p != NULL;
  if (remover) { memcpy(nova, base, p - base); strcpy(nova + (p - base), p + n); }
  else { memcpy(nova, base, tam); strcpy(nova + tam, chave); }
  if (!dados_gravar(nome, nova)) { free(nova); return -1; }
  free(falasPerfil); falasPerfil = nova;
  return !remover;
}
