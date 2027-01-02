// A MONTAGEM DA FILEIRA DE AMIGOS, estilo "Em alta entre amigos" (afMontar em
// src/amigosfil_estilos.inc): os grupos saem na MESMA ordem e com os mesmos
// bytes da troca par a par que ela substituiu, e o catalogo sozinho nao remonta.
// tests/amigosmontar.sh recorta as funcoes do fonte para AMIGOS_INC.
#include "../src/socialvis.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { float x, y, w, h; } GfxRect;
static SvEvento brutosF[SV_EVENTOS_MAX]; static int nF;
static SvAmigo amigosF[8];
static unsigned revF = 1, catF = 1, brF = 1; static int leituras;
static float scroll, vScroll; static int dentro, colAnt;
int ajustes_amigos_estilo(void) { return 0; }
unsigned socialvis_revisao(void) { return revF; }
unsigned socialvis_revisao_brutos(void) { return brF; }
unsigned cat_revisao(void) { return catF; }
int socialvis_n_brutos(void) { return nF; }
const SvEvento *socialvis_bruto(int i) { leituras++; return &brutosF[i]; }
int socialvis_n_amigos(void) { return 8; }
const SvAmigo *socialvis_amigo(int i) { return &amigosF[i]; }
int socialvis_n_eventos(void) { return 0; }
const SvEvento *socialvis_evento(int i) { (void)i; return NULL; }
#include AMIGOS_INC

static AfGrupoB ref[AF_FEED_MAX];
static int refN;
static void refMontar(void) {
  afN = 0;
  for (int i = 0; i < nF; i++) afAcumularB(&brutosF[i], -1);
  refN = afN; memcpy(ref, afGrupos, sizeof ref);
  for (int i = 1; i < refN; i++)
    for (int j = i; j > 0; j--) {
      const AfGrupoB *a = &ref[j], *b = &ref[j - 1];
      int sobe = a->nAmigos > b->nAmigos ||
                 (a->nAmigos == b->nAmigos && a->temVivo > b->temVivo) ||
                 (a->nAmigos == b->nAmigos && a->temVivo == b->temVivo && a->maisNovo > b->maisNovo);
      if (!sobe) break;
      AfGrupoB tmp = ref[j]; ref[j] = ref[j - 1]; ref[j - 1] = tmp;
    }
}

int main(void) {
  srand(5);
  for (int i = 0; i < 8; i++) { snprintf(amigosF[i].id, 96, "p%d", i); snprintf(amigosF[i].nome, 64, "Nome %d", i); }
  for (int v = 0; v < 500; v++) {
    int titulos = 1 + rand() % 70, distintos = 0;
    nF = 1 + rand() % SV_EVENTOS_MAX;
    memset(brutosF, 0, sizeof brutosF);
    for (int i = 0; i < nF; i++) {
      SvEvento *e = &brutosF[i];
      snprintf(e->imdb, sizeof e->imdb, "tt%d", rand() % titulos);
      snprintf(e->titulo, sizeof e->titulo, "T%d", i);
      snprintf(e->pessoaId, sizeof e->pessoaId, "p%d", rand() % 10);
      e->acao = rand() % 10; e->quando = rand() % 6 * 100; e->nota = rand() % 101;
      if (e->acao == SV_ABANDONO || e->acao == SV_SALVO || e->acao == SV_MANDOU || e->acao == SV_ATIVIDADE) continue;
      int ja = 0;
      for (int k = 0; k < i && !ja; k++)
        ja = !strcmp(brutosF[k].imdb, e->imdb) && brutosF[k].acao != SV_ABANDONO && brutosF[k].acao != SV_SALVO &&
             brutosF[k].acao != SV_MANDOU && brutosF[k].acao != SV_ATIVIDADE;
      distintos += !ja;
    }
    refMontar();
    assert(refN == (distintos < AF_FEED_MAX ? distintos : AF_FEED_MAX));   // um grupo por titulo
    revF++; brF++; afMontar();
    assert(afN == refN && !memcmp(ref, afGrupos, sizeof *ref * (size_t)refN));
    // So o catalogo: nada relido, nada mexido. Eventos novos: remonta.
    leituras = 0; catF++; afMontar();
    assert(!leituras && afN == refN && !memcmp(ref, afGrupos, sizeof *ref * (size_t)refN));
    brF++; catF++; afMontar();
    assert(leituras == nF && !memcmp(ref, afGrupos, sizeof *ref * (size_t)refN));
  }
  printf("amigosmontar: ok\n");
  return 0;
}
