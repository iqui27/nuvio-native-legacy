// PERFIL E STATS DO DIARIO: o snapshot sem Trakt. Sem SDL de verdade (so os
// tipos), sem rede, sem disco (dubles).
#include "diarioperfil.h"
#include "diario.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

int perfis_ativo(void) { return 1; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
int dados_apagar(const char *n) { (void)n; return 1; }
const char *i18n(const char *s) { return s; }

static long long em(int a, int m, int d, int h) {
  struct tm t; memset(&t, 0, sizeof t);
  t.tm_year = a - 1900; t.tm_mon = m - 1; t.tm_mday = d; t.tm_hour = h; t.tm_isdst = -1;
  return (long long)mktime(&t);
}
static void por(const char *id, char tipo, long long q, int seg, int dur,
                char orig, unsigned fl, unsigned comPerfis, uint32_t cor,
                int dormiuSeg) {
  DiarioEntrada e; memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "%s", id); e.tipo = tipo;
  e.quando = q; e.seg = seg; e.durSeg = dur;
  e.origem = orig; e.hora = -1; e.flags = (unsigned short)fl;
  e.comPerfis = (unsigned char)comPerfis; e.cor = cor;
  e.dormiuSeg = dormiuSeg;
  assert(diario_adicionar(1, &e) == 1);
}

