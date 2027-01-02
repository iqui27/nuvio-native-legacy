// Salvar na ilha — ver ilhasalvar.h.
#include "ilhasalvar.h"
#include "sessao.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "ilhaobra.h"
#include "ajustes.h"
#include "atividade.h"
#include "dados.h"
#include "descoberta.h"
#include "idioma.h"
#include "layout.h"
#include "salvos.h"
#include "simkl.h"
#include "simklauth.h"
#include "trakt.h"
#include "usbvideos.h"
#include "sha256.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ARQ_PERGUNTADO           "salvar-perguntado.txt"
#define ARQ_PENDENTE             "salvar-pendente.txt"
#define ARQ_FILA_REMOTA          "salvar-fila-remota.txt"
#define ARQ_ANTIGO               "salvos-intro.txt"   // o explicador de salvosintro.c
#define CHAVE_ONDE               "salvar:onde"
#define ILHASALVAR_LIMITE_PERFIL SALVOS_MAX
#define ILHASALVAR_LIMITE_TOTAL  8192
#define REMOTA_TENTATIVAS_SESSAO 5

enum {
  OP_NENHUMA = 0,
  OP_PENDENTE = 1,
  OP_CONFIRMADA = 2,
  OP_FALHA = 3
};

extern int trakt_watchlist_tipo(const char *imdb, const char *tipo, int adicionar);
extern int trakt_operacao_estado(int tipo);

typedef struct {
  int perfil;
  char id[24];
  char tipo[8];
} PendenteItem;

typedef struct {
  PendenteItem *v;
  int n;
  int cap;
  int temLegado;
} PendenteLista;

typedef struct {
  int perfil;
  char id[24];
  char tipo[8];
  int destino;
  int adicionar;
  int tentativas;
  char conta[65];
  uint64_t autoria;
} RemotoItem;

typedef struct {
  int ativo;
  int perfil;
  int destino;
  int adicionar;
  int cancelado;
  char id[24];
  char conta[65];
} RemotoEmVoo;

static int perguntaAberta;
static Uint32 perguntaDesde;
static int opcao[3];            // AJ_SALVOS_* de cada botao, na ordem em que saem
static int nOpcao;
static CatItem pendente;
static int pendenteEntrar;

static RemotoItem *filaRemota;
static int nFilaRemota;
static int capFilaRemota;
static int filaRemotaCarregada;
static RemotoEmVoo emVoo;
static int remotaEspera;
static Uint32 remotaEsperaMs;
static Uint32 remotaDesdeMs;

int ilhasalvar_pergunta_aberta(void) { return perguntaAberta; }

static int perfilAtual(void) {
  int p = salvos_perfil_atual();
  return p >= 1 ? p : 1;
}

static void limparPergunta(void) {
  perguntaAberta = pendenteEntrar = nOpcao = 0;
  perguntaDesde = 0;
  memset(opcao, 0, sizeof opcao);
  memset(&pendente, 0, sizeof pendente);
}

static void limparSessaoRemota(void) {
  free(filaRemota);
  filaRemota = NULL;
  nFilaRemota = capFilaRemota = 0;
  filaRemotaCarregada = 0;
  memset(&emVoo, 0, sizeof emVoo);
  remotaEspera = 0;
  remotaEsperaMs = 0;
  remotaDesdeMs = 0;
}

static const char *tipoDeItem(const CatItem *ci) {
  if (!ci) return "movie";
  return (!strcmp(ci->tipo, "series") || strchr(ci->imdb, ':')) ? "series" : "movie";
}

static const char *normalizarTipo(const char *tipo, const char *id) {
  if (tipo && !strcmp(tipo, "series")) return "series";
  if (id && strchr(id, ':')) return "series";
  return "movie";
}

static void assinaturaSha256(const char *segredo, char out[65]) {
  Sha s;
  unsigned char dig[32];
  sha_ini(&s);
  sha_add(&s, (const unsigned char *)segredo, strlen(segredo));
  sha_fim(&s, dig);
  hex(dig, 32, out);
  memset(dig, 0, sizeof dig);
  memset(&s, 0, sizeof s);
}

static int contaAssinatura(int destino, char out[65]) {
  out[0] = 0;
  if (destino == AJ_SALVOS_TRAKT) {
    return trakt_conta_assinatura(out);
  }
  if (destino == AJ_SALVOS_SIMKL) {
    char token[400] = {0};
    simklauth_credencial_copiar(token, sizeof token);
    if (token[0]) assinaturaSha256(token, out);
    memset(token, 0, sizeof token);
    return out[0] != 0;
  }
  return 0;
}

static int contaRemotoConfere(int destino, const char *conta) {
  char atual[65];
  return conta && conta[0] && contaAssinatura(destino, atual) && !strcmp(atual, conta);
}

// Autoria local de uma intencao de adicao. O numero nao sai desta sessao nem
// vai ao provedor: ele so amarra a resposta `added` a fila que a pessoa criou.
// Retry da mesma linha reusa o numero; uma intencao nova o substitui.
typedef struct {
  int usado;
  int perfil;
  int destino;
  char id[24];
  char tipo[8];
  char conta[65];
  uint64_t autoria;
} AutoriaRegistro;
static AutoriaRegistro autoriaReg[32];
static int autoriaRodizio;
static uint64_t autoriaProxima;

static uint64_t autoriaNova(void) {
  if (!++autoriaProxima) ++autoriaProxima;
  return autoriaProxima;
}

static int autoriaMesma(const AutoriaRegistro *a, int perfil, int destino,
                        const char *id, const char *tipo, const char *conta) {
  return a->usado && a->perfil == perfil && a->destino == destino &&
         salvos_mesmo_titulo(a->id, id) && !strcmp(a->tipo, tipo) &&
         !strcmp(a->conta, conta);
}

static void autoriaRegistrar(int perfil, int destino, const char *id,
                             const char *tipo, const char *conta, uint64_t autoria) {
  int livre = -1;
  char idLimpo[24];
  if (!id || !id[0] || !tipo || !conta || !conta[0] || !autoria) return;
  salvos_id_titulo(id, idLimpo, sizeof idLimpo);
  for (int i = 0; i < 32; i++) {
    if (autoriaMesma(&autoriaReg[i], perfil, destino, idLimpo, tipo, conta)) {
      livre = i;
      break;
    }
    if (livre < 0 && !autoriaReg[i].usado) livre = i;
  }
  if (livre < 0) {
    livre = autoriaRodizio++ % 32;
  }
  memset(&autoriaReg[livre], 0, sizeof autoriaReg[livre]);
  autoriaReg[livre].usado = 1;
  autoriaReg[livre].perfil = perfil;
  autoriaReg[livre].destino = destino;
  snprintf(autoriaReg[livre].id, sizeof autoriaReg[livre].id, "%s", idLimpo);
  snprintf(autoriaReg[livre].tipo, sizeof autoriaReg[livre].tipo, "%s", tipo);
  snprintf(autoriaReg[livre].conta, sizeof autoriaReg[livre].conta, "%s", conta);
  autoriaReg[livre].autoria = autoria;
}

static uint64_t autoriaBuscar(int perfil, int destino, const char *id,
                              const char *tipo, const char *conta) {
  if (!id || !tipo || !conta) return 0;
  for (int i = 0; i < 32; i++)
    if (autoriaMesma(&autoriaReg[i], perfil, destino, id, tipo, conta))
      return autoriaReg[i].autoria;
  return 0;
}

