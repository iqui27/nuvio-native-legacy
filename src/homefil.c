// Opcoes de FILEIRA da Home 2.1 (design/2.1/home.html): "vistos ocultos" (#366),
// colecao fixada como fileira propria, e ocultar/mover uma fileira pela chave.
// Escolhas LOCAIS e por perfil (ocultavistos*.txt, colfixada*.txt): o servidor
// nao conhece nenhuma delas (NOTAS.md, perguntas em aberto 4), entao nada daqui
// vai para a conta.
#include "homefil.h"
#include "fileiras.h"
#include "catalogo.h"
#include "addons.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int   perfis_ativo(void);

#define OV_CHAVE 200


static char ovChaves[OV_MAX][OV_CHAVE];
static int  ovN;
static int  ovPerfil = -1;     // -1 = ainda nao carregado
static unsigned ovRev;

static void ovNome(char *dst, size_t tam, int p) {
  if (p <= 1) snprintf(dst, tam, "ocultavistos.txt");
  else        snprintf(dst, tam, "ocultavistos-p%d.txt", p);
}

static void ovCarregar(int p) {
  char nome[64];
  size_t tam;
  DadosLerEstado estado;
  ovPerfil = -1;
  ovN = 0;
  ovNome(nome, sizeof nome, p);
  char *txt = dados_ler_bytes(nome, &tam, &estado);
  if (estado != DADOS_LER_ERRO) ovPerfil = p;
  if (!txt) return;
  const char *fim = txt + tam;
  for (const char *s = txt; s < fim && ovN < OV_MAX;) {
    while (s < fim && (*s == '\0' || *s == '\n' || *s == '\r')) s++;
    if (s == fim) break;
    const char *eol = memchr(s, '\n', (size_t)(fim - s));
    const char *lim = eol ? eol : fim;
    const char *nul = memchr(s, '\0', (size_t)(lim - s));
    size_t n = (size_t)((nul ? nul : lim) - s);
    while (n && s[n - 1] == '\r') n--;
    if (n >= OV_CHAVE) n = OV_CHAVE - 1;
    memcpy(ovChaves[ovN], s, n);
    ovChaves[ovN++][n] = 0;
    s = eol ? eol + 1 : fim;
  }
  free(txt);
}

static int ovGarantir(void) {
  int p = perfis_ativo();
  if (ovPerfil != p) ovCarregar(p);
  return ovPerfil == perfis_ativo();
}

int ov_ativa(const char *chave) {
  int i;
  ovGarantir();
  if (!chave || !chave[0]) return 0;
  for (i = 0; i < ovN; i++) if (!strcmp(ovChaves[i], chave)) return 1;
  return 0;
}

static int ovGravar(void) {
  char nome[64];
  char buf[OV_MAX * (OV_CHAVE + 1)] = "";
  size_t uso = 0;
  int i;
  ovNome(nome, sizeof nome, ovPerfil);
  for (i = 0; i < ovN; i++)
    uso += (size_t)snprintf(buf + uso, sizeof buf - uso, "%s\n", ovChaves[i]);
  return dados_gravar(nome, buf);
}

int ov_alternar(const char *chave) {
  int i, ligar = 1;
  if (!chave || !chave[0] || !ovGarantir()) return 0;
  char antes[sizeof ovChaves];
  int totalAntes = ovN;
  memcpy(antes, ovChaves, sizeof antes);
  for (i = 0; i < ovN; i++)
    if (!strcmp(ovChaves[i], chave)) {
      ovN--;
      if (i < ovN) memmove(ovChaves[i], ovChaves[i + 1], (size_t)(ovN - i) * OV_CHAVE);
      ligar = 0;
      break;
    }
  if (ligar) {
    if (ovN >= OV_MAX) return 0;   // cheia: recusa em vez de despejar
    snprintf(ovChaves[ovN], OV_CHAVE, "%s", chave);
    ovN++;
  }
  if (!ovGravar()) {
    memcpy(ovChaves, antes, sizeof antes);
    ovN = totalAntes;
    return !ligar;
  }
  ovRev++;
  return ligar;
}

