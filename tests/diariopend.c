// Journal duravel de escritas recusadas: conclusao do player, marcacao
// manual e sono nao podem morrer com o processo nem ressuscitar o que a
// pessoa desfez/removeu. Disco e perfis sao dubles em memoria.
#include "diario.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct { char nome[128]; char *txt; } memArqs[256];
static int nMemArqs;

static const char *memArqVer(const char *n) {
  for (int i = 0; i < nMemArqs; i++) if (!strcmp(memArqs[i].nome, n)) return memArqs[i].txt;
  return NULL;
}
char *dados_ler(const char *n) {
  const char *s = memArqVer(n);
  return s ? strdup(s) : NULL;
}
int dados_gravar(const char *n, const char *c) {
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt);
      memArqs[i].txt = strdup(c ? c : "");
      return 1;
    }
  }
  if (nMemArqs < (int)(sizeof memArqs / sizeof memArqs[0])) {
    snprintf(memArqs[nMemArqs].nome, sizeof memArqs[nMemArqs].nome, "%s", n);
    memArqs[nMemArqs].txt = strdup(c ? c : "");
    nMemArqs++;
  }
  return 1;
}
int dados_apagar(const char *n) {
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt);
      memArqs[i].txt = NULL;
      memArqs[i].nome[0] = 0;
      return 1;
    }
  }
  return 1;
}

int perfis_ativo(void) { return 1; }

extern long long diario_relogio_teste;

// O journal usa o hex completo do dono no nome; em vez de recomputar o
// SHA-256, procuramos o prefixo unico entre os arquivos do duple.
static const char *pendVer(void) {
  for (int i = 0; i < nMemArqs; i++)
    if (!strncmp(memArqs[i].nome, "diario-pend-u", 13) && memArqs[i].txt)
      return memArqs[i].txt;
  return NULL;
}

static void encherDiario(void) {
  static DiarioEntrada cheio[DIARIO_MAX];
  for (int i = 0; i < DIARIO_MAX; i++) {
    memset(&cheio[i], 0, sizeof cheio[i]);
    snprintf(cheio[i].id, sizeof cheio[i].id, "tt55%05d", i);
    cheio[i].tipo = DIARIO_FILME;
    cheio[i].origem = DIARIO_ORIG_PLAYER;
    cheio[i].quando = 1790000000LL + i;
    cheio[i].hora = -1;
  }
  assert(diario_adicionar_lote(1, cheio, DIARIO_MAX) == DIARIO_MAX);
}

static void adicionarUm(const char *id, char origem, long long quando) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = DIARIO_FILME;
  d.origem = origem;
  d.quando = quando;
  d.hora = -1;
  assert(diario_adicionar_lote(1, &d, 1) >= 0);
}

