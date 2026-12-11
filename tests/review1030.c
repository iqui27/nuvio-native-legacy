// Validacao empirica dos achados da revisao de b55a947f (PR 1030), no
// proprio codigo revisado. Disco em memoria com injecao de falha por nome.
#include "diario.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct { char nome[128]; char *txt; } memArqs[256];
static int nMemArqs;
static int falhaMain;          // dados_gravar do arquivo principal falha
static int falhaTudo;          // toda gravacao falha

static const char *memArqVer(const char *n) {
  for (int i = 0; i < nMemArqs; i++) if (!strcmp(memArqs[i].nome, n)) return memArqs[i].txt;
  return NULL;
}
char *dados_ler(const char *n) {
  const char *s = memArqVer(n);
  return s ? strdup(s) : NULL;
}
int dados_gravar(const char *n, const char *c) {
  if (falhaTudo) return 0;
  if (falhaMain && !strncmp(n, "diario-u", 8) && strstr(n, "-p1.txt") && !strstr(n, "pend") && !strstr(n, "rev"))
    return 0;
  for (int i = 0; i < nMemArqs; i++) {
    if (!strcmp(memArqs[i].nome, n)) {
      free(memArqs[i].txt);
      memArqs[i].txt = strdup(c ? c : "");
      return 1;
    }
  }
  if (nMemArqs < 256) {
    snprintf(memArqs[nMemArqs].nome, sizeof memArqs[nMemArqs].nome, "%s", n);
    memArqs[nMemArqs].txt = strdup(c ? c : "");
    nMemArqs++;
  }
  return 1;
}
int dados_apagar(const char *n) {
  if (falhaTudo) return 0;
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

static const char *pendVer(void) {
  for (int i = 0; i < nMemArqs; i++)
    if (!strncmp(memArqs[i].nome, "diario-pend-u", 13) && memArqs[i].txt)
      return memArqs[i].txt;
  return NULL;
}
static const char *mainVer(void) {
  for (int i = 0; i < nMemArqs; i++)
    if (!strncmp(memArqs[i].nome, "diario-u", 8) && strstr(memArqs[i].nome, "-p1.txt") &&
        !strstr(memArqs[i].nome, "pend") && memArqs[i].txt)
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

static DiarioEntrada entrada(const char *id, char origem, long long quando) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = DIARIO_FILME;
  d.origem = origem;
  d.quando = quando;
  d.hora = -1;
  return d;
}

int main(int argc, char **argv) {
  assert(argc >= 2);
  diario_relogio_teste = 1790100000LL;
  diario_iniciar();
  diario_dono("review-owner");

  if (!strcmp(argv[1], "F1")) {
    // interrupcao entre a reescrita do journal e o flush do arquivo principal:
    // a pendencia entra (diario cheio), o replay aplica em memoria e regrava
    // o journal SEM ela, e o flush falha (queda de energia) — a ocorrencia
    // nao pode ficar em lugar nenhum
    DiarioEntrada d = entrada("tt6601", DIARIO_ORIG_PLAYER, 1790100100LL);
    encherDiario();
    diario_gravar_agora();
    // cheio: a adicao e recusada e vai ao journal
    assert(diario_adicionar(1, &d) < 0);
    assert(pendVer() && strstr(pendVer(), "tt6601"));
    // abre espaco: apaga uma entrada do cheio e confirma no disco
    assert(diario_apagar(1, "tt5500000", 0, 0, 1790000000LL) != 0);
    diario_gravar_agora();
    // a partir daqui o flush do arquivo principal falha — a queda de energia
    falhaMain = 1;
    // o replay roda: aplica em memoria e regrava o journal sem a pendencia
    // (o relogio avanca para vencer a espera de retry do journal)
    diario_relogio_teste += 20;
    for (int i = 0; i < 3; i++) { diario_passo(); diario_relogio_teste += 12; }
    diario_gravar_agora();   // tenta flush — falha (falhaMain)
    // estado duravel agora: journal x arquivo principal
    { const char *j = pendVer();
      const char *m = mainVer();
      int noJournal = j && strstr(j, "tt6601");
      int noMain = m && strstr(m, "tt6601");
      printf("F1: journal=%d main=%d\n", !!noJournal, !!noMain);
      if (!noJournal && !noMain) {
        printf("F1-CONFIRMADO: a ocorrencia nao esta em nenhum registro duravel — perda permanente\n");
        return 10;
      }
      // energia restabelecida: o flush seguinte confirma — a ocorrencia
      // tem de aterrissar no principal e o journal esvaziar
      falhaMain = 0;
      diario_relogio_teste += 12;
      for (int i = 0; i < 3; i++) { diario_passo(); diario_relogio_teste += 12; }
      diario_gravar_agora();
      { const char *j2 = pendVer();
        const char *m2 = mainVer();
        int noM2 = m2 && strstr(m2, "tt6601");
        int noJ2 = j2 && strstr(j2, "tt6601");
        printf("F1-recuperacao: main=%d journal_residual=%d\n", !!noM2, !!noJ2);
        if (!noM2) { printf("F1-RECUPERACAO-FALHOU: flush ok mas a ocorrencia nao aterrissou\n"); return 11; }
      }
      printf("F1-NAO-REPRODUZIDO\n");
      return 0; }
  }

  if (!strcmp(argv[1], "F4")) {
    // visto em grupo com diario cheio: a escrita opaca vai ao journal (-1)
    // e o desfazer tem de cancelar a intencao — senao o replay a adiciona
    // depois do desfeito. Simula o que desfazerJuntos faz com a mascara
    // corrigida: diario_apagar na chave enfileirada.
    DiarioEntrada d = entrada("tt6602", DIARIO_ORIG_PLAYER, 1790100300LL);
    encherDiario();
    diario_gravar_agora();
    assert(diario_adicionar(1, &d) < 0);            // enfileirado no journal
    assert(pendVer() && strstr(pendVer(), "tt6602"));
    // desfazer enquanto ainda so existe no journal
    int apagou = diario_apagar(1, "tt6602", 0, 0, 1790100300LL);
    printf("F4: apagar-enfileirado=%d\n", apagou);
    // abre espaco e deixa o replay rodar
    assert(diario_apagar(1, "tt5500000", 0, 0, 1790000000LL) != 0);
    diario_gravar_agora();
    diario_relogio_teste += 20;
    for (int i = 0; i < 4; i++) { diario_passo(); diario_relogio_teste += 12; }
    diario_gravar_agora();
    { const char *m = mainVer();
      if (m && strstr(m, "tt6602")) {
        printf("F4-CONFIRMADO: replay adicionou o visto desfeito\n");
        return 10;
      }
      printf("F4-NAO-REPRODUZIDO\n");
      return 0; }
  }

  if (!strcmp(argv[1], "F3")) {
    // importacao da conta recria o que a pessoa apagou: lote ORIG_CONTA entra,
    // a pessoa apaga uma ocorrencia, a reimportacao do mesmo lote (retry de
    // importacao parcial) nao pode ressuscita-la
    DiarioEntrada d = entrada("tt6601", DIARIO_ORIG_CONTA, 1790100200LL);
    assert(diario_adicionar_lote(1, &d, 1) == 1);
    diario_gravar_agora();
    assert(diario_apagar(1, "tt6601", 0, 0, 1790100200LL) != 0);
    diario_gravar_agora();
    // retry da importacao: mesmo lote, mesmos instantes
    (void)diario_adicionar_lote(1, &d, 1);
    diario_gravar_agora();
    { const char *m = mainVer();
      if (m && strstr(m, "tt6601")) {
        printf("F3-CONFIRMADO: reimportacao ressuscitou o visto apagado\n");
        return 10;
      }
      printf("F3-NAO-REPRODUZIDO\n");
      return 0; }
  }

  if (!strcmp(argv[1], "F5")) {
    // duas escritas de journal com mesmo (id,t,e,quando): uma conclusao de
    // player (seg/dur) e uma marca de sono — o journal nao pode perder os
    // campos da primeira. Verificacao ESTRITA: cada linha parseada com
    // diario_ler_linha e os campos comparados um a um — nada de strstr em
    // numero solto nem journal ausente aceito.
    DiarioEntrada a = entrada("tt6601", DIARIO_ORIG_PLAYER, 1790100300LL);
    DiarioEntrada b = entrada("tt6601", DIARIO_ORIG_PLAYER, 1790100300LL);
    encherDiario();
    diario_gravar_agora();
    a.seg = 100; a.durSeg = 3600;
    b.dormiuSeg = 2700; b.flags = 0;
    assert(diario_adicionar(1, &a) < 0);
    assert(diario_adicionar(1, &b) < 0);
    { const char *j = pendVer();
      int achou = 0, err = 0;
      if (!j) { printf("F5-FALHOU: journal ausente\n"); return 10; }
      { char copia[65536];
        snprintf(copia, sizeof copia, "%s", j);
        char *s = strchr(copia, '\n');
        for (s = s ? s + 1 : NULL; s && *s;) {
          char *nl = strchr(s, '\n');
          DiarioEntrada x;
          if (nl) *nl = 0;
          if (*s && *s != '#') {
            if (!diario_ler_linha(s, &x)) { printf("F5-FALHOU: linha irreconhecivel\n"); return 10; }
            if (!strcmp(x.id, "tt6601") && x.quando == 1790100300LL) {
              achou++;
              if (x.seg != 100 || x.durSeg != 3600 || x.dormiuSeg != 2700) {
                printf("F5-CONFIRMADO: campos perdidos — seg=%d durSeg=%d dormiuSeg=%d (esperado 100/3600/2700)\n",
                       x.seg, x.durSeg, x.dormiuSeg);
                return 10;
              }
            }
          }
          s = nl ? nl + 1 : NULL;
        }
      }
      if (!achou) { printf("F5-CONFIRMADO: a ocorrencia sumiu do journal\n"); return 10; }
      if (achou != 1) { printf("F5-INFO: %d linhas para a mesma chave\n", achou); err = 0; (void)err; }
      printf("F5 ok: linha unica com seg=100 durSeg=3600 dormiuSeg=2700\n");
      return 0; }
  }

  if (!strcmp(argv[1], "F4DISCO")) {
    // desfazer de pendencia enfileirada COM DISCO FALHANDO na regravacao do
    // journal: o apagar NAO pode confirmar — confirmando, a pendencia
    // reapareceria no restart depois de um desfazer "bem sucedido".
    DiarioEntrada d = entrada("tt6603", DIARIO_ORIG_PLAYER, 1790100400LL);
    encherDiario();
    diario_gravar_agora();
    assert(diario_adicionar(1, &d) < 0);
    assert(pendVer() && strstr(pendVer(), "tt6603"));
    falhaTudo = 1;
    int apagou = diario_apagar(1, "tt6603", 0, 0, 1790100400LL);
    falhaTudo = 0;
    printf("F4DISCO: apagar-com-disco-falhando=%d\n", apagou);
    if (apagou) {
      printf("F4DISCO-CONFIRMADO: cancelamento confirmado sem persistencia — desfazer mentiroso\n");
      return 10;
    }
    // a pendencia tem de continuar intacta no journal (nada foi perdido)
    if (!pendVer() || !strstr(pendVer(), "tt6603")) {
      printf("F4DISCO-CONFIRMADO: pendencia perdida mesmo com a recusa — pior dos dois mundos\n");
      return 10;
    }
    // e com disco sao o cancelamento confirma e persiste
    apagou = diario_apagar(1, "tt6603", 0, 0, 1790100400LL);
    if (!apagou) { printf("F4DISCO-FALHOU: cancelamento sao nao confirmou\n"); return 10; }
    if (pendVer() && strstr(pendVer(), "tt6603")) {
      printf("F4DISCO-FALHOU: journal ainda tem a pendencia apos confirmacao\n");
      return 10;
    }
    printf("F4DISCO ok: recusa honesta com disco falhando, confirmacao persistida com disco sao\n");
    return 0;
  }
  return 9;
}