unsigned ov_revisao(void) { return ovRev; }

void ov_definir_perfil(int p) {
  if (p == ovPerfil) return;
  ovCarregar(p);
  ovRev++;
}

void ov_esquecer(void) {
  ovN = 0;
  ovPerfil = perfis_ativo();
  ovRev++;
  char nome[64];
  for (int p = 1; p <= 16; p++) {
    ovNome(nome, sizeof nome, p);
    dados_apagar(nome);
  }
}

typedef struct {
  char id[CF_ID_MAX];
  char titulo[128];
} CfFixa;

// Protege as fixacoes, o perfil carregado e a revisao.
static pthread_mutex_t cfTrava = PTHREAD_MUTEX_INITIALIZER;
static CfFixa cfFixas[CF_MAX];
static int  cfN;
static int  cfPerfil = -1;
static unsigned cfRev;

static void cfNome(char *dst, size_t tam, int p) {
  if (p <= 1) snprintf(dst, tam, "colfixada.txt");
  else        snprintf(dst, tam, "colfixada-p%d.txt", p);
}

static int cfCarregar(int p) {
  char nome[64];
  size_t tam;
  DadosLerEstado estado;
  cfNome(nome, sizeof nome, p);
  char *txt = dados_ler_bytes(nome, &tam, &estado);
  if (estado == DADOS_LER_ERRO) return 0;
  cfPerfil = p;
  cfN = 0;
  if (!txt) return 1;
  const char *fim = txt + tam;
  for (const char *s = txt; s < fim && cfN < CF_MAX;) {
    while (s < fim && (*s == '\0' || *s == '\n' || *s == '\r')) s++;
    if (s == fim) break;
    const char *eol = memchr(s, '\n', (size_t)(fim - s));
    const char *lim = eol ? eol : fim;
    const char *nul = memchr(s, '\0', (size_t)(lim - s));
    if (nul) lim = nul;
    while (lim > s && lim[-1] == '\r') lim--;
    const char *tab = memchr(s, '\t', (size_t)(lim - s));
    size_t nId = (size_t)((tab ? tab : lim) - s);
    size_t nTi = tab ? (size_t)(lim - tab - 1) : 0;
    if (nId >= sizeof cfFixas[0].id) nId = sizeof cfFixas[0].id - 1;
    if (nTi >= sizeof cfFixas[0].titulo) nTi = sizeof cfFixas[0].titulo - 1;
    if (nId) {
      memcpy(cfFixas[cfN].id, s, nId); cfFixas[cfN].id[nId] = 0;
      memcpy(cfFixas[cfN].titulo, tab ? tab + 1 : "", nTi); cfFixas[cfN].titulo[nTi] = 0;
      cfN++;
    }
    s = eol ? eol + 1 : fim;
  }
  free(txt);
  return 1;
}

static int cfGarantir(void) {
  int p = perfis_ativo();
  if (cfPerfil != p && !cfCarregar(p)) {
    cfPerfil = -1;
    cfN = 0;
  }
  return cfPerfil == p;
}

static int cfIndice(const char *pastaId) {
  int i;
  if (!pastaId || !pastaId[0]) return -1;
  for (i = 0; i < cfN; i++) if (!strcmp(cfFixas[i].id, pastaId)) return i;
  return -1;
}

#define CF_TXT_MAX (CF_MAX * (sizeof cfFixas[0].id + sizeof cfFixas[0].titulo) + 1)

static void cfSerializar(char *buf, size_t tam) {
  size_t uso = 0;
  buf[0] = 0;
  for (int i = 0; i < cfN; i++)
    uso += (size_t)snprintf(buf + uso, tam - uso, "%s\t%s\n",
                            cfFixas[i].id, cfFixas[i].titulo);
}

static int cfGravar(void) {
  char nome[64], buf[CF_TXT_MAX];
  cfNome(nome, sizeof nome, cfPerfil);
  cfSerializar(buf, sizeof buf);
  return dados_gravar(nome, buf);
}

typedef struct {
  CfFixa fixas[CF_MAX];
  int n, perfil;
} CfEstado;

