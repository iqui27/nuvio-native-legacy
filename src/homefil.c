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
  char nome[64], *txt, *s, *fim;
  DadosLerEstado estado;
  ovPerfil = -1;
  ovN = 0;
  ovNome(nome, sizeof nome, p);
  txt = dados_ler_estado(nome, &estado);
  if (estado != DADOS_LER_ERRO) ovPerfil = p;
  // Sem arquivo proprio, o ovPerfil > 1 nao herda nada: a marca e um gosto tao
  // simples que prefere nascer desligada a arrastar a do outro ovPerfil. O
  // ovPerfil 1 usa o arquivo sem sufixo — o mesmo trato de fileirasui.txt.
  if (!txt) return;
  s = txt;
  while (*s && ovN < OV_MAX) {
    size_t n;
    while (*s == '\n' || *s == '\r') s++;
    fim = strchr(s, '\n');
    n = fim ? (size_t)(fim - s) : strlen(s);
    while (n && (s[n - 1] == '\r')) n--;
    if (n >= OV_CHAVE) n = OV_CHAVE - 1;
    if (n) {
      memcpy(ovChaves[ovN], s, n);
      ovChaves[ovN][n] = 0;
      ovN++;
    }
    if (!fim) break;
    s = fim + 1;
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

static void ovGravar(void) {
  char nome[64];
  char buf[OV_MAX * (OV_CHAVE + 1)] = "";
  size_t uso = 0;
  int i;
  ovNome(nome, sizeof nome, ovPerfil);
  for (i = 0; i < ovN; i++)
    uso += (size_t)snprintf(buf + uso, sizeof buf - uso, "%s\n", ovChaves[i]);
  dados_gravar(nome, buf);
}

int ov_alternar(const char *chave) {
  int i, ligar = 1;
  if (!chave || !chave[0] || !ovGarantir()) return 0;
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
  ovRev++;
  ovGravar();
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
  char id[96];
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

static void cfCarregar(int p) {
  char nome[64], *txt, *s;
  DadosLerEstado estado;
  cfPerfil = -1;
  cfN = 0;
  cfNome(nome, sizeof nome, p);
  txt = dados_ler_estado(nome, &estado);
  if (estado != DADOS_LER_ERRO) cfPerfil = p;
  if (!txt) return;
  s = txt;
  while (*s && cfN < CF_MAX) {
    char *tab, *fim;
    size_t nId, nTi;
    while (*s == '\n' || *s == '\r') s++;
    if (!*s) break;
    fim = strchr(s, '\n');
    if (!fim) fim = s + strlen(s);
    tab = strchr(s, '\t');
    if (tab && tab < fim) {
      nId = (size_t)(tab - s);
      nTi = (size_t)(fim - tab - 1);
      while (nTi && (tab[1 + nTi - 1] == '\r')) nTi--;
    } else {
      nId = (size_t)(fim - s);
      nTi = 0;
    }
    if (nId >= sizeof cfFixas[0].id) nId = sizeof cfFixas[0].id - 1;
    if (nTi >= sizeof cfFixas[0].titulo) nTi = sizeof cfFixas[0].titulo - 1;
    if (nId) {
      memcpy(cfFixas[cfN].id, s, nId); cfFixas[cfN].id[nId] = 0;
      memcpy(cfFixas[cfN].titulo, tab ? tab + 1 : "", nTi); cfFixas[cfN].titulo[nTi] = 0;
      cfN++;
    }
    s = *fim ? fim + 1 : fim;
  }
  free(txt);
}

static int cfGarantir(void) {
  int p = perfis_ativo();
  if (cfPerfil != p) cfCarregar(p);
  return cfPerfil == perfis_ativo();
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

int cf_reconciliar_prefixo(const char *prefixo, const char *const *antes,
                            const char *const *depois, int n,
                            DadosPersistir persistir, void *contexto) {
  size_t plen = strlen(prefixo);
  int mudou = 0, w = 0;
  pthread_mutex_lock(&cfTrava);
  if (!cfGarantir()) { pthread_mutex_unlock(&cfTrava); return 0; }
  CfFixa fixasAntes[CF_MAX];
  int totalAntes = cfN;
  memcpy(fixasAntes, cfFixas, sizeof fixasAntes);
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
  char nome[64], buf[CF_TXT_MAX];
  DadosGravacao gravacao = { nome, buf };
  if (mudou) {
    cfN = w;
    cfNome(nome, sizeof nome, cfPerfil);
    cfSerializar(buf, sizeof buf);
  }
  int ok = persistir(contexto, mudou ? &gravacao : NULL);
  if (mudou && ok) cfRev++;
  if (!ok && mudou) {
    cfN = totalAntes;
    memcpy(cfFixas, fixasAntes, sizeof cfFixas);
  }
  pthread_mutex_unlock(&cfTrava);
  return ok;
}

int cf_fixada(const char *pastaId) {
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  int fixada = cfIndice(pastaId) >= 0;
  pthread_mutex_unlock(&cfTrava);
  return fixada;
}

int cf_alternar(const ColFolder *pasta) {
  int i, ligar = 1;
  CfFixa removida;
  if (!pasta || !pasta->id[0]) return 0;
  pthread_mutex_lock(&cfTrava);
  if (!cfGarantir()) { pthread_mutex_unlock(&cfTrava); return 0; }
  i = cfIndice(pasta->id);
  if (i >= 0) {
    removida = cfFixas[i];
    cfN--;
    if (i < cfN) memmove(&cfFixas[i], &cfFixas[i + 1], (size_t)(cfN - i) * sizeof *cfFixas);
    ligar = 0;
  } else {
    if (cfN >= CF_MAX) { pthread_mutex_unlock(&cfTrava); return 0; }
    snprintf(cfFixas[cfN].id, sizeof cfFixas[cfN].id, "%s", pasta->id);
    snprintf(cfFixas[cfN].titulo, sizeof cfFixas[cfN].titulo, "%s", pasta->title);
    cfN++;
  }
  if (!cfGravar()) {
    if (ligar) cfN--;
    else {
      if (i < cfN) memmove(&cfFixas[i + 1], &cfFixas[i], (size_t)(cfN - i) * sizeof *cfFixas);
      cfFixas[i] = removida;
      cfN++;
    }
    pthread_mutex_unlock(&cfTrava);
    return 0;
  }
  cfRev++;
  pthread_mutex_unlock(&cfTrava);
  if (ligar) {
    char chave[sizeof CF_PREFIXO + sizeof pasta->id];
    snprintf(chave, sizeof chave, "%s%s", CF_PREFIXO, pasta->id);
    if (fil_oculta(chave)) fil_alternar(homefil_indice(chave));
  }
  printf("[colfixada] %s %s\n", ligar ? "fixada" : "desafixada", pasta->id);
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

static const ColFolder *cfBuscarPasta(const char *id) {
  if (!id[0]) return NULL;
  for (int k = 0, n = col_n(); k < n; k++) {
    const ColFolder *f = col_folder(k);
    if (f && !strcmp(f->id, id)) return f;
  }
  return NULL;
}

const ColFolder *cf_pasta(int i) {
  CfFixa fixa = cfCopiar(i);
  return cfBuscarPasta(fixa.id);
}

void cf_titulo(int i, char *dst, unsigned tam) {
  CfFixa fixa = cfCopiar(i);
  const ColFolder *f = cfBuscarPasta(fixa.id);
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
  if (p != cfPerfil) { cfCarregar(p); cfRev++; }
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
  fil_remover(i);
  return 1;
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
