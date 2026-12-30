// CONFERIR VARIAS FONTES AO MESMO TEMPO (2.0.2): a fonte escolhida e sempre a
// primeira que serve NA ORDEM DA FILA, mesmo que uma pior responda antes. Sem
// rede: o verificador falso dorme o que a cena manda.
//
//   bash tests/fonteparalela.sh
#include "fonteparalela.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static int falhas;
#define CONFERE(c, ...) do { if (!(c)) { falhas++; printf("FALHOU %s:%d: ", __FILE__, __LINE__); \
  printf(__VA_ARGS__); printf("\n"); } } while (0)

#define N 8
typedef struct {
  int boa[N], ms[N];
  int tocou[N], falhou[N];
  pthread_mutex_t m;
} Cena;
static int verificar(int i, void *u) {
  Cena *c = u;
  usleep((useconds_t)c->ms[i] * 1000);
  pthread_mutex_lock(&c->m); c->tocou[i]++; pthread_mutex_unlock(&c->m);
  return c->boa[i];
}
static void falhou(int i, void *u) { Cena *c = u; pthread_mutex_lock(&c->m); c->falhou[i]++; pthread_mutex_unlock(&c->m); }
static void cena(Cena *c) { memset(c, 0, sizeof *c); pthread_mutex_init(&c->m, NULL); }
static long agora(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec * 1000L + t.tv_nsec / 1000000L; }

static int pronta(int i, void *u) { return ((const int *)u)[i]; }

// 8. `u` no heap, solto pelo ULTIMO fio (fonteparalela_soltando).
static int soltos;
static void soltarCena(void *u) {
  Cena *c = u;
  pthread_mutex_lock(&c->m); soltos++; pthread_mutex_unlock(&c->m);
  pthread_mutex_destroy(&c->m);
  free(c);
}

// PRIORIDADE VIVA: permutacao controlada pelo teste; "viva" de verdade —
// o scan pergunta a cada rodada, e a resposta pode mudar no meio da corrida.
typedef struct { const int *ord; _Atomic int chave; int pin; } PrioT;
static void *liga(void *a) { usleep(20000); ((PrioT *)a)->chave = 1; return NULL; }
static void *corta(void *a) { usleep(20000); ((PrioT *)a)->chave = 0; return NULL; }
static const int *prioFixa(void *u, int k, int *pinPos) {
  PrioT *pt = u; (void)k;
  if (pinPos) *pinPos = pt->pin;
  return pt->ord;
}
// Reordena so depois que as duas verificacoes ja comecaram — como a resposta
// do worker que chega com a corrida em andamento.
static const int *prioTardia(void *u, int k, int *pinPos) {
  PrioT *pt = u; (void)k;
  if (pinPos) *pinPos = pt->pin;
  return pt->chave ? pt->ord : NULL;
}
static int invertida[4] = { 1, 0, 2, 3 };