static void autoriaInvalidar(int perfil, int destino, const char *id,
                             const char *tipo, const char *conta) {
  if (!id || !tipo || !conta) return;
  for (int i = 0; i < 32; i++)
    if (autoriaMesma(&autoriaReg[i], perfil, destino, id, tipo, conta))
      memset(&autoriaReg[i], 0, sizeof autoriaReg[i]);
}

static void filaRemotaGarantirCarregada(void);
static int filaRemotaGravar(void);

// Reassinatura permitida SOMENTE depois de uma renovacao OAuth comprovada pelo
// provedor. Ela nao decide identidade: quem chama ja provou continuidade com o
// refresh token. Qualquer item sem assinatura ou com hash divergente fica de
// fora, porque ai o vinculo e incerto.
static int reassinarHashes(int perfil, int destino, char antiga[65], char nova[65]);
int ilhasalvar_remoto_reassinar_renovacao(int perfil, int destino,
                                          const char *credencialAntiga,
                                          const char *credencialNova) {
  char antiga[65] = {0}, nova[65] = {0};
  int r;
  if (perfil <= 0 || (destino != AJ_SALVOS_TRAKT && destino != AJ_SALVOS_SIMKL) ||
      !credencialAntiga || !credencialAntiga[0] || !credencialNova || !credencialNova[0])
    return 0;
  assinaturaSha256(credencialAntiga, antiga);
  assinaturaSha256(credencialNova, nova);
  r = reassinarHashes(perfil, destino, antiga, nova);
  memset(antiga, 0, sizeof antiga);
  memset(nova, 0, sizeof nova);
  return r;
}

// Variante por hash: a prova duravel da renovacao guarda so as assinaturas
// (nao-secretas — sao as mesmas que a fila ja persiste), nunca a credencial.
int ilhasalvar_remoto_reassinar_hashes(int perfil, int destino,
                                       const char antigaHex[65], const char novaHex[65]) {
  char antiga[65] = {0}, nova[65] = {0};
  int r;
  if (!antigaHex || !novaHex) return 0;
  snprintf(antiga, sizeof antiga, "%s", antigaHex);
  snprintf(nova, sizeof nova, "%s", novaHex);
  r = reassinarHashes(perfil, destino, antiga, nova);
  memset(antiga, 0, sizeof antiga);
  memset(nova, 0, sizeof nova);
  return r;
}

// Grava a fila como ela ficaria com a migracao, sem publicar essa migracao na
// memoria. So depois de uma gravacao bem-sucedida reassinarHashes aplica a
// mesma troca ao estado vivo; se o disco falhar, a assinatura antiga continua
// visivel para a proxima tentativa.
static int filaRemotaGravarReassinada(int perfil, int destino,
                                      const char antiga[65], const char nova[65]) {
  size_t cap, us = 0;
  char *buf;
  int ok;
  if (!dados_dir()[0]) return 1;
  if (nFilaRemota <= 0) return 1;
  cap = (size_t)nFilaRemota * 136u + 32u;
  buf = (char *)malloc(cap);
  if (!buf) return 0;
  for (int i = 0; i < nFilaRemota; i++) {
    const char *conta = filaRemota[i].conta;
    int k;
    if (filaRemota[i].perfil == perfil && filaRemota[i].destino == destino &&
        !strcmp(conta, antiga))
      conta = nova;
    k = snprintf(buf + us, cap - us, "%d\t%d\t%s\t%s\t%d\t%s\n",
                 filaRemota[i].perfil, filaRemota[i].destino,
                 filaRemota[i].id, filaRemota[i].tipo,
                 filaRemota[i].adicionar, conta);
    if (k <= 0 || (size_t)k >= cap - us) {
      free(buf);
      return 0;
    }
    us += (size_t)k;
  }
  buf[us] = 0;
  ok = dados_gravar(ARQ_FILA_REMOTA, buf);
  free(buf);
  return ok;
}

static int reassinarHashes(int perfil, int destino, char antiga[65], char nova[65]) {
  int migrados = 0;
  if (perfil <= 0 || (destino != AJ_SALVOS_TRAKT && destino != AJ_SALVOS_SIMKL) ||
      !antiga[0] || !nova[0])
    return 0;
  if (!strcmp(antiga, nova)) {
    memset(antiga, 0, 65);
    memset(nova, 0, 65);
    return 0;
  }
  filaRemotaGarantirCarregada();
  if (!filaRemotaGravarReassinada(perfil, destino, antiga, nova)) {
    memset(antiga, 0, 65);
    memset(nova, 0, 65);
    return -1;
  }
  if (emVoo.ativo && emVoo.perfil == perfil && emVoo.destino == destino &&
      !strcmp(emVoo.conta, antiga)) {
    snprintf(emVoo.conta, sizeof emVoo.conta, "%s", nova);
    migrados++;
  }
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil && filaRemota[i].destino == destino &&
        !strcmp(filaRemota[i].conta, antiga)) {
      snprintf(filaRemota[i].conta, sizeof filaRemota[i].conta, "%s", nova);
      migrados++;
    }
  }
  memset(antiga, 0, 65);
  memset(nova, 0, 65);
  return migrados;
}

static int parsePerfilTab(const char *s) {
  char *endp = NULL;
  long p;
  if (!s || !s[0]) return -1;
  p = strtol(s, &endp, 10);
  if (!endp || *endp != 0 || p < 1 || p > 1024) return -1;
  return (int)p;
}

static void pendenteListaZerar(PendenteLista *l) {
  if (!l) return;
  free(l->v);
  memset(l, 0, sizeof *l);
}

static int pendenteListaAdd(PendenteLista *l, int perfil, const char *id, const char *tipo) {
  char idLimpo[24];
  const char *tp;
  int nPerfil = 0;
  if (!l || perfil < 1 || !id || !id[0]) return 0;
  salvos_id_titulo(id, idLimpo, sizeof idLimpo);
  if (!idLimpo[0]) return 0;
  tp = normalizarTipo(tipo, id);
  for (int i = 0; i < l->n; i++) {
    if (l->v[i].perfil == perfil) {
      if (salvos_mesmo_titulo(l->v[i].id, idLimpo)) {
        snprintf(l->v[i].tipo, sizeof l->v[i].tipo, "%s", tp);
        return 1;
      }
      nPerfil++;
    }
  }
  if (nPerfil >= ILHASALVAR_LIMITE_PERFIL || l->n >= ILHASALVAR_LIMITE_TOTAL) return 0;
  if (l->n >= l->cap) {
    int novoCap = l->cap > 0 ? l->cap * 2 : 32;
    if (novoCap > ILHASALVAR_LIMITE_TOTAL) novoCap = ILHASALVAR_LIMITE_TOTAL;
    if (novoCap <= l->n) return 0;
    PendenteItem *nv = (PendenteItem *)realloc(l->v, sizeof *nv * (size_t)novoCap);
    if (!nv) return 0;
    l->v = nv;
    l->cap = novoCap;
  }
  memset(&l->v[l->n], 0, sizeof l->v[l->n]);
  l->v[l->n].perfil = perfil;
  snprintf(l->v[l->n].id, sizeof l->v[l->n].id, "%s", idLimpo);
  snprintf(l->v[l->n].tipo, sizeof l->v[l->n].tipo, "%s", tp);
  l->n++;
  return 1;
}