static void cfSalvarEstado(CfEstado *antes) {
  memcpy(antes->fixas, cfFixas, sizeof cfFixas);
  antes->n = cfN;
  antes->perfil = cfPerfil;
}

static void cfRestaurarEstado(const CfEstado *antes) {
  memcpy(cfFixas, antes->fixas, sizeof cfFixas);
  cfN = antes->n;
  cfPerfil = antes->perfil;
}

int cf_lote_executar(int (*fn)(void *), void *contexto) {
  pthread_mutex_lock(&cfTrava);
  int ok = dados_lote_executar(fn, contexto);
  pthread_mutex_unlock(&cfTrava);
  return ok;
}

int cf_reconciliar_prefixo(const char *prefixo, const char *const *antes,
                            const char *const *depois, int n, int gravarSempre,
                            DadosPersistir persistir, void *contexto) {
  CfEstado estado;
  cfSalvarEstado(&estado);
  if (!cfCarregar(perfis_ativo())) return 0;
  size_t plen = strlen(prefixo);
  int mudou = 0, w = 0;
  for (int i = 0; i < cfN; i++) {
    if (!strncmp(cfFixas[i].id, prefixo, plen)) {
      int j;
      for (j = 0; j < n; j++) if (!strcmp(cfFixas[i].id + plen, antes[j])) break;
      if (j == n) { mudou = 1; continue; }
      if (strcmp(antes[j], depois[j])) {
        snprintf(cfFixas[i].id, sizeof cfFixas[i].id, "%s%s", prefixo, depois[j]);
        mudou = 1;
      }
    }
    if (w != i) cfFixas[w] = cfFixas[i];
    w++;
  }
  cfN = w;
  char nome[64], buf[CF_TXT_MAX];
  DadosGravacao gravacao = { nome, buf };
  if (mudou || gravarSempre) {
    cfNome(nome, sizeof nome, cfPerfil);
    cfSerializar(buf, sizeof buf);
  }
  int ok = persistir(contexto, mudou || gravarSempre ? &gravacao : NULL);
  if (!ok) cfRestaurarEstado(&estado);
  else if (mudou || cfN != estado.n || cfPerfil != estado.perfil ||
           memcmp(cfFixas, estado.fixas, (size_t)cfN * sizeof *cfFixas)) cfRev++;
  return ok;
}

int cf_pasta_de_kit(const ColFolder *pasta) {
  return pasta && pasta->extra && !strncmp(pasta->id, "kit_", sizeof "kit_" - 1);
}

int cf_pin_id_pasta(const ColFolder *pasta, char *dst, size_t tam) {
  if (!dst || !tam) return 0;
  dst[0] = 0;
  if (!pasta || !pasta->id[0]) return 0;
  const char *prefixo = "";
  if (!cf_pasta_de_kit(pasta) &&
      (!strncmp(pasta->id, "kit_", sizeof "kit_" - 1) ||
       !strncmp(pasta->id, CF_CONTA_ESC, sizeof CF_CONTA_ESC - 1)))
    prefixo = CF_CONTA_ESC;
  int n = snprintf(dst, tam, "%s%s", prefixo, pasta->id);
  if (n >= 0 && (size_t)n < tam) return 1;
  dst[0] = 0;
  return 0;
}

int cf_chave_pasta(const ColFolder *pasta, char *dst, size_t tam) {
  if (!dst || !tam) return 0;
  dst[0] = 0;
  char pinId[CF_ID_MAX];
  if (!cf_pin_id_pasta(pasta, pinId, sizeof pinId)) return 0;
  int n = snprintf(dst, tam, CF_PREFIXO "%s", pinId);
  if (n >= 0 && (size_t)n < tam) return 1;
  dst[0] = 0;
  return 0;
}

void cf_decodificar_pin_id(const char *pinId, const char **idOut, int *ehKitOut) {
  if (!strncmp(pinId, CF_CONTA_ESC, sizeof CF_CONTA_ESC - 1)) {
    *idOut = pinId + sizeof CF_CONTA_ESC - 1;
    *ehKitOut = 0;
  } else {
    *idOut = pinId;
    *ehKitOut = !strncmp(pinId, "kit_", sizeof "kit_" - 1);
  }
}

