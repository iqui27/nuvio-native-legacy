#include "colfileiras.h"
#include "colecoes.h"
#include "catordem.h"
#include "fileiras.h"
#include "addons.h"
#include "sessao.h"
#include "perfisessao.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Complete apps link both producers. Legacy isolated fixtures may omit them;
// an absent cleanup boundary defers deletion, never invents addon absence.
extern unsigned addons_versao(void) NV_PERFIL_OPCIONAL;
extern int fil_addon_ausente(const char *, const char *) NV_PERFIL_OPCIONAL;
extern int col_podar_fontes_addon(int (*)(const char *, const char *)) NV_PERFIL_OPCIONAL;
extern int cf_precisa_migrar(void) NV_PERFIL_OPCIONAL;
extern int cf_migrar_legado(int temKitDisco) NV_PERFIL_OPCIONAL;

static int chaveFonte(const ColSource *s, char *dst) {
  if (!s || s->prov[0] || !s->type[0] || !s->catId[0]) return 0;
  const char *id = s->addonId;
  if (!id[0] && s->base[0]) {
    for (int i = 0; i < addons_n(); i++)
      if (!strcmp(addons_base(i), s->base)) { id = addons_id_manifesto(i); break; }
    if (!id || !id[0]) id = s->base;
  }
  if (!id || !id[0]) return 0;
  addons_catalogo_chave(id, s->base[0] ? s->base : addons_base_por_id(id),
                        s->type, s->catId, dst, FIL_CHAVE);
  return dst[0] != 0;
}

// #294: WHICH PROFILE THE ACCOUNT COLLECTIONS IN MEMORY BELONG TO. On a switch
// fileiras.c loads the new profile's rows at once, but the previous profile's
// collections stay in colecoes.c until app.c calls col_esquecer_perfil a few
// frames later. A Home pass in that window ran the authoritative reconcile with
// profile B's collections against profile A's rows: every A collection B lacks
// was deleted from A's file and B's were appended, so when A's own collections
// arrived they were re-registered at the END ("collections pushed to the
// bottom"). A snapshot from another profile is now ignored until it is replaced.
static unsigned geracaoCol;
static int sementeCol;
static int respostaCol;
static int colDoPerfil(void) {
  return !col_tem_conta() || geracaoCol == fil_perfil_geracao();
}

// Pastas extras/fixadas nao contam: a heranca so e dispensada depois que uma
// resposta de colecoes (propria ou semente) ja foi aplicada para esta geracao
// de perfil. Uma resposta propria vazia conta como escolha do perfil.
int colfileiras_perfil_vazio(void) {
  return !col_tem_conta() || !respostaCol || geracaoCol != fil_perfil_geracao();
}

void colfileiras_contexto(void) {
  if (fil_conta_dono(sessao_usuario()) && col_tem_conta()) col_esquecer_perfil();
}