static void pendenteLer(PendenteLista *l) {
  char *b = dados_ler(ARQ_PENDENTE);
  memset(l, 0, sizeof *l);
  if (!b) return;
  for (char *lin = b, *prox; lin && *lin; lin = prox) {
    char *fim = strchr(lin, '\n');
    prox = fim ? fim + 1 : NULL;
    if (fim) *fim = 0;
    size_t k = strlen(lin);
    if (k > 0 && lin[k - 1] == '\r') lin[k - 1] = 0;
    if (!lin[0]) continue;
    char *t1 = strchr(lin, '\t');
    if (!t1) {
      l->temLegado = 1;
      continue;
    }
    *t1++ = 0;
    int p = parsePerfilTab(lin);
    if (p < 1) continue;
    char *t2 = strchr(t1, '\t');
    const char *rawTipo = "movie";
    if (t2) {
      *t2++ = 0;
      if (!strcmp(t2, "series")) rawTipo = "series";
    }
    pendenteListaAdd(l, p, t1, rawTipo);
  }
  free(b);
}

static int pendenteGravar(const PendenteLista *l) {
  if (!dados_dir()[0]) return 1;
  if (!l || l->n <= 0) {
    dados_apagar(ARQ_PENDENTE);
    return 1;
  }
  size_t cap = (size_t)l->n * 48u + 32u;
  char *buf = (char *)malloc(cap);
  size_t us = 0;
  int ok;
  if (!buf) return 0;
  for (int i = 0; i < l->n; i++) {
    int k = snprintf(buf + us, cap - us, "%d\t%s\t%s\n",
                     l->v[i].perfil, l->v[i].id, l->v[i].tipo);
    if (k <= 0 || (size_t)k >= cap - us) {
      free(buf);
      return 0;
    }
    us += (size_t)k;
  }
  buf[us] = 0;
  ok = dados_gravar(ARQ_PENDENTE, buf);
  free(buf);
  return ok;
}

static void pendenteRegistrar(const CatItem *ci) {
  PendenteLista lista;
  if (!ci || !ci->imdb[0] || !dados_dir()[0]) return;
  pendenteLer(&lista);
  if (pendenteListaAdd(&lista, perfilAtual(), ci->imdb, tipoDeItem(ci)))
    pendenteGravar(&lista);
  pendenteListaZerar(&lista);
}

static void pendenteRemover(const CatItem *ci) {
  PendenteLista lista;
  int novoN = 0, perfil = perfilAtual();
  if (!ci || !ci->imdb[0] || !dados_dir()[0]) return;
  pendenteLer(&lista);
  for (int i = 0; i < lista.n; i++) {
    if (lista.v[i].perfil == perfil && salvos_mesmo_titulo(lista.v[i].id, ci->imdb)) continue;
    lista.v[novoN++] = lista.v[i];
  }
  if (novoN != lista.n) {
    lista.n = novoN;
    pendenteGravar(&lista);
  }
  pendenteListaZerar(&lista);
}

static int idAceitoRemoto(const char *id, int destino) {
  if (!id || !id[0]) return 0;
  if (destino == AJ_SALVOS_TRAKT) return id[0] == 't';
  if (destino == AJ_SALVOS_SIMKL) {
    int i;
    if (id[0] != 't' || id[1] != 't' || !id[2]) return 0;
    for (i = 2; id[i] && id[i] != ':'; i++)
      if (id[i] < '0' || id[i] > '9') return 0;
    return i < 20;
  }
  return 0;
}

static int acharFilaRemota(int perfil, int destino, const char *id, int adicionar) {
  if (!id || !id[0]) return -1;
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil &&
        filaRemota[i].destino == destino &&
        filaRemota[i].adicionar == adicionar &&
        salvos_mesmo_titulo(filaRemota[i].id, id))
      return i;
  }
  return -1;
}

static void removerFilaRemotaIdx(int idx) {
  if (idx < 0 || idx >= nFilaRemota) return;
  if (idx + 1 < nFilaRemota)
    memmove(&filaRemota[idx], &filaRemota[idx + 1],
            sizeof filaRemota[0] * (size_t)(nFilaRemota - idx - 1));
  nFilaRemota--;
}

static int filaIdxEmVoo(int idx) {
  return idx >= 0 && idx < nFilaRemota && emVoo.ativo &&
         filaRemota[idx].perfil == emVoo.perfil &&
         filaRemota[idx].destino == emVoo.destino &&
         filaRemota[idx].adicionar == emVoo.adicionar &&
         salvos_mesmo_titulo(filaRemota[idx].id, emVoo.id);
}

static int enfileirarRemotoAssinado(int perfil, const char *id, const char *tipo,
                                    int destino, int adicionar, int resetTentativas,
                                    const char *conta, uint64_t autoria) {
  char idLimpo[24];
  const char *tp;
  int nPerfil = 0;
  if (perfil < 1 || !id || !id[0]) return 0;
  salvos_id_titulo(id, idLimpo, sizeof idLimpo);
  if (!idAceitoRemoto(idLimpo, destino)) return 0;
  tp = normalizarTipo(tipo, id);
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil) {
      if (filaRemota[i].destino == destino && salvos_mesmo_titulo(filaRemota[i].id, idLimpo) &&
          !strcmp(filaRemota[i].conta, conta ? conta : "")) {
        if (filaIdxEmVoo(i)) {
          nPerfil++;
          continue;
        }
        snprintf(filaRemota[i].tipo, sizeof filaRemota[i].tipo, "%s", tp);
        filaRemota[i].adicionar = !!adicionar;
        snprintf(filaRemota[i].conta, sizeof filaRemota[i].conta, "%s", conta ? conta : "");
        filaRemota[i].autoria = autoria;
        if (resetTentativas) filaRemota[i].tentativas = 0;
        return 1;
      }
      nPerfil++;
    }
  }
  if (nPerfil >= ILHASALVAR_LIMITE_PERFIL || nFilaRemota >= ILHASALVAR_LIMITE_TOTAL) return 0;
  if (nFilaRemota >= capFilaRemota) {
    int novoCap = capFilaRemota > 0 ? capFilaRemota * 2 : 32;
    if (novoCap > ILHASALVAR_LIMITE_TOTAL) novoCap = ILHASALVAR_LIMITE_TOTAL;
    if (novoCap <= nFilaRemota) return 0;
    RemotoItem *nv = (RemotoItem *)realloc(filaRemota, sizeof *nv * (size_t)novoCap);
    if (!nv) return 0;
    filaRemota = nv;
    capFilaRemota = novoCap;
  }
  memset(&filaRemota[nFilaRemota], 0, sizeof filaRemota[nFilaRemota]);
  filaRemota[nFilaRemota].perfil = perfil;
  snprintf(filaRemota[nFilaRemota].id, sizeof filaRemota[nFilaRemota].id, "%s", idLimpo);
  snprintf(filaRemota[nFilaRemota].tipo, sizeof filaRemota[nFilaRemota].tipo, "%s", tp);
  filaRemota[nFilaRemota].destino = destino;
  filaRemota[nFilaRemota].adicionar = !!adicionar;
  snprintf(filaRemota[nFilaRemota].conta, sizeof filaRemota[nFilaRemota].conta, "%s", conta ? conta : "");
  filaRemota[nFilaRemota].autoria = autoria;
  filaRemota[nFilaRemota].tentativas = 0;
  nFilaRemota++;
  return 1;
}