int cf_fixada(const char *pinId) {
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  int fixada = cfIndice(pinId) >= 0;
  pthread_mutex_unlock(&cfTrava);
  return fixada;
}

int cf_fixada_pasta(const ColFolder *pasta) {
  char pinId[CF_ID_MAX];
  return cf_pin_id_pasta(pasta, pinId, sizeof pinId) && cf_fixada(pinId);
}

typedef struct {
  const ColFolder *pasta;
  char pinId[CF_ID_MAX];
  int ligar;
} CfAlternancia;

static int cfAlternarTrancado(void *contexto) {
  CfAlternancia *op = contexto;
  const ColFolder *pasta = op->pasta;
  CfEstado antes;
  cfSalvarEstado(&antes);
  int p = perfis_ativo();
  if (!cfCarregar(p)) goto falha;
  if (cf_pasta_de_kit(pasta)) {
    char nome[48];
    size_t tam;
    DadosLerEstado estado;
    snprintf(nome, sizeof nome, "kit-home-p%d.json", p);
    char *json = dados_ler_bytes(nome, &tam, &estado);
    int corresponde = estado == DADOS_LER_OK && fil_kit_corresponde(p, json, tam);
    free(json);
    if (!corresponde) goto falha;
  }
  int i = cfIndice(op->pinId);
  op->ligar = i < 0;
  if (i >= 0) {
    cfN--;
    if (i < cfN) memmove(&cfFixas[i], &cfFixas[i + 1], (size_t)(cfN - i) * sizeof *cfFixas);
  } else {
    if (cfN == CF_MAX) goto falha;
    snprintf(cfFixas[cfN].id, sizeof cfFixas[cfN].id, "%s", op->pinId);
    snprintf(cfFixas[cfN].titulo, sizeof cfFixas[cfN].titulo, "%s", pasta->title);
    cfN++;
  }
  if (!cfGravar()) goto falha;
  cfRev++;
  return 1;

falha:
  cfRestaurarEstado(&antes);
  return 0;
}

int cf_alternar(const ColFolder *pasta) {
  CfAlternancia op = { .pasta = pasta };
  if (!cf_pin_id_pasta(pasta, op.pinId, sizeof op.pinId)) return 0;
  if (!cf_lote_executar(cfAlternarTrancado, &op)) return 0;
  int ligar = op.ligar;
  if (ligar) {
    char chave[sizeof CF_PREFIXO - 1 + CF_ID_MAX];
    snprintf(chave, sizeof chave, CF_PREFIXO "%s", op.pinId);
    fil_mostrar(chave);
  }
  printf("[colfixada] %s %s\n", ligar ? "fixada" : "desafixada", op.pinId);
  fflush(stdout);
  return ligar;
}

unsigned cf_revisao(void) {
  pthread_mutex_lock(&cfTrava);
  unsigned revisao = cfRev;
  pthread_mutex_unlock(&cfTrava);
  return revisao;
}

int cf_n(void) {
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  int n = cfN;
  pthread_mutex_unlock(&cfTrava);
  return n;
}

static CfFixa cfCopiar(int i) {
  CfFixa fixa = {0};
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  if (i >= 0 && i < cfN) fixa = cfFixas[i];
  pthread_mutex_unlock(&cfTrava);
  return fixa;
}

int cf_id(int i, char *dst, unsigned tam) {
  CfFixa fixa = cfCopiar(i);
  if (!dst || !tam || !fixa.id[0]) {
    if (dst && tam) dst[0] = 0;
    return 0;
  }
  snprintf(dst, tam, "%s", fixa.id);
  return 1;
}

const ColFolder *cf_buscar_pasta(const char *pinId) {
  if (!pinId || !pinId[0]) return NULL;
  const char *id;
  int ehKit;
  cf_decodificar_pin_id(pinId, &id, &ehKit);
  for (int k = 0, n = col_n(); k < n; k++) {
    const ColFolder *f = col_folder(k);
    if (f && !strcmp(f->id, id) && cf_pasta_de_kit(f) == ehKit) return f;
  }
  return NULL;
}