int main(void) {
  PerfilDados d;
  PerfilSobre s;
  PerfilDiaAtivo dias[31];
  long long agora = em(2026, 10, 6, 21);
  assert(!diario_perfil_dados(1, &d, agora));          // vazio: a tela fica como estava
  assert(!diario_perfil_sobre(1, &s, agora));
  assert(diario_perfil_dias_ativos(1, 2026, 10, dias, 31) == 0);

  diario_nome_definir("tt0001", "Duna", 2021, "https://img/duna.jpg");
  diario_nome_definir("tt0900", "Ruptura", 2022, "");
  diario_nome_definir("tt0002", "Blade Runner", 1982, "");
  diario_nome_definir("tt0005", "Chegada", 2016, "");

  por("tt0001",     DIARIO_FILME, em(2026, 10, 6, 20), 9000, 9300, 'p', 0, 0, 0xD4AF37u, 0); // hoje, 150 min
  por("tt0900:1:1", DIARIO_SERIE, em(2026, 10, 5, 22), 3000, 3100, 'p', DIARIO_F_JUNTOS, (1u<<0)|(1u<<1), 0x336699u, 0); // ontem, 50 min, juntos com perfil 2
  // Nota: entrada separada com comPerfis sem DIARIO_F_JUNTOS NAO entra em parceiros
  por("tt0900:1:2", DIARIO_SERIE, em(2026, 10, 4, 22), 0, 0, 'c', DIARIO_F_DATA_APROX, (1u<<2), 0, 0); // conta: sem minutos, aprox
  por("tt0900:1:3", DIARIO_SERIE, em(2026, 10, 4, 23), 0, 3200, 'p', 0, 0, 0, 0);       // player sem seg: usa duracao
  por("tt0002",     DIARIO_FILME, em(2026, 9, 30, 21), 6000, 6000, 'p', 0, 0, 0x112233u, 0); // mes passado
  por("tt0003",     DIARIO_FILME, em(2026, 10, 2, 21), 600, 7000, 'p', DIARIO_F_PARCIAL, 0, 0, 0);   // parcial: fora
  por("tt0004",     DIARIO_FILME, em(2025, 12, 31, 21), 6000, 6000, 'p', 0, 0, 0, 0);  // ano passado

  assert(diario_perfil_dados(1, &d, agora));
  assert(!strcmp(d.periodo, "Outubro 2026"));
  assert(d.ano == 2026 && d.mes == 10 && !d.destaquesRecentes && d.temDataAprox == 1);
  assert(d.filmes == 1 && d.episodios == 3 && d.plays == 4);
  assert(d.minutos == 150 + 50 + 53);
  // dia 4 tem 1 confirmada (1:3) e 1 data aprox (1:2) -> atividade[3] == 1 (NUNCA 2!)
  assert(d.nDias == 31 && d.atividade[5] == 1 && d.atividade[4] == 1 && d.atividade[3] == 1);
  assert(d.diasAtivosMes == 3);
  assert(d.streakAtual == 3 && d.streakCompleto == 1);   // 6, 5 e 4; dia 3 vazio
  assert(d.diasAtivosAno == 4 && d.anoCompleto == 1);    // 30/09 conta; parcial nao
  assert(d.nDestaques == 2);
  assert(!strcmp(d.destaques[0].titulo, "Ruptura") && d.destaques[0].plays == 3);
  assert(!strcmp(d.destaques[0].detalhe, "T1E1"));
  assert(strstr(d.destaques[0].poster, "metahub.space/poster/medium/tt0900"));
  assert(!strcmp(d.destaques[1].titulo, "Duna") && !strcmp(d.destaques[1].poster, "https://img/duna.jpg"));
  assert(d.aviso[0] && !d.parcial);

  // Sem nome conhecido e sem imdb: nao vira destaque com id cru.
  por("kitsu:1", DIARIO_SERIE, em(2026, 10, 6, 10), 600, 600, 'p', 0, 0, 0, 0);
  por("kitsu:1", DIARIO_SERIE, em(2026, 10, 6, 20) + 30000, 600, 600, 'p', 0, 0, 0, 0);
  assert(diario_perfil_dados(1, &d, agora) && d.nDestaques == 2);

  // Serie inteira (T0E0) NUNCA conta como filme, nem dia só DATA_APROX conta em atividade[].
  int filmesAntes = d.filmes, epAntes = d.episodios, ativosAntes = d.diasAtivosMes;
  por("tt0900", DIARIO_SERIE, em(2026, 10, 10, 12), 0, 0, 'c', DIARIO_F_DATA_APROX, 0, 0, 0);
  assert(diario_perfil_dados(1, &d, agora));
  assert(d.filmes == filmesAntes && d.episodios == epAntes);
  assert(d.atividade[9] == 0 && d.diasAtivosMes == ativosAntes && d.temDataAprox == 1);

  // Mes passado via diario_perfil_dados_mes
  assert(diario_perfil_dados_mes(1, 2026, 9, &d, agora));
  assert(d.ano == 2026 && d.mes == 9 && d.diaHoje == 0);
  assert(d.plays == 1 && d.filmes == 1 && d.episodios == 0 && d.diasAtivosMes == 1);
  assert(!d.destaquesRecentes && !d.temDataAprox && d.atividade[29] == 1);

  // Mes vazio com fallback honesto de recentes antes do mes
  por("tt0005", DIARIO_FILME, em(2026, 10, 28, 20), 6600, 6960, 'p', 0, 0, 0xABCDEFu, 0);
  {
    long long nov = em(2026, 11, 3, 19);
    assert(diario_perfil_dados_mes(1, 2026, 11, &d, nov));
    assert(d.plays == 0 && d.destaquesRecentes == 1 && d.nDestaques >= 2);
    assert(!strcmp(d.destaques[0].titulo, "Chegada"));
    assert(!strcmp(d.destaques[0].detalhe, "28 out · Filme"));
  }

  // Folha Dias ativos exclui DATA_APROX (dia 10) e PARCIAL (dia 2)
  {
    int nDias = diario_perfil_dias_ativos(1, 2026, 10, dias, 31);
    assert(nDias == 5); // dias 28, 7 (kitsu+30000), 6, 5, 4
    assert(dias[0].dia == 28 && dias[0].mes == 10 && dias[0].nTitulos == 1);
    assert(!strcmp(dias[0].resumo, "Chegada"));
    assert(dias[1].dia == 7);
    assert(dias[2].dia == 6);
    assert(dias[4].dia == 4 && !strcmp(dias[4].resumo, "Ruptura"));
  }

  // Pegou no sono confirmado (mesmo com DIARIO_F_PARCIAL junto!) + Sobre voce
  por("tt0900:1:4", DIARIO_SERIE, em(2026, 10, 15, 23), 1800, 3600,
      'p', DIARIO_F_DORMIU | DIARIO_F_PARCIAL, 0, 0, 1800);
  // Garante que sono nao vira play contabilizado
  assert(diario_perfil_dados(1, &d, agora));
  assert(d.atividade[14] == 0);

  assert(diario_perfil_sobre(1, &s, agora));
  assert(s.ano == 2026 && s.mes == 10);
  assert(s.picoDia >= 0 && s.picoHora >= 0 && s.picoSessoes >= 1);
  assert(s.nCores == 4); // 0x112233, 0x336699, 0xD4AF37, 0xABCDEF
  assert(s.cores[0].cor == 0x112233u && s.cores[3].cor == 0xABCDEFu);
  assert(s.nParceiros == 1 && s.parceiros[0].perfil == 2 && s.parceiros[0].sessoes == 1);
  assert(s.sonosMes == 1 && s.nSonos == 1);
  assert(!strcmp(s.sonos[0].id, "tt0900") && s.sonos[0].t == 1 && s.sonos[0].e == 4);
  assert(s.sonos[0].dormiuSeg == 1800 && s.sonos[0].durSeg == 3600);

  // P0-1: previas do mes com filmes, series, exclusao parcial e dedup (em Julho isolado)
  {
    char prev[3][NV_ARTE_URL_MAX];
    int totPrev = -1;
    por("tt0778",     DIARIO_FILME, em(2026, 7, 29, 20), 5000, 5000, 'p', DIARIO_F_PARCIAL, 0, 0, 0);
    por("tt0777:1:1", DIARIO_SERIE, em(2026, 7, 27, 21), 1400, 1400, 'p', 0, 0, 0, 0);
    por("tt0776",     DIARIO_FILME, em(2026, 7, 25, 20), 6000, 6000, 'p', 0, 0, 0, 0);
    por("tt0775",     DIARIO_FILME, em(2026, 7, 22, 20), 6000, 6000, 'p', 0, 0, 0, 0);
    por("tt0775",     DIARIO_FILME, em(2026, 7, 20, 20), 6000, 6000, 'p', 0, 0, 0, 0);
    diario_nome_definir("tt0777", "Serie Teste", 2024, "https://img/serie.jpg");
    diario_nome_definir("tt0776", "Filme Um",    2024, "https://img/filme1.jpg");
    diario_nome_definir("tt0775", "Filme Dois",  2024, "https://img/filme2.jpg");
    int np = diario_perfil_previas_mes(1, 2026, 7, prev, 3, &totPrev);
    assert(np == 3 && totPrev == 4);
    assert(!strcmp(prev[0], "https://img/serie.jpg"));
    assert(!strcmp(prev[1], "https://img/filme1.jpg"));
    assert(!strcmp(prev[2], "https://img/filme2.jpg"));
    assert(diario_perfil_previas_mes(1, 2026, 8, prev, 3, &totPrev) == 0 && totPrev == 0);
  }

  printf("diarioperfil: ok\n");
  return 0;
}