// Linha lida do disco: nao coalescer pares adicao/remocao do mesmo titulo.
// Eles so coexistem porque a primeira escrita estava em voo quando a pessoa
// mudou a intencao; a ordem e a unica prova local de que a remocao desfaz uma
// adicao que pode ter chegado ao provedor.
static int adicionarFilaRemotaCarregada(int perfil, const char *id, const char *tipo,
                                        int destino, int adicionar, const char *conta) {
  char idLimpo[24];
  const char *tp;
  int nPerfil = 0;
  if (perfil < 1 || !id || !id[0]) return 0;
  salvos_id_titulo(id, idLimpo, sizeof idLimpo);
  if (!idAceitoRemoto(idLimpo, destino)) return 0;
  tp = normalizarTipo(tipo, id);
  for (int i = 0; i < nFilaRemota; i++)
    if (filaRemota[i].perfil == perfil) nPerfil++;
  if (nPerfil >= ILHASALVAR_LIMITE_PERFIL || nFilaRemota >= ILHASALVAR_LIMITE_TOTAL) return 0;
  if (nFilaRemota >= capFilaRemota) {
    int novoCap = capFilaRemota > 0 ? capFilaRemota * 2 : 32;
    if (novoCap > ILHASALVAR_LIMITE_TOTAL) novoCap = ILHASALVAR_LIMITE_TOTAL;
    if (novoCap <= nFilaRemota) return 0;
    RemotoItem *nv = (RemotoItem *)realloc(filaRemota, sizeof *nv * (size_t)novoCap);
    if (!nv) return 0;
    filaRemota = nv;
    capFilaRemota = novoCap;
  }
  memset(&filaRemota[nFilaRemota], 0, sizeof filaRemota[nFilaRemota]);
  filaRemota[nFilaRemota].perfil = perfil;
  snprintf(filaRemota[nFilaRemota].id, sizeof filaRemota[nFilaRemota].id, "%s", idLimpo);
  snprintf(filaRemota[nFilaRemota].tipo, sizeof filaRemota[nFilaRemota].tipo, "%s", tp);
  filaRemota[nFilaRemota].destino = destino;
  filaRemota[nFilaRemota].adicionar = !!adicionar;
  snprintf(filaRemota[nFilaRemota].conta, sizeof filaRemota[nFilaRemota].conta, "%s", conta ? conta : "");
  filaRemota[nFilaRemota].tentativas = 0;
  nFilaRemota++;
  return 1;
}

static int enfileirarRemoto(int perfil, const char *id, const char *tipo,
                            int destino, int adicionar, int resetTentativas) {
  char conta[65];
  uint64_t autoria = 0;
  const char *tp;
  int ok;
  if (!contaAssinatura(destino, conta)) return 0;
  tp = normalizarTipo(tipo, id);
  if (adicionar && resetTentativas) {
    // Uma intencao nova nunca herda o registro de uma operacao anterior. Se a
    // fila nao aceitar a escrita, o aviso tambem fica sem prova reutilizavel.
    autoriaInvalidar(perfil, destino, id, tp, conta);
    autoria = autoriaNova();
  }
  ok = enfileirarRemotoAssinado(perfil, id, tipo, destino, adicionar,
                                resetTentativas, conta, autoria);
  if (ok) {
    if (autoria) autoriaRegistrar(perfil, destino, id, tp, conta, autoria);
    else if (!adicionar) autoriaInvalidar(perfil, destino, id, tp, conta);
  }
  // Uma acao nova da pessoa substitui a intencao; nao faz sentido deixar o
  // backoff da versao anterior esconder essa decisao ate o temporizador abrir.
  if (ok && resetTentativas) { remotaEspera = 0; remotaEsperaMs = 0; }
  return ok;
}

static void filaRemotaGarantirCarregada(void) {
  char *b;
  if (filaRemotaCarregada) return;
  filaRemotaCarregada = 1;
  b = dados_ler(ARQ_FILA_REMOTA);
  if (!b) return;
  for (char *lin = b, *prox; lin && *lin; lin = prox) {
    char *fim = strchr(lin, '\n');
    prox = fim ? fim + 1 : NULL;
    if (fim) *fim = 0;
    size_t k = strlen(lin);
    if (k > 0 && lin[k - 1] == '\r') lin[k - 1] = 0;
    if (!lin[0]) continue;
    char *t1 = strchr(lin, '\t');
    if (!t1) continue;
    *t1++ = 0;
    int p = parsePerfilTab(lin);
    if (p < 1) continue;
    char *t2 = strchr(t1, '\t');
    if (!t2) continue;
    *t2++ = 0;
    char *endd = NULL;
    long d = strtol(t1, &endd, 10);
    if (!t1[0] || !endd || *endd != 0 || (d != AJ_SALVOS_TRAKT && d != AJ_SALVOS_SIMKL)) continue;
    char *t3 = strchr(t2, '\t');
    const char *rawTipo = "movie";
    int adicionar = 1;
    char conta[65] = {0};
    if (t3) {
      *t3++ = 0;
      char *t4 = strchr(t3, '\t');
      if (t4) {
        *t4++ = 0;
        char *t5 = strchr(t4, '\t');
        if (t5) {
          char *endc = NULL;
          long a;
          *t5++ = 0;
          a = strtol(t4, &endc, 10);
          if (endc && *endc == 0 && (a == 0 || a == 1) && strlen(t5) == 64) {
            adicionar = (int)a;
            snprintf(conta, sizeof conta, "%s", t5);
          }
        }
      }
      if (!strcmp(t3, "series")) rawTipo = "series";
    }
    adicionarFilaRemotaCarregada(p, t2, rawTipo, (int)d, adicionar, conta);
  }
  free(b);
}

static int filaRemotaGravar(void) {
  if (!dados_dir()[0]) return 1;
  if (nFilaRemota <= 0) {
    dados_apagar(ARQ_FILA_REMOTA);
    return 1;
  }
  size_t cap = (size_t)nFilaRemota * 136u + 32u;
  char *buf = (char *)malloc(cap);
  size_t us = 0;
  int ok;
  if (!buf) return 0;
  for (int i = 0; i < nFilaRemota; i++) {
    int k = snprintf(buf + us, cap - us, "%d\t%d\t%s\t%s\t%d\t%s\n",
                     filaRemota[i].perfil, filaRemota[i].destino,
                     filaRemota[i].id, filaRemota[i].tipo,
                     filaRemota[i].adicionar, filaRemota[i].conta);
    if (k <= 0 || (size_t)k >= cap - us) {
      free(buf);
      return 0;
    }
    us += (size_t)k;
  }
  buf[us] = 0;
  ok = dados_gravar(ARQ_FILA_REMOTA, buf);
  free(buf);
  return ok;
}

static void removerFilaRemota(int perfil, const char *imdb) {
  int novoN = 0;
  if (!imdb || !imdb[0]) return;
  filaRemotaGarantirCarregada();
  if (emVoo.ativo && emVoo.perfil == perfil && emVoo.adicionar &&
      salvos_mesmo_titulo(emVoo.id, imdb))
    emVoo.cancelado = 1;
  for (int i = 0; i < nFilaRemota; i++) {
    if (filaRemota[i].perfil == perfil && filaRemota[i].adicionar &&
        salvos_mesmo_titulo(filaRemota[i].id, imdb) && !filaIdxEmVoo(i))
      continue;
    filaRemota[novoN++] = filaRemota[i];
  }
  if (novoN != nFilaRemota) {
    nFilaRemota = novoN;
    filaRemotaGravar();
  }
}

