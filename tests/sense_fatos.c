// A regra dos cards "Temporada nova" e "Quase no fim" (src/sensefatos.c), sem rede.
#include "sensefatos.h"
#include "faroldica.h"
#include "diario.h"
#include "progresso.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int agenda_episodios_baixar(const char *i, AgEp *v, int m) { (void)i; (void)v; (void)m; return 0; }
// 2026-12-25 e o hoje de todos os casos.
int agenda_dias(const char *iso) { int y, m, d; assert(sscanf(iso, "%d-%d-%d", &y, &m, &d) == 3); return (y - 2026) * 365 + (m - 12) * 30 + d - 25; }
int vistoep_estado(const char *i, int t, int e) { (void)i; (void)t; (void)e; return -1; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int prog_ler(ProgRegistro *s, int m) { (void)s; (void)m; return 0; }
int diario_n_titulos(int p) { (void)p; return 0; }
int diario_titulo_i(int p, int i, DiarioTitulo *s) { (void)p; (void)i; (void)s; return 0; }
int diario_ultimo_episodio(int p, const char *i, int *t, int *e, long long *q) { (void)p; (void)i; (void)t; (void)e; (void)q; return 0; }
void faroldica_regras_atualizadas(void) {}
static AgEp v[64]; static int n;
static void temp(int t, int eps, const char *data, int vistos) {
  for (int e = 1; e <= eps; e++, n++) { memset(&v[n], 0, sizeof v[n]); v[n].temporada = t; v[n].episodio = e; v[n].visto = e <= vistos ? 1 : -1; snprintf(v[n].data, sizeof v[n].data, "%s", data); }
}
int main(void) {
  const char *H = "2026-12-25"; SenseFato f;
  // Quase no fim: 10 episodios, viu 7, parada ha uma semana.
  n = 0; temp(1, 10, "2024-01-10", 10); temp(2, 10, "2026-01-10", 7);
  assert(sensefatos_julgar(v, n, H, 2, 7, 7, &f) == SF_FALTA && f.temporada == 2 && f.episodio == 8 && f.faltam == 3 && f.total == 10);
  assert(!sensefatos_julgar(v, n, H, 2, 7, 1, &f));          // vendo agora: e do Continuar assistindo
  // Viu fora de ordem: o 9 ja foi, faltam 8 e 10.
  v[10 + 8].visto = 1; assert(sensefatos_julgar(v, n, H, 2, 7, 7, &f) == SF_FALTA && f.faltam == 2 && f.episodio == 8);
  // Temporada ainda no ar nao "fecha".
  n = 0; temp(1, 9, "2026-11-10", 8); temp(1, 0, "", 0); v[n] = v[n - 1]; v[n].episodio = 10; v[n].visto = -1; snprintf(v[n].data, 12, "2027-01-05"); n++;
  assert(!sensefatos_julgar(v, n, H, 1, 8, 7, &f));
  // Faltando demais.
  n = 0; temp(1, 20, "2024-01-10", 10); assert(!sensefatos_julgar(v, n, H, 1, 10, 30, &f));
  // Temporada nova ha 15 dias, a anterior terminada.
  n = 0; temp(1, 8, "2025-01-10", 8); temp(2, 6, "2026-12-10", 0);
  assert(sensefatos_julgar(v, n, H, 1, 8, 200, &f) == SF_TEMPORADA && f.temporada == 2 && f.episodio == 1);
  // A anterior sem terminar: faltam 2, e e isso que o card diz.
  v[6].visto = v[7].visto = -1;
  assert(sensefatos_julgar(v, n, H, 1, 6, 200, &f) == SF_FALTA && f.faltam == 2 && f.episodio == 7);
  v[6].visto = v[7].visto = 1;
  // Ja comecou a nova; estreia futura; estreia antiga.
  v[8].visto = 1; assert(!sensefatos_julgar(v, n, H, 1, 8, 200, &f));
  n = 0; temp(1, 8, "2025-01-10", 8); temp(2, 6, "2027-01-10", 0); assert(!sensefatos_julgar(v, n, H, 1, 8, 200, &f));
  n = 0; temp(1, 8, "2020-01-10", 8); temp(2, 6, "2021-01-10", 0); assert(!sensefatos_julgar(v, n, H, 1, 8, 200, &f));
  assert(sensefatos_pronto(1, 5) == 1 && sensefatos_ler(1, &f, 1) == 0);   // sem serie nenhuma: resposta vazia, na hora
  puts("sense_fatos: tudo ok");
  return 0;
}