int main(void) {
  int fila[8] = { 0, 1, 2, 3, 4, 5, 6, 7 }, tocadas, r;
  long t0;
  Cena c;

  // 1. A pior responde primeiro, mas a melhor tambem serve: ganha a melhor.
  cena(&c); c.boa[0] = 1; c.ms[0] = 80; c.boa[1] = 1; c.ms[1] = 5; c.boa[2] = 1; c.ms[2] = 5;
  r = fonteparalela(fila, 8, 3, verificar, falhou, &c, &tocadas, 0);
  CONFERE(r == 0, "a primeira da fila que serve ganha, mesmo lenta (r=%d)", r);
  CONFERE(tocadas == 3, "so as 3 primeiras comecam (%d)", tocadas);
  usleep(150000);
  CONFERE(c.tocou[3] == 0 && c.tocou[4] == 0, "nenhuma alem das 3 e conferida");

  // 2. A primeira morre rapido, a segunda serve: devolve sem esperar a terceira lenta.
  FonteParalelaFoto foto = {~0u, ~0u};
  cena(&c); c.boa[0] = 0; c.ms[0] = 5; c.boa[1] = 1; c.ms[1] = 20; c.boa[2] = 1; c.ms[2] = 600;
  t0 = agora();
  r = fonteparalela_soltando_prio_foto(fila, 8, 3, verificar, falhou, &c, &tocadas, 0, NULL, NULL, NULL, &foto);
  CONFERE(r == 1, "segue para a segunda (r=%d)", r);
  CONFERE(agora() - t0 < 400, "nao espera a terceira (%ld ms)", agora() - t0);
  usleep(50000);
  CONFERE(c.falhou[0] == 1 && c.falhou[1] == 0, "so a reprovada vai para falhou");
  usleep(700000);   // a terceira termina sozinha, sem tocar em memoria liberada
  CONFERE(foto.falharam == 1u && foto.servem == 2u, "a terceira tardia nao entra na foto");

  // 3. Nenhuma das 3 serve: -1, e todas foram para falhou.
  cena(&c); c.ms[0] = 5; c.ms[1] = 10; c.ms[2] = 15;
  r = fonteparalela_soltando_prio_foto(fila, 8, 3, verificar, falhou, &c, &tocadas, 0, NULL, NULL, NULL, &foto);
  CONFERE(r == -1, "nenhuma serve (r=%d)", r);
  CONFERE(!foto.falharam && !foto.servem, "sem vencedor nao ha desempate");
  usleep(50000);
  CONFERE(c.falhou[0] == 1 && c.falhou[1] == 1 && c.falhou[2] == 1, "as tres reprovadas");

  // 4. Fila de 2: so 2 fios. Fila de 1: uma.
  cena(&c); c.boa[0] = 0; c.boa[1] = 1;
  r = fonteparalela(fila, 2, 3, verificar, falhou, &c, &tocadas, 0);
  CONFERE(r == 1 && tocadas == 2, "k limitado a n (r=%d tocadas=%d)", r, tocadas);
  cena(&c); c.boa[0] = 1;
  r = fonteparalela(fila, 1, 3, verificar, falhou, &c, &tocadas, 0);
  CONFERE(r == 0 && tocadas == 1, "uma so");
  CONFERE(fonteparalela(fila, 0, 3, verificar, falhou, &c, &tocadas, 0) == -1 && tocadas == 0, "fila vazia");

  // 5. Fila que nao comeca em 0 (a ordem de exibicao): devolve o indice da fila, nao a posicao.
  { int f2[3] = { 5, 2, 7 };
    cena(&c); c.boa[5] = 0; c.boa[2] = 1; c.boa[7] = 1;
    r = fonteparalela(f2, 3, 3, verificar, falhou, &c, &tocadas, 0);
    CONFERE(r == 2, "devolve o indice da fila (r=%d)", r); }

  // 6. Prazo: o que nao respondeu a tempo conta como nao serviu.
  cena(&c); c.boa[0] = 1; c.ms[0] = 800;
  t0 = agora();
  r = fonteparalela(fila, 1, 1, verificar, falhou, &c, &tocadas, 100);
  CONFERE(r == -1 && agora() - t0 < 500, "prazo vencido (r=%d, %ld ms)", r, agora() - t0);
  usleep(900000);

  // 7. So fonte ja em cache entra na conferencia conjunta: o prefixo pronto da
  // fila, no maximo 3. A primeira nao pronta corta; uncached segue em serie.
  { int cache[8] = { 1, 1, 1, 1, 0, 0, 0, 0 }, f3[4] = { 4, 0, 1, 2 }, f4[3] = { 0, 4, 1 }, tudo[8] = { 1, 1, 1, 1, 1, 1, 1, 1 };
    CONFERE(fonteparalela_prefixo(fila, 8, 3, pronta, cache) == 3, "4 em cache: so 3 juntas");
    CONFERE(fonteparalela_prefixo(fila, 2, 3, pronta, cache) == 2, "fila curta");
    CONFERE(fonteparalela_prefixo(f3, 4, 3, pronta, cache) == 0, "primeira fora do cache: nada em paralelo");
    CONFERE(fonteparalela_prefixo(f4, 3, 3, pronta, cache) == 1, "uncached no meio corta o prefixo (a seguinte nao pula a fila)");
    CONFERE(fonteparalela_prefixo(fila, 8, 9, pronta, tudo) == FONTEPARALELA_MAX, "teto FONTEPARALELA_MAX"); }

  // 8. A funcao volta com a primeira que serve, mas a segunda ainda confere e
  // ainda usa `u`. Com u na pilha de quem chamou (o que streams.c fazia), o fio
  // lia e escrevia num quadro desfeito. soltarU tem de vir so depois do ultimo
  // fio, e uma vez. Com SANITIZE=1, um free antes da hora vira
  // heap-use-after-free aqui mesmo.
  { Cena *h = malloc(sizeof *h);
    cena(h); h->boa[0] = 1; h->boa[1] = 1; h->ms[1] = 300;
    soltos = 0;
    r = fonteparalela_soltando(fila, 2, 2, verificar, falhou, h, &tocadas, 0, soltarCena);
    CONFERE(r == 0 && soltos == 0, "volta com a primeira e nao solta u com fio no ar (r=%d soltos=%d)", r, soltos);
    usleep(600000);
    CONFERE(soltos == 1, "u solto uma vez, depois do ultimo fio (soltos=%d)", soltos);
    soltos = 0;
    r = fonteparalela_soltando(fila, 0, 2, verificar, falhou, NULL, &tocadas, 0, NULL);
    CONFERE(r == -1, "fila vazia sem soltarU"); }

  // 9. PRIORIDADE VIVA (o caso dos links diretos, fonteia): a decisao da
  // corrida segue a ordem informada pelo gancho, nao a da fila.
  { PrioT pt;
    // Deterministico: a posicao 1 completa antes (5 ms contra 60 ms) — se a
    // ordem do worker vale, ela vence no instante em que serve; se valesse a
    // fila, a 0 venceria ao completar.
    cena(&c); c.boa[0] = 1; c.boa[1] = 1; c.ms[0] = 60; c.ms[1] = 5;
    pt.ord = invertida; pt.pin = -1;
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    CONFERE(r == 1, "gancho invertido: a segunda da fila vence (r=%d)", r);
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, NULL, NULL);
    CONFERE(r == 0, "sem gancho: a primeira da fila vence, como sempre (r=%d)", r);
    // A que falha nunca vence por prioridade — o gancho so reordena quem serve.
    c.boa[1] = 0;
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    CONFERE(r == 0, "prioridade nao ressuscita a que falhou (r=%d)", r);
    // Resposta tardia no meio da corrida: posicao 0 lenta (200 ms), posicao 1
    // rapida (5 ms). O gancho comeca NULL (ordem da fila) e vira invertida
    // aos 20 ms — antes da 0 terminar. Sem gancho a 0 venceria porque a
    // varredura prefere a ordem da fila; com a inversao tardia a 1 vence.
    c.boa[0] = 1; c.boa[1] = 1; c.ms[0] = 200; c.ms[1] = 5;
    pt.chave = 0; pt.ord = invertida; pt.pin = -1;
    pthread_t flip;
    // liga a chave daqui a pouco, em fio auxiliar simples
    if (pthread_create(&flip, NULL, liga, &pt) != 0) return 1;
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, prioTardia, &pt);
    pthread_join(flip, NULL);
    CONFERE(r == 1, "recomendacao chegando no meio da corrida vale na decisao (r=%d)", r);
    usleep(300000); }

  // 10. CONTRAEXEMPLO DA ESPERA: a pendente promovida nao pode segurar a
  // decisao quando a local ja e possivel. A (pos 0) serve rapido (5 ms); C
  // (pos 1) so resolve aos 200 ms. O gancho promove C (ordem invertida). Se a
  // varredura bloqueasse em C, a decisao sairia aos 200 ms — espera puramente
  // causada pela recomendacao. Correto: A vence no instante em que serve.
  { PrioT pt;
    long dt;
    cena(&c); c.boa[0] = 1; c.ms[0] = 5; c.boa[1] = 1; c.ms[1] = 200;
    pt.ord = invertida; pt.pin = -1;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 0, "a que ja serve vence mesmo com a outra promovida e pendente (r=%d)", r);
    CONFERE(dt < 150, "decisao no tempo da que serve, sem esperar a promovida (%ld ms)", dt);
    usleep(300000);
    // E quando a promovida JA serve e a outra ainda nao, a promovida vence —
    // a recomendacao vale entre as que servem.
    cena(&c); c.boa[0] = 1; c.ms[0] = 200; c.boa[1] = 1; c.ms[1] = 5;
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    CONFERE(r == 1, "promovida que ja serve vence a pendente local (r=%d)", r);
    usleep(300000);
    // Sem ninguem servindo ainda, a corrida espera como sempre esperou — nem
    // um milissegundo a menos por causa da recomendacao: as duas lentas, a
    // decisao so sai quando a primeira resolve.
    cena(&c); c.boa[0] = 1; c.ms[0] = 150; c.boa[1] = 1; c.ms[1] = 250;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 0 && dt >= 140 && dt < 240, "sem ninguem servindo, espera a primeira resolver — e ela vence na hora (r=%d, %ld ms)", r, dt);
    usleep(300000);
    // Mudanca de contexto no meio da corrida: a ordem que some (o gancho
    // volta a NULL, como numa geracao invalidada) devolve a varredura a ordem
    // da fila sem travar nem decidir errado.
    cena(&c); c.boa[0] = 1; c.ms[0] = 60; c.boa[1] = 1; c.ms[1] = 5;
    pt.chave = 1; pt.ord = invertida; pt.pin = -1;
    pthread_t flip;
    if (pthread_create(&flip, NULL, corta, &pt) != 0) return 1;
    r = fonteparalela_soltando_prio(fila, 2, 2, verificar, falhou, &c, &tocadas, 0, NULL, prioTardia, &pt);
    pthread_join(flip, NULL);
    CONFERE(r >= 0, "ordem sumindo no meio da corrida: decisao sai normalmente (r=%d)", r);
    usleep(300000); }

  // 11. PREFERIDA PREGADA com tres candidatas (o caso real): fila A,B,C, A
  // preferida do usuario. O worker sugere C,B,A e o gancho devolve A,C,B com
  // pinPos=0. Com A verificando e C ja servindo, a decisao ESPERA A — exata-
  // mente o que a ordem sem IA faria — e se A serve, A vence. Sem a guarda,
  // C abria na hora e a preferencia explicita do usuario era atravessada.
  { PrioT pt;
    static int ordemACB[3] = { 0, 2, 1 };
    long dt;
    // A lenta mas servindo (120 ms), C rapida (5 ms): A tem de vencer aos 120.
    cena(&c); c.boa[0] = 1; c.ms[0] = 120; c.boa[1] = 1; c.ms[1] = 60; c.boa[2] = 1; c.ms[2] = 5;
    pt.ord = ordemACB; pt.pin = 0; pt.chave = 1;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 3, 3, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 0 && dt >= 110, "preferida pregada verificando: decisao espera por ela e ela vence (r=%d, %ld ms)", r, dt);
    usleep(300000);
    // A falha: cai fora e a cauda segue o worker — C (pos 2) vence B mesmo B
    // sendo mais rapida na fila? nao: C e mais rapida E preferida do worker.
    cena(&c); c.boa[0] = 0; c.ms[0] = 30; c.boa[1] = 1; c.ms[1] = 80; c.boa[2] = 1; c.ms[2] = 5;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 3, 3, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 2 && dt < 90, "preferida falhou: cauda segue o worker sem esperar A (r=%d, %ld ms)", r, dt);
    usleep(300000);
    // SEM pin a mesma corrida abre C na hora — a primeira escolha sem pin nao
    // e prejudicada pela guarda.
    cena(&c); c.boa[0] = 1; c.ms[0] = 120; c.boa[1] = 1; c.ms[1] = 60; c.boa[2] = 1; c.ms[2] = 5;
    pt.pin = -1;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 3, 3, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 2 && dt < 100, "sem pin: a recomendada que ja serve abre na hora (r=%d, %ld ms)", r, dt);
    usleep(300000); }

  // 12. PUBLICADA PELA ANTECIPADA, as duas ordens (o fluxo do relato Android):
  // links diretos com "tocar enquanto confere" — a posicao 0 e a que o player
  // ja abriu. Servindo, ela VENCE mesmo com o worker contra (trocar seria
  // interromper reproducao); falhando, a cauda segue o worker — o fallback e
  // onde a recomendacao vale nesse fluxo.
  { PrioT pt;
    static int ordemCBA[3] = { 2, 1, 0 };   /* worker quer C,B,A — sem pin */
    long dt;
    // Sucesso da publicada: A (pos 0) serve aos 100 ms, C servindo aos 5 ms.
    // Sem pregada, C venceria aos 5. Com a publicada pregada (pinPos=0 na
    // ordem A,C,B montada pelo gancho real), a decisao espera A e A vence.
    static int ordemACB2[3] = { 0, 2, 1 };
    cena(&c); c.boa[0] = 1; c.ms[0] = 100; c.boa[1] = 1; c.ms[1] = 60; c.boa[2] = 1; c.ms[2] = 5;
    pt.ord = ordemACB2; pt.pin = 0; pt.chave = 1;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 3, 3, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 0 && dt >= 90, "publicada servindo: vence e segue tocando, worker nao a troca (r=%d, %ld ms)", r, dt);
    usleep(300000);
    // Falha da publicada: cai fora aos 30 ms e a cauda segue o worker — C
    // (preferida do worker, serve aos 5 ms) vence sem esperar nada.
    cena(&c); c.boa[0] = 0; c.ms[0] = 30; c.boa[1] = 1; c.ms[1] = 80; c.boa[2] = 1; c.ms[2] = 5;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 3, 3, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 2 && dt < 90, "publicada falhou: fallback segue o worker sem espera extra (r=%d, %ld ms)", r, dt);
    usleep(300000);
    // Contraste sem pregada nenhuma: a ordem crua do worker C,B,A abre C na
    // hora — a primeira escolha sem antecipada/pin usa a recomendacao plena.
    cena(&c); c.boa[0] = 1; c.ms[0] = 100; c.boa[1] = 1; c.ms[1] = 60; c.boa[2] = 1; c.ms[2] = 5;
    pt.ord = ordemCBA; pt.pin = -1;
    t0 = agora();
    r = fonteparalela_soltando_prio(fila, 3, 3, verificar, falhou, &c, &tocadas, 0, NULL, prioFixa, &pt);
    dt = agora() - t0;
    CONFERE(r == 2 && dt < 90, "sem pregada: a ordem crua do worker abre a recomendada na hora (r=%d, %ld ms)", r, dt);
    usleep(300000); }

  if (falhas) { printf("fonteparalela: %d falha(s)\n", falhas); return 1; }
  printf("fonteparalela: ok\n");
  return 0;
}