static int estadoRemoto(int destino) {
  if (destino == AJ_SALVOS_TRAKT) return trakt_operacao_estado(1);
  if (destino == AJ_SALVOS_SIMKL) return simkl_lista_estado();
  return OP_NENHUMA;
}

static int provedorAtivo(int destino) {
  if (destino == AJ_SALVOS_TRAKT) return trakt_ativo();
  if (destino == AJ_SALVOS_SIMKL) return simkl_ativo();
  return 0;
}

static int provedorUtilizavel(int destino) {
  if (!provedorAtivo(destino)) return 0;
  if (destino == AJ_SALVOS_TRAKT &&
      (trakt_sessao_e_morta() || trakt_recusada())) return 0;
  return 1;
}

static Uint32 backoffParaTentativas(int tentativas) {
  int shift = tentativas - 1;
  if (shift < 0) shift = 0;
  if (shift > 4) shift = 4;
  return 200u << shift;
}


static int contaRemotoPresente(int destino) {
  char atual[65];
  return contaAssinatura(destino, atual);
}

static void marcarCatalogoItem(const char *imdb, int entrar, int destino) {
  if (!imdb || !imdb[0]) return;
  cat_definir_na_lista_imdb(imdb, entrar);
  if (entrar) {
    if (destino == AJ_SALVOS_TRAKT && trakt_ativo()) cat_marcar_fonte_imdb(imdb, CAT_FONTE_TRAKT);
    else if (destino == AJ_SALVOS_SIMKL && simkl_ativo()) cat_marcar_fonte_imdb(imdb, CAT_FONTE_SIMKL);
  }
}

static int remotoProntoParaTentar(const RemotoItem *r) {
  if (!r || !provedorUtilizavel(r->destino)) return 0;
  // Uma remocao persistida do Simkl so pode sair com prova de presenca: uma
  // leitura atual e integralmente parseada que contem o titulo, ou uma adicao
  // confirmada nesta sessao. Esperar essa prova nao e falha e nao consome
  // tentativa. Ausencia so satisfaz a remocao em leitura conclusiva (ver
  // remocaoSimklJaSatisfeita): cache pronto mas velho, truncado ou nao
  // conferido com o provedor nao autoriza descarte nem escrita destrutiva.
  if (r->destino == AJ_SALVOS_SIMKL && !r->adicionar &&
      !simkl_plantowatch_remocao_provada(r->id))
    return 0;
  return 1;
}

static int temRemocaoDepois(int idx) {
  if (idx < 0 || idx >= nFilaRemota) return 0;
  for (int j = idx + 1; j < nFilaRemota; j++)
    if (filaRemota[j].perfil == filaRemota[idx].perfil &&
        filaRemota[j].destino == filaRemota[idx].destino &&
        !filaRemota[j].adicionar &&
        salvos_mesmo_titulo(filaRemota[j].id, filaRemota[idx].id))
      return 1;
  return 0;
}

// Pares adicao/remocao que sobrevivem ao reinicio representam incerteza de uma
// escrita em voo. Para o mesmo perfil, conta, provedor e titulo, uma linha mais
// nova nunca pode passar na frente da linha que prova essa incerteza; titulos,
// contas e provedores independentes continuam livres.
static int temRemotoAnteriorMesmoTitulo(int idx) {
  if (idx < 0 || idx >= nFilaRemota) return 0;
  for (int j = 0; j < idx; j++)
    if (filaRemota[j].perfil == filaRemota[idx].perfil &&
        filaRemota[j].destino == filaRemota[idx].destino &&
        !strcmp(filaRemota[j].conta, filaRemota[idx].conta) &&
        salvos_mesmo_titulo(filaRemota[j].id, filaRemota[idx].id))
      return 1;
  return 0;
}

static int remocaoSimklJaSatisfeita(const RemotoItem *r) {
  return r && r->destino == AJ_SALVOS_SIMKL && !r->adicionar &&
         provedorAtivo(r->destino) && simkl_plantowatch_conclusivo() &&
         !simkl_na_plantowatch(r->id) &&
         contaRemotoConfere(r->destino, r->conta);
}

static void drenarFilaRemota(Uint32 agora) {
  int perfil = perfilAtual();
  filaRemotaGarantirCarregada();

  if (emVoo.ativo) {
    if (emVoo.perfil != perfil) {
      memset(&emVoo, 0, sizeof emVoo);
      return;
    }
    char contaAtual[65];
    if (!contaAssinatura(emVoo.destino, contaAtual)) {
      // Sem credencial nada sai para destino incerto, mas a vaga single-flight
      // tambem nao pode ficar refem: a linha deste provedor continua persistida
      // e o outro provedor ligado pode drenar. Se a mesma credencial voltar, a
      // escrita e idempotente e sai de novo da fila.
      memset(&emVoo, 0, sizeof emVoo);
    } else if (strcmp(contaAtual, emVoo.conta)) {
      int idx = acharFilaRemota(emVoo.perfil, emVoo.destino, emVoo.id, emVoo.adicionar);
      memset(&emVoo, 0, sizeof emVoo);
      if (idx >= 0) {
        removerFilaRemotaIdx(idx);
        filaRemotaGravar();
      }
    } else {
      int st = estadoRemoto(emVoo.destino);
      if (st == OP_PENDENTE) return;
      int cancelado = emVoo.cancelado;
      int vooDest = emVoo.destino;
      char vooId[24];
      snprintf(vooId, sizeof vooId, "%s", emVoo.id);
      int idx = acharFilaRemota(emVoo.perfil, vooDest, vooId, emVoo.adicionar);
      int acao = emVoo.adicionar;
      memset(&emVoo, 0, sizeof emVoo);
      if (idx >= 0) {
        if (cancelado || st == OP_CONFIRMADA) {
          removerFilaRemotaIdx(idx);
          filaRemotaGravar();
          if (!cancelado && st == OP_CONFIRMADA && acao && salvos_tem(vooId)) {
            marcarCatalogoItem(vooId, 1, vooDest);
            desc_remontar_fileiras();
          }
        } else {
          filaRemota[idx].tentativas++;
          remotaEspera = 1;
          remotaEsperaMs = backoffParaTentativas(filaRemota[idx].tentativas);
          remotaDesdeMs = agora;
          return;
        }
      }
    }
  }

  if (remotaEspera && (Uint32)(agora - remotaDesdeMs) < remotaEsperaMs) return;
  remotaEspera = 0;
  remotaEsperaMs = 0;

  for (;;) {
    int mudou = 0;
    for (int i = 0; i < nFilaRemota; ) {
      if (filaRemota[i].perfil == perfil &&
          ((filaRemota[i].adicionar && !salvos_tem(filaRemota[i].id) &&
            !temRemocaoDepois(i)) ||
           (remocaoSimklJaSatisfeita(&filaRemota[i]) &&
            !temRemotoAnteriorMesmoTitulo(i)) ||
           !idAceitoRemoto(filaRemota[i].id, filaRemota[i].destino) ||
           0)) {
        // Conta divergente NAO entra aqui: pendencia so morre por entrega
        // confirmada, satisfacao ou id invalido — nunca porque a conta em
        // disco diverge. Falha de persistencia, queda ou re-pareamento podem
        // deixar a conta atual incerta; nesse caso o item fica SUSPENSO no
        // disco (o laco de envio ja o pula pela mesma conferencia) ate a
        // identidade ser confirmada de novo — apagar seria entregar a decisao
        // de perda a uma janela de erro.
        removerFilaRemotaIdx(i);
        mudou = 1;
        continue;
      }
      i++;
    }
    if (mudou) filaRemotaGravar();

    int alvo = -1;
    for (int i = 0; i < nFilaRemota; i++) {
      if (filaRemota[i].perfil != perfil) continue;
      if (filaRemota[i].tentativas >= REMOTA_TENTATIVAS_SESSAO) continue;
      if (temRemotoAnteriorMesmoTitulo(i)) continue;
      if (!remotoProntoParaTentar(&filaRemota[i])) continue;
      if (!contaRemotoConfere(filaRemota[i].destino, filaRemota[i].conta)) continue;
      alvo = i;
      break;
    }
    if (alvo < 0) break;

    if (estadoRemoto(filaRemota[alvo].destino) == OP_PENDENTE) {
      remotaEspera = 1;
      remotaEsperaMs = 100u;
      remotaDesdeMs = agora;
      break;
    }

    int ok = 0, st;
    RemotoItem *r = &filaRemota[alvo];
    if (r->destino == AJ_SALVOS_TRAKT)
      ok = trakt_watchlist_tipo_autoria(r->id, r->tipo, r->adicionar, r->autoria);
    else if (r->destino == AJ_SALVOS_SIMKL)
      ok = simkl_lista_tipo(r->id, r->tipo, r->adicionar);
    st = estadoRemoto(r->destino);

    if (ok && st == OP_PENDENTE) {
      emVoo.ativo = 1;
      emVoo.perfil = perfil;
      emVoo.destino = r->destino;
      emVoo.adicionar = r->adicionar;
      emVoo.cancelado = 0;
      snprintf(emVoo.id, sizeof emVoo.id, "%s", r->id);
      snprintf(emVoo.conta, sizeof emVoo.conta, "%s", r->conta);
      break;
    }
    if (ok && st == OP_CONFIRMADA) {
      char okId[24];
      int okDest = r->destino;
      int okAdd = r->adicionar;
      snprintf(okId, sizeof okId, "%s", r->id);
      removerFilaRemotaIdx(alvo);
      filaRemotaGravar();
      if (okAdd && salvos_tem(okId)) {
        marcarCatalogoItem(okId, 1, okDest);
        desc_remontar_fileiras();
      }
      continue;
    }
    if (!ok && st == OP_PENDENTE) {
      remotaEspera = 1;
      remotaEsperaMs = 100u;
      remotaDesdeMs = agora;
      break;
    }

    r->tentativas++;
    remotaEspera = 1;
    remotaEsperaMs = backoffParaTentativas(r->tentativas);
    remotaDesdeMs = agora;
    filaRemotaGravar();
    break;
  }
}