// A MESMA RESPOSTA DE NOVO. A conta manda a lista inteira em todo ciclo de sync, e
// reler ~500 KB de JSON no fio de desenho parava a tela por 52-61 ms (TCL) para
// concluir que nada mudou. Vale so enquanto a colecao em memoria for exatamente a
// que essa resposta deixou: mesma revisao, mesmo perfil. E a mesma lista de addons:
// a poda tira as fontes de quem foi desinstalado, e so a releitura as devolve quando
// o addon volta. addons_versao so sobe quando a lista muda de verdade.
static struct { unsigned long long hash; size_t tam; unsigned rev, ger, addons; int r; } ultimaConta;
static unsigned long long hashJson(const char *s, size_t *tam) {
  unsigned long long h = 14695981039346656037ull;
  const char *p = s;
  for (; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ull;
  *tam = (size_t)(p - s);
  return h;
}

static int receber(const char *json, int fresco, int semente) {
  size_t tam = 0;
  unsigned long long hash = fresco && json ? hashJson(json, &tam) : 0;
  // Lida antes da poda: se a lista trocar no meio, a proxima resposta e relida.
  unsigned addons = addons_versao ? addons_versao() : 0;
  colfileiras_contexto();
  if (tam && tam == ultimaConta.tam && hash == ultimaConta.hash &&
      ultimaConta.rev == col_revisao() && ultimaConta.ger == fil_perfil_geracao() &&
      ultimaConta.addons == addons &&
      geracaoCol == ultimaConta.ger && !sementeCol && col_tem_conta() && col_conta_fresca() &&
      !(cf_precisa_migrar && cf_precisa_migrar())) return ultimaConta.r;
  ultimaConta.tam = 0;
  // Resolve pending pins against the current snapshot before a fresh reply can
  // remove their account folder and make a homonymous Kit folder look valid.
  // Validate early only on this rare legacy path; normal syncs validate once.
  int migracaoAnteriorOk = 1;
  if (fresco && col_conta_fresca() && colDoPerfil() && cf_precisa_migrar && cf_migrar_legado &&
      cf_precisa_migrar() && col_resposta_valida(json)) {
    migracaoAnteriorOk = cf_migrar_legado(-1);
  }
  unsigned rev = col_revisao();
  int cap = 0, n = 0;
  // col_definir_json validates the response on the normal path. Only the rare
  // pending-migration path above validates early, before it can change pins.
  // The removal diff compares the previous snapshot with this one; a previous
  // snapshot from another profile says nothing about this profile's rows.
  int mesmoPerfil = col_tem_conta() && geracaoCol == fil_perfil_geracao() && !sementeCol;
  if (mesmoPerfil)
    for (int i = 0; i < col_n(); i++) {
      const ColFolder *f = col_folder(i);
      if (f && !f->extra) cap += f->nSources;
    }
  char (*antes)[FIL_CHAVE] = cap ? calloc((size_t)cap, FIL_CHAVE) : NULL;
  if (cap && !antes) {
    printf("[collections] account snapshot deferred: allocation failed\n");
    return 0;
  }
  if (antes) for (int i = 0; i < col_n(); i++) {
    const ColFolder *f = col_folder(i);
    if (!f || f->extra) continue;
    char grupo[FIL_CHAVE]; col_chave_pasta(f, grupo, sizeof grupo);
    // A hidden group does not represent the independently selected rows.
    if (fil_oculta(grupo)) continue;
    for (int j = 0; j < f->nSources && n < cap; j++)
      if (chaveFonte(&f->sources[j], antes[n])) n++;
  }
  int valida = col_resposta_valida(json);
  int r = fresco ? col_definir_json(json) : col_definir_json_cache(json);
  if (col_tem_conta()) {
    geracaoCol = fil_perfil_geracao();
    sementeCol = semente;
    if (valida) respostaCol = 1;
  }
  // A resposta nova pode resolver os pinos que o snapshot anterior deixou
  // pendentes. Faz isso antes que a poda de addons remova a ultima fonte.
  if (fresco && migracaoAnteriorOk && col_conta_fresca() && colDoPerfil() && cf_precisa_migrar && cf_migrar_legado &&
      cf_precisa_migrar())
    cf_migrar_legado(-1);
  // Todo reimport (inclusive o mesmo JSON em cache) respeita a desinstalacao.
  if (colDoPerfil() && fil_addon_ausente && col_podar_fontes_addon)
    col_podar_fontes_addon(fil_addon_ausente);
  if (antes && rev != col_revisao()) for (int i = 0; i < n; i++) {
    int existe = 0;
    for (int j = 0; j < col_n() && !existe; j++) {
      const ColFolder *f = col_folder(j);
      for (int k = 0; f && k < f->nSources && !existe; k++) {
        char chave[FIL_CHAVE];
        existe = chaveFonte(&f->sources[k], chave) && !strcmp(chave, antes[i]);
      }
    }
    for (int j = 0; !existe && j < catordem_n(); j++)
      existe = !strcmp(catordem_chave(j), antes[i]) && !catordem_oculta(antes[i], antes[i]);
    if (!existe) fil_colecao_catalogo_removido(antes[i]);
  }
  free(antes);
  if (tam && valida && col_tem_conta()) {
    ultimaConta.hash = hash; ultimaConta.tam = tam; ultimaConta.r = r;
    ultimaConta.rev = col_revisao(); ultimaConta.ger = fil_perfil_geracao();
    ultimaConta.addons = addons;
  }
  return r;
}

int colfileiras_receber(const char *json) { return receber(json, 1, 0); }
int colfileiras_receber_cache(const char *json) { return receber(json, 0, 0); }
// Copia herdada do perfil principal: vale para montar a Home, mas nao e uma
// resposta deste perfil. A primeira resposta propria que a substituir nao pode
// marcar os catalogos herdados como removidos por escolha deste perfil.
int colfileiras_receber_semente(const char *json) { return receber(json, 0, 1); }
// O QUE A ULTIMA PASSADA VIU. Na TCL cada passada custava 15 a 25 ms do fio de
// desenho e a entrada da Home faz pelo menos quatro. Ela so e dispensada quando a
// anterior foi um ponto fixo (leu isto, rodou e nao mudou nada disto) e nada do que
// ela le mudou desde entao: repetir daria o mesmo nada.
enum { FOTO_FILEIRAS, FOTO_COLECOES, FOTO_BASES, FOTO_CONTA, FOTO_ORDEM,
       FOTO_ADDONS, FOTO_N };
static uint64_t fotoFixa[FOTO_N];
static int temFotoFixa;

static int fotografar(uint64_t foto[FOTO_N]) {
  uint64_t h = UINT64_C(14695981039346656037);
  if (!(foto[FOTO_FILEIRAS] = fil_assinatura())) return 0;
  foto[FOTO_COLECOES] = col_revisao();
  foto[FOTO_BASES] = col_bases_revisao();
  foto[FOTO_CONTA] = (uint64_t)col_n() << 1 | (col_tem_conta() ? 1 : 0);
  foto[FOTO_ORDEM] = catordem_revisao();
  // As identidades, e nao addons_versao: a versao nao sobe quando a sonda descobre
  // o id de um addon, e o id entra na chave do catalogo. A lista que foi e voltou
  // igual entre duas passadas so deixa rastro em FOTO_BASES.
  for (int i = 0; i < addons_n(); i++)
    for (int k = 0; k < 2; k++) {
      const char *s = k ? addons_id_manifesto(i) : addons_base(i);
      do h = (h ^ (unsigned char)*s) * UINT64_C(1099511628211); while (*s++);
    }
  foto[FOTO_ADDONS] = h;
  return 1;
}

typedef struct {
  char grupo[FIL_CHAVE];
  const ColFolder *f;
  int ini, n;   // chaves das fontes desta pasta
} PastaSinc;

static int sincronizar(void) {
  // Mesmo uma colecao reaplicada do cache nao pode recriar referencias de um
  // addon desinstalado. A autoridade vem da lista completa deste perfil.
  if (fil_addon_ausente && col_podar_fontes_addon)
    col_podar_fontes_addon(fil_addon_ausente);
  // NA PILHA ERAM COL_MAX x 192 bytes (48 KB com 256 pastas; 384 KB com o teto
  // de 2048 do #255). Grupos sao poucos, mas o pior caso e um grupo por pasta.
  int nPastas = col_n(), max = nPastas > 0 ? nPastas : 1, n = 0, total = 0, nf = 0, nr = 0;
  PastaSinc *pastas = malloc((size_t)max * sizeof *pastas);
  const char **chaves = malloc(sizeof *chaves * (size_t)max);
  const char **titulos = malloc(sizeof *titulos * (size_t)max);
  int *ocultas = malloc(sizeof *ocultas * (size_t)max);
  for (int i = 0; pastas && i < nPastas; i++)
    if ((pastas[i].f = col_folder(i))) total += pastas[i].f->nSources;
  // A chave de cada fonte e montada UMA vez por passada (eram duas, cada uma com a
  // lista de addons inteira debaixo da trava dela).
  char (*fontes)[FIL_CHAVE] = malloc((size_t)(total + 1) * FIL_CHAVE);
  const char **restaurar = malloc(sizeof *restaurar * (size_t)(total + 1));
  int ok = pastas && chaves && titulos && ocultas && fontes && restaurar;
  if (!ok) {
    printf("[collections] row sync deferred: allocation failed\n");
    goto fim;
  }
  for (int i = 0; i < nPastas; i++) {
    PastaSinc *p = &pastas[i];
    const ColFolder *f = p->f;
    p->ini = nf; p->n = 0;
    if (!f || (f->extra && !f->group[0])) continue;
    for (int j = 0; j < f->nSources && nf < total; j++)
      if (chaveFonte(&f->sources[j], fontes[nf])) {
        if (f->group[0]) restaurar[nr++] = fontes[nf];
        nf++;
      }
    p->n = nf - p->ini;
    col_chave_pasta(f, p->grupo, sizeof p->grupo);
    if (!f->group[0]) continue;
    int j;
    for (j = 0; j < n; j++) if (!strcmp(chaves[j], p->grupo)) break;
    if (j < n) continue;
    chaves[n] = p->grupo;
    titulos[n] = f->group;
    ocultas[n] = catordem_oculta(chaves[n], chaves[n]);
    n++;
  }
  fil_colecao_catalogos_restaurados(restaurar, nr);
  fil_colecoes_reconciliar(chaves, titulos, ocultas, n, col_tem_conta());
  // Use a locked registry snapshot: discovery may be registering catalogues
  // on its worker while the account pull is applied on the drawing thread.
  static char todas[FIL_MAX][FIL_CHAVE];
  const char *conhecidas[FIL_MAX], *ordenadas[FIL_MAX], *voltam[FIL_MAX];
  int ordem[FIL_MAX], fora[FIL_MAX], dentro[FIL_MAX], posicao[FIL_MAX], nv = 0;
  char naOrdem[FIL_MAX], adicionada[FIL_MAX];
  int nTodas = fil_copiar_chaves(todas, FIL_MAX), q;
  for (int i = 0; i < nTodas; i++) conhecidas[i] = todas[i];
  q = catordem_unir(conhecidas, nTodas, ordem, FIL_MAX);
  for (int i = 0; i < q; i++) {
    ordenadas[i] = conhecidas[ordem[i]];
    posicao[ordem[i]] = i;
    dentro[i] = 0;
  }
  catordem_situacao(ordenadas, q, fora, naOrdem);
  for (int i = 0; i < q; i++) if (!fora[i] && naOrdem[i]) voltam[nv++] = ordenadas[i];
  fil_colecao_catalogos_restaurados(voltam, nv);
  // Restoring an automatic exclusion does not make a wrapped source a
  // standalone Home row. Keep collection membership separate from personal
  // visibility, or these invisible sources steal catalogue quota (#233).
  FilIndice x;
  fil_indice_montar(&x, todas[0], FIL_CHAVE, nTodas);
  fil_adicionadas_na_tv(ordenadas, q, adicionada);   // #327
  const char *grupo = NULL;
  int visivel = 0;
  for (int i = 0; i < nPastas; i++) {
    const PastaSinc *p = &pastas[i];
    if (!p->f || p->f->extra || !p->n) continue;
    // As pastas de um grupo vem juntas: a pergunta e por grupo, nao por pasta.
    if (!grupo || strcmp(grupo, p->grupo)) {
      grupo = p->grupo;
      visivel = !fil_oculta(grupo) && !catordem_oculta(grupo, grupo);
    }
    if (!visivel) continue;
    for (int j = 0; j < p->n; j++) {
      const char *chave = fontes[p->ini + j];
      for (int k = fil_indice_achar(&x, todas[0], FIL_CHAVE, chave, -1); k >= 0;
           k = fil_indice_achar(&x, todas[0], FIL_CHAVE, chave, k))
        if (!adicionada[posicao[k]]) dentro[posicao[k]] = 1;
    }
  }
  fil_conta_reconciliar(ordenadas, fora, dentro, q);
fim:
  free(pastas); free(chaves); free(titulos); free(ocultas); free(fontes); free(restaurar);
  return ok;
}

void colfileiras_sincronizar(void) {
  colfileiras_contexto();
  if (!colDoPerfil()) {
    printf("[collections] row sync skipped: collections in memory belong to the previous profile\n");
    return;
  }
  uint64_t antes[FOTO_N], depois[FOTO_N];
  unsigned rev = fil_revisao();
  int tem = fotografar(antes);
  if (tem && temFotoFixa && !memcmp(antes, fotoFixa, sizeof antes)) return;
  temFotoFixa = 0;
  if (!sincronizar() || !tem || rev != fil_revisao() || !fotografar(depois) ||
      memcmp(antes, depois, sizeof antes)) return;
  memcpy(fotoFixa, depois, sizeof fotoFixa);
  temFotoFixa = 1;
}