const ColFolder *cf_pasta(int i) {
  CfFixa fixa = cfCopiar(i);
  return cf_buscar_pasta(fixa.id);
}

void cf_titulo(int i, char *dst, unsigned tam) {
  CfFixa fixa = cfCopiar(i);
  const ColFolder *f = cf_buscar_pasta(fixa.id);
  snprintf(dst, tam, "%s", f ? f->title : fixa.titulo);
}

int cf_itens(const ColFolder *pasta, int *indicesCat, int max) {
  int n = 0;
  if (!pasta || !pasta->sources || pasta->nSources < 1 || !indicesCat || max < 1) return 0;
  // So janelas ja carregadas e sem filtros adicionais: nunca faz rede nem
  // apresenta outro genero como se fosse o conteudo da pasta.
  for (int s = 0; s < pasta->nSources; s++) {
    const ColSource *fonte = &pasta->sources[s];
    const char *base = fonte->base[0] ? fonte->base : addons_base_por_id(fonte->addonId);
    const CatFileira *f = NULL;
    if (fonte->prov[0] || fonte->genre[0] || fonte->filtros[0] || !base || !base[0]) return 0;
    for (int r = 0; r < cat_n_fileiras(); r++) {
      const CatFileira *c = cat_fileira(r);
      if (c && !strcmp(c->base, base) && !strcmp(c->tipo, fonte->type) &&
          !strcmp(c->catId, fonte->catId)) { f = c; break; }
    }
    if (!f) return 0;
    for (int c = 0; c < f->n && n < max; c++) {
      int idx = f->ini + c, repetido = 0;
      const CatItem *it = idx >= 0 && idx < cat_n() ? cat_item(idx) : NULL;
      if (!it) continue;
      for (int k = 0; k < n; k++) {
        const CatItem *antes = cat_item(indicesCat[k]);
        if (antes && !strcmp(antes->imdb, it->imdb) && !strcmp(antes->tipo, it->tipo)) {
          repetido = 1; break;
        }
      }
      if (!repetido) indicesCat[n++] = idx;
    }
  }
  return n;
}

void cf_definir_perfil(int p) {
  pthread_mutex_lock(&cfTrava);
  if (p != cfPerfil) {
    if (!cfCarregar(p)) { cfPerfil = -1; cfN = 0; }
    cfRev++;
  }
  pthread_mutex_unlock(&cfTrava);
}

void cf_esquecer(void) {
  pthread_mutex_lock(&cfTrava);
  cfN = 0;
  cfPerfil = perfis_ativo();
  cfRev++;
  char nome[64];
  for (int p = 1; p <= 16; p++) {
    cfNome(nome, sizeof nome, p);
    dados_apagar(nome);
  }
  pthread_mutex_unlock(&cfTrava);
}

// --- ocultar / mover pela chave ---------------------------------------------
int homefil_indice(const char *chave) {
  int i, n = fil_n();
  if (!chave || !chave[0]) return -1;
  for (i = 0; i < n; i++) if (!strcmp(fil_chave(i), chave)) return i;
  return -1;
}
int homefil_ocultar(const char *chave) {
  int i = homefil_indice(chave);
  if (i < 0) return 0;
  return fil_remover(i);
}
int homefil_mover(const char *chave, int dir) {
  int i = homefil_indice(chave), j;
  if (i < 0) return 0;
  j = fil_mover(i, dir);
  return j != i;
}

// --- de onde vem a fileira ---------------------------------------------------
int homefil_origem(const char *chave, int trakt, int simkl, const char *partes[3]) {
  int n = 0, cw;
  if (!chave) return 0;
  cw = !strcmp(chave, "continue_watching");
  if (!cw && strcmp(chave, "upcoming_section")) return 0;
  if (trakt) partes[n++] = "Trakt";
  if (simkl) partes[n++] = "Simkl";
  if (cw) partes[n++] = "Este aparelho";
  return n;
}