static int temAdicaoRemota(int perfil, int destino, const char *imdb) {
  if (emVoo.ativo && emVoo.perfil == perfil && emVoo.destino == destino &&
      emVoo.adicionar && salvos_mesmo_titulo(emVoo.id, imdb)) return 1;
  for (int i = 0; i < nFilaRemota; i++)
    if (filaRemota[i].perfil == perfil && filaRemota[i].destino == destino &&
        filaRemota[i].adicionar && salvos_mesmo_titulo(filaRemota[i].id, imdb)) return 1;
  return 0;
}

static int ilhasalvar_remoto_fila_destino(const CatItem *ci, int entrar, int destino) {
  int perfil;
  if (!ci || !ci->imdb[0]) return 0;
  if (destino != AJ_SALVOS_TRAKT && destino != AJ_SALVOS_SIMKL) return 0;
  if (!provedorAtivo(destino) || !idAceitoRemoto(ci->imdb, destino)) return 0;
  perfil = perfilAtual();
  filaRemotaGarantirCarregada();
  if (!entrar && destino == AJ_SALVOS_SIMKL && !simkl_na_plantowatch(ci->imdb) &&
      !temAdicaoRemota(perfil, destino, ci->imdb)) return 0;
  if (!enfileirarRemoto(perfil, ci->imdb, tipoDeItem(ci), destino, entrar, 1)) return 0;
  filaRemotaGravar();
  drenarFilaRemota(SDL_GetTicks());
  return 1;
}

int ilhasalvar_remoto_fila(const CatItem *ci, int entrar) {
  return ilhasalvar_remoto_fila_destino(ci, entrar, ajustes_fonte_biblioteca());
}

void ilhasalvar_abrir_sessao(void) {
  limparPergunta();
  limparSessaoRemota();
}

static void cancelarPendente(void) {
  limparPergunta();
  ilha_retirar(CHAVE_ONDE);
}

static int jaFoiPerguntado(void) {
  PendenteLista lista;
  int perfil = perfilAtual(), temPendPerfil = 0;
  char *s;

  pendenteLer(&lista);
  for (int i = 0; i < lista.n; i++) {
    if (lista.v[i].perfil == perfil && salvos_tem(lista.v[i].id)) {
      temPendPerfil = 1;
      break;
    }
  }
  if (temPendPerfil) {
    pendenteListaZerar(&lista);
    return 0;   // pendencia valida deste perfil vence marcas globais
  }

  s = dados_ler(ARQ_PERGUNTADO);
  if (s) {
    free(s);
    pendenteListaZerar(&lista);
    return 1;
  }
  if (lista.temLegado) {
    pendenteListaZerar(&lista);
    return 0;
  }
  pendenteListaZerar(&lista);

  s = dados_ler(ARQ_ANTIGO);
  if (s) { free(s); return 1; }
  return salvos_n() > 0;          // quem ja tem lista usa o "+" faz tempo
}

const char *ilhasalvar_destino(void) {
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_TRAKT) return i18n("Watchlist do Trakt");
  if (ajustes_fonte_biblioteca() == AJ_SALVOS_SIMKL) return i18n("Plan to Watch do Simkl");
  return i18n("Lista do Nuvio");
}

typedef struct { CatItem ci; int entrou; int destino; char conta[65]; uint64_t autoria; } SalvarCtx;

static void gravarListaModo(const CatItem *ci, int entrar, int escreverRemoto, int destino) {
  int perfil = perfilAtual();
  if (!entrar) removerFilaRemota(perfil, ci->imdb);
  salvos_definir(ci, entrar);
  atividade_salvo(ci, entrar);
  if (escreverRemoto) ilhasalvar_remoto_fila_destino(ci, entrar, destino);
  cat_definir_na_lista_na_fonte_imdb(ci->imdb, entrar, destino);
  if (entrar) marcarCatalogoItem(ci->imdb, 1, destino);
  desc_remontar_fileiras();
}

static void gravarLista(const CatItem *ci, int entrar) {
  gravarListaModo(ci, entrar, 1, ajustes_fonte_biblioteca());
}

static int criacaoRemotaProvada(int destino, const CatItem *ci, uint64_t autoria) {
  const char *tipo;
  if (!ci || !ci->imdb[0] || !autoria) return 0;
  tipo = tipoDeItem(ci);
  if (destino == AJ_SALVOS_TRAKT) return trakt_watchlist_criou(ci->imdb, tipo, autoria);
  if (destino == AJ_SALVOS_SIMKL) return simkl_lista_criou(ci->imdb, tipo);
  return 0;
}

