// ORDEM DA BUSCA com o que o TMDB sabe (spotpessoa.h, spottitulo_*). Os numeros
// sao de respostas reais de 24/12/2026.
#include "spotpessoa.h"
#include "buscanorm.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { const char *titulo, *tipo, *ano; int nota; } It;
typedef struct { const char *nome, *orig; int serie, ano, votos; float pop; } Tm;
static int falhas;
static void check(int ok, const char *m) { printf("%s %s\n", ok ? "PASS" : "FAIL", m); falhas += !ok; }
static void ordem(const char *termo, const It *it, int n, const Tm *tm, int nt, int *saida, int *pont) {
  char json[2][8192], alvo[200];
  SpotTitulo t[SPT_MAX];
  int s, i, j, k = 0;
  for (s = 0; s < 2; s++) {
    size_t z = (size_t)snprintf(json[s], sizeof json[s], "{\"results\":[");
    int p = 0;
    for (i = 0; i < nt; i++) if (tm[i].serie == s)
      z += (size_t)snprintf(json[s] + z, sizeof json[s] - z,
        "%s{\"id\":%d,\"%s\":\"%s\",\"%s\":\"%s\",\"%s\":\"%d-01-01\",\"vote_count\":%d,\"popularity\":%.1f,\"poster_path\":\"/p.jpg\"}",
        p++ ? "," : "", 100 + i, s ? "name" : "title", tm[i].nome, s ? "original_name" : "original_title", tm[i].orig,
        s ? "first_air_date" : "release_date", tm[i].ano, tm[i].votos, tm[i].pop);
    snprintf(json[s] + z, sizeof json[s] - z, "]}");
    k += spottitulo_extrair(json[s], s, t + k, SPT_MAX / 2);
  }
  busca_normalizar(termo, alvo, sizeof alvo);
  for (i = 0; i < n; i++) {
    static CatItem ci; memset(&ci, 0, sizeof ci);
    snprintf(ci.titulo, sizeof ci.titulo, "%s", it[i].titulo); snprintf(ci.tipo, sizeof ci.tipo, "%s", it[i].tipo);
    snprintf(ci.meta, sizeof ci.meta, "%s", it[i].ano); ci.nota = it[i].nota; snprintf(ci.poster, sizeof ci.poster, "x");
    int c = spottitulo_casa(t, k, &ci);
    pont[i] = spottitulo_placar(alvo, &ci, c >= 0 ? &t[c] : NULL, 0); saida[i] = i;
  }
  for (i = 0; i < n; i++) for (j = i + 1; j < n; j++)
    if (pont[saida[j]] > pont[saida[i]]) { int x = saida[i]; saida[i] = saida[j]; saida[j] = x; }
  printf("%s:", termo); for (i = 0; i < n; i++) printf(" [%s %s %d]", it[saida[i]].titulo, it[saida[i]].ano, pont[saida[i]]); puts("");
}
#define N(v) (int)(sizeof v / sizeof *v)
int main(void) {
  int o[16], p[16];
  { It it[] = { {"Silo","movie","2019",0}, {"Bringing Up Baby","movie","1938",78}, {"Cradle 2 the Grave","movie","2003",58}, {"Silo","movie","2015",89},
                {"Silo","movie","2021",60}, {"Silo","series","2023",81}, {"Silo Entertainment","series","2013",0} };
    Tm t[] = { {"Silo","Silo",1,2023,3018,66.4f}, {"Silo","Silo",0,2021,10,1.9f}, {"Silo","Silo",0,2015,3,2.0f}, {"Silo","Silo",1,2017,0,.4f} };
    ordem("silo", it, N(it), t, N(t), o, p);
    check(o[0] == 5, "silo: a serie de 2023 em primeiro");
    check(o[N(it)-1] == 1 || o[N(it)-1] == 2, "silo: o que nao tem o nome vai para o fim"); }
  { It it[] = { {"Dune","movie","1984",63}, {"Planet Dune","movie","2021",21}, {"Dune: Part Three","movie","2026",0}, {"Dune: Part Two","movie","2024",85}, {"Dune","movie","2021",80} };
    Tm t[] = { {"Dune","Dune",0,2021,16436,116.7f}, {"Dune: Part Three","Dune: Part Three",0,2026,709,372}, {"Dune: Part Two","Dune: Part Two",0,2024,9433,127.5f}, {"Dune","Dune",0,1984,3692,24.7f} };
    ordem("dune", it, N(it), t, N(t), o, p);
    check(o[0] == 4 && o[N(it)-1] == 1, "dune: 2021 em primeiro, Planet Dune no fim"); }
  { It it[] = { {"Batman & Robin","movie","1997",38}, {"The Batman","movie","2022",78}, {"Batman","movie","1989",75}, {"Batman Begins","movie","2005",82}, {"Batman","series","1966",75} };
    Tm t[] = { {"Batman","Batman",1,1966,636,40.5f}, {"The Batman","The Batman",0,2022,13146,35.8f}, {"Batman","Batman",0,1989,9051,13.8f}, {"Batman Begins","Batman Begins",0,2005,23769,22.6f}, {"Batman & Robin","Batman & Robin",0,1997,5000,10} };
    ordem("batman", it, N(it), t, N(t), o, p);
    check((o[0] == 2 || o[0] == 1) && o[N(it)-1] == 0, "batman: 1989 e 2022 na frente"); }
  { It it[] = { {"The Office","series","2001",85}, {"The Office Wife","movie","1930",60}, {"The Office","series","2005",90}, {"The Office","series","2024",0} };
    Tm t[] = { {"The Office","The Office",1,2005,5852,128.8f}, {"The Office","The Office",1,2001,1043,9.2f}, {"The Office","The Office",1,2024,46,3.2f} };
    ordem("the office", it, N(it), t, N(t), o, p);
    check(o[0] == 2 && o[1] == 0, "the office: 2005, depois 2001"); }
  { It it[] = { {"Cidade de Deus","movie","2023",0}, {"City of God","movie","2002",86} };
    Tm t[] = { {"City of God","Cidade de Deus",0,2002,8770,14.4f} };
    ordem("cidade de deus", it, N(it), t, N(t), o, p);
    check(o[0] == 1, "cidade de deus: acha pelo titulo original"); }
  { It it[] = { {"Silo","movie","",0} }; Tm t[] = { {"Silo","Silo",0,2021,10,1.9f}, {"Silo","Silo",0,2015,3,2} };
    SpotTitulo v[2] = {{0}}; CatItem ci = {0}; (void)it; (void)t;
    strcpy(v[0].nomeN, "silo"); strcpy(v[1].nomeN, "silo"); v[0].ano = 2021; v[1].ano = 2015; v[0].tmdb = 1; v[1].tmdb = 2;
    strcpy(ci.titulo, "Silo"); strcpy(ci.tipo, "movie");
    check(spottitulo_casa(v, 2, &ci) < 0, "sem ano e com homonimos: nao arrisca a arte de outro");
    v[1].votos = 3018;
    check(spottitulo_casa(v, 2, &ci) == 1, "sem ano, mas um domina (3018 votos contra 0): casa com ele");
    v[0].votos = 400;
    check(spottitulo_casa(v, 2, &ci) < 0, "sem ano e dois conhecidos: nao arrisca");
    check(spottitulo_casa(v, 1, &ci) == 0, "sem ano e unico: casa"); }
  return falhas != 0;
}