int main(void) {
  DiarioEntrada m, out;
  DiarioEntrada lote[1];

  diario_relogio_teste = 1790100000LL;
  diario_iniciar();
  diario_dono("pend-owner");
  encherDiario();

  // ---------------------------------------------------------------
  // A) Marcacao manual recusada no teto: nao entra enquanto cheio (politica
  // intacta), mas sobrevive ao reinicio e entra quando ha espaco.
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "ttmanual1");
  m.tipo = DIARIO_FILME;
  m.origem = DIARIO_ORIG_MANUAL;
  m.quando = 1790100100LL;
  m.hora = -1;
  m.flags = DIARIO_F_DATA_APROX;
  assert(diario_adicionar(1, &m) == -1);
  assert(pendVer() != NULL && strstr(pendVer(), "ttmanual1") != NULL);

  // Mesmo com passo, teto cheio: nada entra e o journal permanece.
  diario_passo();
  assert(!diario_por_titulo(1, "ttmanual1", NULL, 0));
  assert(diario_n(1) == DIARIO_MAX);
  assert(pendVer() != NULL);

  // Libera uma vaga e "reinicia": a memoria do processo some, os arquivos
  // ficam. Antes do passo a entrada nao existe; depois do replay, entra com
  // os mesmos dados — sem nenhuma nova acao da pessoa.
  assert(diario_apagar(1, "tt5500000", 0, 0, 1790000000LL) == 1);
  diario_esquecer();
  assert(pendVer() != NULL && strstr(pendVer(), "ttmanual1") != NULL);
  assert(!diario_por_titulo(1, "ttmanual1", NULL, 0));
  diario_passo();
  diario_gravar_agora();
  memset(&out, 0, sizeof out);
  assert(diario_por_titulo(1, "ttmanual1", &out, 1) == 1);
  assert(out.quando == 1790100100LL);
  assert(out.origem == DIARIO_ORIG_MANUAL);
  assert((out.flags & DIARIO_F_DATA_APROX) != 0);
  assert(pendVer() == NULL);   // journal consumido

  // ---------------------------------------------------------------
  // B) O que a pessoa removeu nao ressuscita: a pendencia entra por OUTRO
  // caminho (importacao da conta), a pessoa apaga e o replay nao a recria.
  assert(diario_n(1) == DIARIO_MAX);
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "ttmanual2");
  m.tipo = DIARIO_FILME;
  m.origem = DIARIO_ORIG_MANUAL;
  m.quando = 1790100200LL;
  m.hora = -1;
  assert(diario_adicionar(1, &m) == -1);
  assert(pendVer() != NULL && strstr(pendVer(), "ttmanual2") != NULL);

  assert(diario_apagar(1, "tt5500001", 0, 0, 1790000001LL) == 1);
  memset(lote, 0, sizeof lote);
  snprintf(lote[0].id, sizeof lote[0].id, "ttmanual2");
  lote[0].tipo = DIARIO_FILME;
  lote[0].origem = DIARIO_ORIG_CONTA;
  lote[0].quando = 1790100200LL;
  lote[0].hora = -1;
  assert(diario_adicionar_lote(1, lote, 1) >= 0);
  assert(diario_por_titulo(1, "ttmanual2", NULL, 0));
  // A pessoa apaga a entrada ANTES de qualquer replay: a pendencia morre junto.
  assert(diario_apagar(1, "ttmanual2", 0, 0, 1790100200LL) == 1);
  assert(pendVer() == NULL || strstr(pendVer(), "ttmanual2") == NULL);
  diario_esquecer();
  diario_n(1);                 // abre o perfil como no arranque real
  diario_passo();
  diario_gravar_agora();
  assert(!diario_por_titulo(1, "ttmanual2", NULL, 0));

  // ---------------------------------------------------------------
  // C) Negar/limpar o sono cancela a pendencia de sono: sem a protecao, o
  // replay fundiria DORMIU_SUS/dormiuSeg de volta depois da negativa.
  adicionarUm("ttfillx", DIARIO_ORIG_PLAYER, 1790100300LL);   // fecha o teto de novo
  assert(diario_n(1) == DIARIO_MAX);
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "ttsleep1");
  m.tipo = DIARIO_SERIE;
  m.temporada = 1;
  m.episodio = 4;
  m.origem = DIARIO_ORIG_PLAYER;
  m.quando = 1790100400LL;
  m.hora = -1;
  m.flags = DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL;
  m.dormiuSeg = 1234;
  assert(diario_adicionar(1, &m) == -1);
  assert(pendVer() != NULL && strstr(pendVer(), "ttsleep1") != NULL);

  assert(diario_apagar(1, "tt5500002", 0, 0, 1790000002LL) == 1);
  // A vez assistida entra por outro caminho, sem a marca de sono.
  memset(lote, 0, sizeof lote);
  snprintf(lote[0].id, sizeof lote[0].id, "ttsleep1");
  lote[0].tipo = DIARIO_SERIE;
  lote[0].temporada = 1;
  lote[0].episodio = 4;
  lote[0].origem = DIARIO_ORIG_CONTA;
  lote[0].quando = 1790100400LL;
  lote[0].hora = -1;
  assert(diario_adicionar_lote(1, lote, 1) >= 0);
  // "Nao dormi"/limpar sono antes do replay: a pendencia de sono morre.
  assert(diario_definir_flags(1, "ttsleep1", 1, 4, 1790100400LL, 0,
                              DIARIO_F_DORMIU_SUS | DIARIO_F_DORMIU) == 1);
  assert(pendVer() == NULL || strstr(pendVer(), "ttsleep1") == NULL);
  diario_esquecer();
  diario_n(1);
  diario_passo();
  diario_gravar_agora();
  memset(&out, 0, sizeof out);
  assert(diario_por_titulo(1, "ttsleep1", &out, 1) == 1);
  assert(!(out.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)));
  assert(out.dormiuSeg == 0);

  // ---------------------------------------------------------------
  // D) Sem negativa, o sono pendente entrega intacto depois do reinicio.
  assert(diario_n(1) == DIARIO_MAX);
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "ttsleep2");
  m.tipo = DIARIO_SERIE;
  m.temporada = 2;
  m.episodio = 1;
  m.origem = DIARIO_ORIG_PLAYER;
  m.quando = 1790100600LL;
  m.hora = -1;
  m.flags = DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL;
  m.dormiuSeg = 4321;
  assert(diario_adicionar(1, &m) == -1);
  assert(diario_apagar(1, "tt5500003", 0, 0, 1790000003LL) == 1);
  diario_esquecer();
  diario_n(1);
  diario_passo();
  diario_gravar_agora();
  memset(&out, 0, sizeof out);
  assert(diario_por_titulo(1, "ttsleep2", &out, 1) == 1);
  assert((out.flags & DIARIO_F_DORMIU_SUS) != 0);
  assert(out.dormiuSeg == 4321);

  // ---------------------------------------------------------------
  // E) Tombstone remoto da MESMA ocorrencia cancela a pendencia exata:
  // a entrada some e o replay nao a recria.
  assert(diario_n(1) == DIARIO_MAX);
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "ttmanual3");
  m.tipo = DIARIO_FILME;
  m.origem = DIARIO_ORIG_MANUAL;
  m.quando = 1790100800LL;
  m.hora = -1;
  assert(diario_adicionar(1, &m) == -1);
  assert(pendVer() != NULL && strstr(pendVer(), "ttmanual3") != NULL);
  assert(diario_apagar(1, "tt5500005", 0, 0, 1790000005LL) == 1);
  memset(lote, 0, sizeof lote);
  snprintf(lote[0].id, sizeof lote[0].id, "ttmanual3");
  lote[0].tipo = DIARIO_FILME;
  lote[0].origem = DIARIO_ORIG_CONTA;
  lote[0].quando = 1790100800LL;
  lote[0].hora = -1;
  assert(diario_adicionar_lote(1, lote, 1) >= 0);
  assert(diario_por_titulo(1, "ttmanual3", NULL, 0));
  assert(diario_apagar_nuvem(1, "ttmanual3", 0, 0, 1790100800LL,
                             diario_dono_geracao()) == 1);
  assert(!diario_por_titulo(1, "ttmanual3", NULL, 0));
  assert(pendVer() == NULL || strstr(pendVer(), "ttmanual3") == NULL);
  diario_esquecer();
  diario_n(1);
  diario_passo();
  diario_gravar_agora();
  assert(!diario_por_titulo(1, "ttmanual3", NULL, 0));

  // ---------------------------------------------------------------
  // F) Uma vez DISTINTA do mesmo episodio nao morre no cancelamento: a
  // pendencia antiga esta fora da janela de fusao da ocorrencia apagada.
  adicionarUm("ttfillw", DIARIO_ORIG_PLAYER, 1790100850LL);
  assert(diario_n(1) == DIARIO_MAX);
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "ttdist1");
  m.tipo = DIARIO_SERIE;
  m.temporada = 3;
  m.episodio = 2;
  m.origem = DIARIO_ORIG_MANUAL;
  m.quando = 1790100900LL;
  m.hora = -1;
  assert(diario_adicionar(1, &m) == -1);
  assert(pendVer() != NULL && strstr(pendVer(), "ttdist1") != NULL);
  assert(diario_apagar(1, "tt5500006", 0, 0, 1790000006LL) == 1);
  // Rewatch 8 h DEPOIS: fora da janela de 6 h, e outra vez de verdade.
  memset(lote, 0, sizeof lote);
  snprintf(lote[0].id, sizeof lote[0].id, "ttdist1");
  lote[0].tipo = DIARIO_SERIE;
  lote[0].temporada = 3;
  lote[0].episodio = 2;
  lote[0].origem = DIARIO_ORIG_PLAYER;
  lote[0].quando = 1790100900LL + 8 * 3600;
  lote[0].hora = -1;
  assert(diario_adicionar_lote(1, lote, 1) >= 0);
  // A pessoa apaga o rewatch: so ele morre; a pendencia antiga fica.
  assert(diario_apagar(1, "ttdist1", 3, 2, 1790100900LL + 8 * 3600) == 1);
  assert(pendVer() != NULL && strstr(pendVer(), "ttdist1") != NULL);
  diario_esquecer();
  diario_n(1);
  diario_passo();
  diario_gravar_agora();
  memset(&out, 0, sizeof out);
  assert(diario_por_titulo(1, "ttdist1", &out, 1) == 1);
  assert(out.quando == 1790100900LL);

  // ---------------------------------------------------------------
  // G) Sem teto fixo no journal: a pendencia 257+ tambem fica gravada.
  // Cada uma e uma intencao visivelmente recusada; nenhuma se perde.
  assert(diario_n(1) == DIARIO_MAX);
  for (int i = 0; i < 300; i++) {
    memset(&m, 0, sizeof m);
    snprintf(m.id, sizeof m.id, "ttmass%04d", i);
    m.tipo = DIARIO_FILME;
    m.origem = DIARIO_ORIG_MANUAL;
    m.quando = 1790110000LL + i;
    m.hora = -1;
    assert(diario_adicionar(1, &m) == -1);
  }
  {
    const char *j = pendVer();
    int linhas = 0;
    assert(j != NULL);
    for (const char *s = j; (s = strstr(s, "ttmass")) != NULL; s += 6) linhas++;
    assert(linhas == 300);
  }
  // E o replay entrega todas quando ha espaco: prova de que nao houve
  // descarte nem truncamento na regravacao.
  {
    // Libera 300 vagas removendo preenchedores.
    for (int i = 100; i < 400; i++) {
      char fid[24];
      snprintf(fid, sizeof fid, "tt55%05d", i);
      diario_apagar(1, fid, 0, 0, 1790000000LL + i);
    }
    assert(diario_n(1) == DIARIO_MAX - 300);
  }
  diario_esquecer();
  diario_n(1);
  diario_passo();
  diario_gravar_agora();
  assert(diario_n(1) == DIARIO_MAX);
  assert(diario_por_titulo(1, "ttmass0000", NULL, 0));
  assert(diario_por_titulo(1, "ttmass0299", NULL, 0));
  assert(pendVer() == NULL);


  // ---------------------------------------------------------------
  // H) Tombstone remoto com instante DIFERENTE dentro da janela de 6 h
  // nao cancela a pendencia: o contrato do registro de apagados e a
  // identidade exata do instante — outro instante e outra ocorrencia.
  adicionarUm("ttfillx", DIARIO_ORIG_PLAYER, 1790100860LL);
  assert(diario_n(1) == DIARIO_MAX);
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "tttomb1");
  m.tipo = DIARIO_SERIE;
  m.temporada = 1;
  m.episodio = 4;
  m.origem = DIARIO_ORIG_MANUAL;
  m.quando = 1790101000LL;
  m.hora = -1;
  assert(diario_adicionar(1, &m) == -1);
  assert(pendVer() != NULL && strstr(pendVer(), "tttomb1") != NULL);
  assert(diario_apagar(1, "tt5500007", 0, 0, 1790000007LL) == 1);
  // O remoto apaga uma ocorrencia 2 h DEPOIS da pendente: dentro da
  // janela de fusao, mas instante diferente — a pendente local fica.
  assert(diario_apagar_nuvem(1, "tttomb1", 1, 4, 1790101000LL + 2 * 3600,
                             diario_dono_geracao()) == 1);
  assert(pendVer() != NULL && strstr(pendVer(), "tttomb1") != NULL);
  // Ja o instante EXATO cancela: segunda pendencia do mesmo episodio no
  // instante exato do tombstone morre; a primeira continua. Enche de novo
  // para a adicao ser recusada e ir ao journal.
  adicionarUm("ttfilly", DIARIO_ORIG_PLAYER, 1790100870LL);
  assert(diario_n(1) == DIARIO_MAX);
  memset(&m, 0, sizeof m);
  snprintf(m.id, sizeof m.id, "tttomb2");
  m.tipo = DIARIO_SERIE;
  m.temporada = 1;
  m.episodio = 5;
  m.origem = DIARIO_ORIG_MANUAL;
  m.quando = 1790101100LL;
  m.hora = -1;
  assert(diario_adicionar(1, &m) == -1);
  assert(diario_apagar_nuvem(1, "tttomb2", 1, 5, 1790101100LL,
                             diario_dono_geracao()) == 1);
  assert(pendVer() == NULL || strstr(pendVer(), "tttomb2") == NULL);
  assert(pendVer() != NULL && strstr(pendVer(), "tttomb1") != NULL);
  assert(diario_apagar(1, "tt5500008", 0, 0, 1790000008LL) == 1);
  diario_esquecer();
  diario_n(1);
  diario_passo();
  diario_gravar_agora();
  memset(&out, 0, sizeof out);
  assert(diario_por_titulo(1, "tttomb1", &out, 1) == 1);
  assert(out.quando == 1790101000LL);
  assert(!diario_por_titulo(1, "tttomb2", NULL, 0));

  printf("diariopend: ok\n");
  return 0;
}