// DESFAZER do salvar/remover: o inverso local exato. A remocao remota desse
// inverso e destrutiva, entao so sai quando o provedor provou que ESTA mesma
// operacao criou a entrada nessa mesma conta. Uma adicao ainda nao enviada
// continua sendo simplesmente cancelada da fila por gravarListaModo.
static void desfazerSalvar(const void *p) {
  const SalvarCtx *c = p;
  int fontePre = c->destino == AJ_SALVOS_TRAKT ? CAT_FONTE_TRAKT :
                    c->destino == AJ_SALVOS_SIMKL ? CAT_FONTE_SIMKL : 0;
  int remoto = c->destino == AJ_SALVOS_TRAKT || c->destino == AJ_SALVOS_SIMKL;
  int indicaPreexistencia = c->entrou && remoto &&
                            c->ci.naLista &&
                            ((c->ci.listaFontes & (1u << c->destino)) || (c->ci.fontes & fontePre));
  char contaAtual[65];
  int mesmaConta = c->conta[0] && contaAssinatura(c->destino, contaAtual) &&
                   !strcmp(contaAtual, c->conta);
  int criouEstaOperacao = c->entrou && remoto && mesmaConta &&
                          criacaoRemotaProvada(c->destino, &c->ci, c->autoria);
  // `added` positivo e especifico desta operacao e mais forte que uma marca
  // stale/compartilhada do catalogo: se o provedor provou criacao agora, essa
  // entrada nao era preexistente para este desfazer.
  int preexistia = indicaPreexistencia && !criouEstaOperacao;
  int escreverRemoto = c->entrou && remoto ? criouEstaOperacao : 1;
  // Sem prova de autoria, o Desfazer de uma adicao reverte apenas o estado
  // local. Ausencia no catalogo/cache, HTTP 2xx ambiguo ou presenca posterior
  // no servico nao autorizam apagar uma entrada que pode ser preexistente.
  gravarListaModo(&c->ci, !c->entrou, escreverRemoto, c->destino);
  if (preexistia)
    cat_marcar_fonte_imdb(c->ci.imdb, fontePre);
}

void ilhasalvar_aviso(const CatItem *ci, int entrou) {
  char txt[200];
  static SalvarCtx c;
  IlhaAcao a;
  if (!ci) return;
  if (entrou) snprintf(txt, sizeof txt, "%s", i18n("Salvo na biblioteca"));
  else snprintf(txt, sizeof txt, "%s", i18n("Removido da lista"));
  c.ci = *ci; c.entrou = entrou; c.destino = ajustes_fonte_biblioteca();
  contaAssinatura(c.destino, c.conta);
  c.autoria = 0;
  if (entrou && c.conta[0] &&
      (c.destino == AJ_SALVOS_TRAKT || c.destino == AJ_SALVOS_SIMKL)) {
    const char *tp = tipoDeItem(&c.ci);
    c.autoria = autoriaBuscar(perfilAtual(), c.destino, c.ci.imdb, tp, c.conta);
  }
  memset(&a, 0, sizeof a);
  a.icone = !layout_tv_ativo() ? "aj_bookmark" : entrou ? "aj_check" : "aj_bookmark-x"; a.frase = txt; a.titulo = ci->titulo;
  a.onde = "";   // fora da TV a frase ja diz onde
  static char obra[96], onde[96];
  a.linha = ilhaobra_linha(ci, obra, sizeof obra);
  if (layout_tv_ativo()) {
    int n = salvos_n();
    const char *lugar = c.destino == AJ_SALVOS_TRAKT ? "Trakt" : c.destino == AJ_SALVOS_SIMKL ? "Simkl" : i18n("Nesta TV");
    snprintf(onde, sizeof onde, n == 1 ? i18n("%s · 1 salvo") : i18n("%s · %d salvos"), lugar, n);
    a.onde = onde;
  }
  a.abre = ILHAACAO_ABRE_TITULO; a.alvo = ci->imdb;
  a.thumb = ci->poster; a.arte = ci->backdrop; a.tipo = ILHA_OK; a.voar = entrou;
  a.voltarMantem = 1;
  a.desfazer = desfazerSalvar; a.ctx = &c; a.ctxN = sizeof c;
  ilhaacao_feita(&a);
}

void ilhasalvar_executar(const CatItem *ci, int entrar) {
  if (!ci || !ci->imdb[0]) return;
  gravarLista(ci, entrar);
  ilhasalvar_aviso(ci, entrar);
}

static void concluir(int escolha /* AJ_SALVOS_* ou -1 = manter o padrao */) {
  PendenteLista lista, restantes;
  int perfil = perfilAtual();
  int destino, pendNaFila = 0, enfileirados = 0, filaOk = 1;
  char pendId[24] = {0};

  memset(&restantes, 0, sizeof restantes);
  pendenteLer(&lista);

  perguntaAberta = 0;
  if (escolha == AJ_SALVOS_LOCAL || escolha == AJ_SALVOS_TRAKT || escolha == AJ_SALVOS_SIMKL)
    ajustes_definir_salvos_destino(escolha);
  destino = ajustes_fonte_biblioteca();

  if (pendente.imdb[0]) salvos_id_titulo(pendente.imdb, pendId, sizeof pendId);

  if (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL)
    filaRemotaGarantirCarregada();

  for (int i = 0; i < lista.n; i++) {
    if (lista.v[i].perfil != perfil) {
      pendenteListaAdd(&restantes, lista.v[i].perfil, lista.v[i].id, lista.v[i].tipo);
      continue;
    }
    int ehPend = pendId[0] && salvos_mesmo_titulo(lista.v[i].id, pendId);
    if (ehPend) {
      pendNaFila = 1;
      if (!pendenteEntrar) continue;
    } else if (!salvos_tem(lista.v[i].id)) {
      continue;
    }
    if ((destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL) &&
        enfileirarRemoto(perfil, lista.v[i].id, lista.v[i].tipo, destino, 1, 1))
      enfileirados++;
    marcarCatalogoItem(lista.v[i].id, 1, destino);
  }

  if (pendente.imdb[0]) {
    salvos_definir(&pendente, pendenteEntrar);
    if (pendenteEntrar) {
      if (!pendNaFila && (destino == AJ_SALVOS_TRAKT || destino == AJ_SALVOS_SIMKL) &&
          enfileirarRemoto(perfil, pendId, tipoDeItem(&pendente), destino, 1, 1))
        enfileirados++;
      marcarCatalogoItem(pendente.imdb, 1, destino);
    } else {
      marcarCatalogoItem(pendente.imdb, 0, destino);
    }
  }

  if (enfileirados > 0) filaOk = filaRemotaGravar();
  if (filaOk) {
    dados_gravar(ARQ_PERGUNTADO, "1\n");
    pendenteGravar(&restantes);
  }
  printf("[ilhasalvar] pergunta respondida: destino %d\n", escolha);

  if (pendente.imdb[0]) {
    desc_remontar_fileiras();
    ilhasalvar_aviso(&pendente, pendenteEntrar);
    memset(&pendente, 0, sizeof pendente);
    pendenteEntrar = 0;
  } else if (lista.n > 0) {
    desc_remontar_fileiras();
  }
  pendenteListaZerar(&restantes);
  pendenteListaZerar(&lista);
  if (!emVoo.ativo) {
    remotaEspera = 0;
    remotaEsperaMs = 0;
  }
  drenarFilaRemota(SDL_GetTicks());
}

int ilhasalvar_perguntar(const CatItem *ci, int entrar) {
  static IlhaModal m;
  IlhaAvisoEx e;
  int i;
  if (!ci || !ci->imdb[0]) return 0;
  // O30: o arquivo do pendrive nao entra na biblioteca. "Ja tratado": quem chamou nao grava.
  if (usbvideos_e_id(ci->imdb)) return 1;
  if (!entrar) {
    pendenteRemover(ci);
    removerFilaRemota(perfilAtual(), ci->imdb);
    if (perguntaAberta && salvos_mesmo_titulo(ci->imdb, pendente.imdb))
      cancelarPendente();
    return 0;
  }
  if (perguntaAberta) {
    if (dados_dir()[0]) {
      pendenteRegistrar(ci);
      salvos_definir(ci, entrar);
      atividade_salvo(ci, entrar);
    }
    return 1;
  }
  if (jaFoiPerguntado()) return 0;
  // Sem pasta de dados nao ha como gravar a marca: perguntaria a cada "+".
  if (!dados_dir()[0]) return 0;
  nOpcao = 0;
  opcao[nOpcao++] = AJ_SALVOS_LOCAL;
  if (trakt_ativo()) opcao[nOpcao++] = AJ_SALVOS_TRAKT;
  if (simkl_ativo()) opcao[nOpcao++] = AJ_SALVOS_SIMKL;
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Primeira vez na lista"));
  snprintf(m.titulo, sizeof m.titulo, "%s", i18n("Onde o + salva?"));
  // Com conta, a Lista do Nuvio tambem vai para o perfil (contapend.c).
  if (sessao_logada())
    snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
             ? i18n("A Lista do Nuvio fica nesta TV e no seu perfil da conta. O Trakt e o Simkl guardam também nas contas deles. Dá para mudar em Ajustes.")
             : i18n("O título fica na Lista do Nuvio, nesta TV e no seu perfil da conta."));
  else
  snprintf(m.texto, sizeof m.texto, "%s", nOpcao > 1
           ? i18n("A Lista do Nuvio fica só nesta TV. O Trakt e o Simkl guardam na sua conta, e a lista desta TV também é gravada. Dá para mudar em Ajustes.")
           : i18n("O título fica na Lista do Nuvio, nesta TV. Conecte o Trakt ou o Simkl em Ajustes para guardar também na sua conta."));
  snprintf(m.icone, sizeof m.icone, "aj_bookmark");
  m.tipo = ILHA_ACENTO;
  m.nBotoes = nOpcao > 1 ? nOpcao : 1;
  for (i = 0; i < nOpcao; i++) {
    const char *r = opcao[i] == AJ_SALVOS_LOCAL ? (nOpcao > 1 ? i18n("Lista do Nuvio") : i18n("Salvar na Lista do Nuvio"))
                  : opcao[i] == AJ_SALVOS_TRAKT ? i18n("Trakt") : i18n("Simkl");
    snprintf(m.botao[i], sizeof m.botao[i], "%s", r);
  }
  snprintf(m.rodape, sizeof m.rodape, "%s", i18n("Voltar mantém o padrão."));
  if (layout_tv_ativo()) {   // I02 (opXol): Folha com uma linha por destino
    snprintf(m.texto, sizeof m.texto, "%s",
             i18n("Escolha onde o botão + adiciona um título. Você pode mudar depois em Ajustes › Listas."));
    // O Trakt ja grava a lista desta TV junto (gravarLista): "Ambos" e o mesmo destino.
    if (nOpcao == 2 && opcao[1] == AJ_SALVOS_TRAKT) opcao[nOpcao++] = AJ_SALVOS_TRAKT;
    for (i = 0; i < nOpcao; i++) {
      int local = opcao[i] == AJ_SALVOS_LOCAL, trakt = opcao[i] == AJ_SALVOS_TRAKT, ambos = i == 2 && trakt;
      snprintf(m.botao[i], sizeof m.botao[i], "%s",
               local ? i18n("Salvos") : ambos ? i18n("Ambos") : trakt ? i18n("Lista do Trakt") : i18n("Simkl"));
      snprintf(m.botaoIcone[i], sizeof m.botaoIcone[i], "%s", local ? "aj_bookmark" : ambos ? "aj_copy" : "aj_list");
      snprintf(m.opcaoNota[i], sizeof m.opcaoNota[i], "%s",
               local ? i18n("Nesta TV, no painel Salvos") : ambos ? i18n("Salvos e Trakt ao mesmo tempo")
               : trakt ? i18n("Sincronizada com sua conta Trakt") : i18n("Sincronizada com sua conta Simkl"));
    }
    m.opcoes = nOpcao;
    m.rodape[0] = 0;
    snprintf(m.cabIcone, sizeof m.cabIcone, "aj_bookmark");
    snprintf(m.arte, sizeof m.arte, "%s", ci->poster);
    m.midia = ILHA_MIDIA_CARTAZ;
    snprintf(m.botaoIcone[nOpcao], sizeof m.botaoIcone[0], "aj_clock");
    m.nBotoes = nOpcao + 1;
    m.focoInicial = nOpcao;   // "Agora não": mantem o padrao, como Voltar
    snprintf(m.botao[nOpcao], sizeof m.botao[nOpcao], "%s", i18n("Agora não"));
  }
  memset(&e, 0, sizeof e);
  e.chave = CHAVE_ONDE; e.tipo = ILHA_ACENTO; e.icone = "aj_bookmark";
  e.texto = i18n("Onde o + salva?"); e.ms = 60000u; e.modal = &m; e.abrir = 1;
  ilha_avisar_ex(&e);
  pendente = *ci;
  pendenteEntrar = entrar;
  perguntaAberta = 1;
  perguntaDesde = SDL_GetTicks();
  // A LISTA LOCAL RECEBE O TITULO JA. Na TV a pergunta espera o OK na pilula
  // (os modais so abrem com OK) e pode ficar ate 60 s sem resposta: sair do
  // app nesse meio perdia o "+". Toda resposta grava a lista local (gravarLista),
  // entao isto nao antecipa escolha nenhuma — o destino remoto e a animacao
  // seguem para a resposta, e a regravacao local dela nao duplica (salvos.c).
  pendenteRegistrar(ci);
  salvos_definir(ci, entrar);
  atividade_salvo(ci, entrar);
  printf("[ilhasalvar] primeira vez: pergunta na ilha (%d opcoes)\n", nOpcao);
  return 1;
}

void ilhasalvar_acao(const char *chave, int botao) {
  if (!chave || strcmp(chave, CHAVE_ONDE) || !perguntaAberta) return;
  // Com uma opcao so o botao confirma o padrao: nao troca o que esta em Ajustes
  // (o padrao e o Trakt, que sem conta cai na lista local e segue valendo
  // quando ela for ligada).
  concluir(nOpcao > 1 && botao >= 1 && botao <= nOpcao ? opcao[botao - 1] : -1);
}

void ilhasalvar_passo(Uint32 agora) {
  // VOLTAR: o modal recolheu sem entregar botao. Mantem o padrao e salva.
  if (perguntaAberta && agora - perguntaDesde > 600u && !ilha_tem(CHAVE_ONDE) &&
      !ilha_modal_aberto() && !ilha_modal_visivel())
    concluir(-1);
  drenarFilaRemota(agora);
}
