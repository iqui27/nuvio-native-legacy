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

// A mesma trava protege as fixacoes e as preferencias ligadas a suas chaves.
static pthread_mutex_t cfTrava = PTHREAD_MUTEX_INITIALIZER;

#define OV_CHAVE 200
#define OV_TXT_MAX (OV_MAX * OV_CHAVE + 1)

typedef struct {
  char chaves[OV_MAX][OV_CHAVE];
  int n, perfil;
} OvEstado;

static OvEstado ov = { .perfil = -1 };
static unsigned ovRev;

static void ovNome(char *dst, size_t tam, int p) {
  if (p <= 1) snprintf(dst, tam, "ocultavistos.txt");
  else        snprintf(dst, tam, "ocultavistos-p%d.txt", p);
}

static int ovCarregar(int p, OvEstado *v) {
  char nome[64];
  size_t tam;
  DadosLerEstado estado;
  ovNome(nome, sizeof nome, p);
  char *txt = dados_ler_bytes(nome, &tam, &estado);
  if (estado == DADOS_LER_ERRO) return 0;
  v->perfil = p;
  v->n = 0;
  if (!txt) return 1;
  const char *fim = txt + tam;
  for (const char *s = txt; s < fim && v->n < OV_MAX;) {
    while (s < fim && (*s == '\0' || *s == '\n' || *s == '\r')) s++;
    if (s == fim) break;
    const char *eol = memchr(s, '\n', (size_t)(fim - s));
    const char *lim = eol ? eol : fim;
    const char *nul = memchr(s, '\0', (size_t)(lim - s));
    size_t n = (size_t)((nul ? nul : lim) - s);
    while (n && s[n - 1] == '\r') n--;
    if (n >= OV_CHAVE) n = OV_CHAVE - 1;
    memcpy(v->chaves[v->n], s, n);
    v->chaves[v->n++][n] = 0;
    s = eol ? eol + 1 : fim;
  }
  free(txt);
  return 1;
}

static int ovGarantir(int p) {
  if (ov.perfil != p && !ovCarregar(p, &ov)) {
    ov.perfil = -1;
    ov.n = 0;
  }
  return ov.perfil == p;
}

static int ovIndice(const OvEstado *v, const char *chave) {
  if (chave && *chave)
    for (int i = 0; i < v->n; i++) if (!strcmp(v->chaves[i], chave)) return i;
  return -1;
}

int ov_ativa(const char *chave) {
  pthread_mutex_lock(&cfTrava);
  int ativa = ovGarantir(perfis_ativo()) && ovIndice(&ov, chave) >= 0;
  pthread_mutex_unlock(&cfTrava);
  return ativa;
}

static void ovSerializar(const OvEstado *v, char *buf, size_t tam) {
  size_t uso = 0;
  buf[0] = 0;
  for (int i = 0; i < v->n; i++)
    uso += (size_t)snprintf(buf + uso, tam - uso, "%s\n", v->chaves[i]);
}

typedef struct {
  const char *chave;
  int ligar, perfil;
} OvAlternancia;

static int ovAlternarTrancado(void *contexto) {
  OvAlternancia *op = contexto;
  OvEstado *novo = calloc(1, sizeof *novo);
  if (!novo) return 0;
  int ok = 0;
  if (ovCarregar(op->perfil, novo)) {
    int i = ovIndice(novo, op->chave);
    op->ligar = i < 0;
    if (i >= 0) {
      novo->n--;
      if (i < novo->n)
        memmove(novo->chaves[i], novo->chaves[i + 1], (size_t)(novo->n - i) * OV_CHAVE);
    } else if (novo->n < OV_MAX) {
      snprintf(novo->chaves[novo->n++], OV_CHAVE, "%s", op->chave);
    } else goto fim;
    char nome[64], buf[OV_TXT_MAX];
    ovNome(nome, sizeof nome, op->perfil);
    ovSerializar(novo, buf, sizeof buf);
    if ((ok = dados_gravar(nome, buf))) {
      ov = *novo;
      ovRev++;
    }
  }
fim:
  free(novo);
  return ok;
}

int ov_alternar(const char *chave) {
  if (!chave || !chave[0]) return 0;
  pthread_mutex_lock(&cfTrava);
  OvAlternancia op = { .chave = chave, .perfil = perfis_ativo() };
  int ativa = ovGarantir(op.perfil) && ovIndice(&ov, chave) >= 0;
  if (dados_lote_executar(ovAlternarTrancado, &op)) ativa = op.ligar;
  pthread_mutex_unlock(&cfTrava);
  return ativa;
}

unsigned ov_revisao(void) {
  pthread_mutex_lock(&cfTrava);
  unsigned revisao = ovRev;
  pthread_mutex_unlock(&cfTrava);
  return revisao;
}

void ov_definir_perfil(int p) {
  pthread_mutex_lock(&cfTrava);
  if (p != ov.perfil) {
    ovGarantir(p);
    ovRev++;
  }
  pthread_mutex_unlock(&cfTrava);
}

void ov_esquecer(void) {
  pthread_mutex_lock(&cfTrava);
  ov.n = 0;
  ov.perfil = perfis_ativo();
  ovRev++;
  char nome[64];
  for (int p = 1; p <= 16; p++) {
    ovNome(nome, sizeof nome, p);
    dados_apagar(nome);
  }
  pthread_mutex_unlock(&cfTrava);
}

typedef struct {
  char id[CF_ID_MAX];
  char titulo[128];
  // Vazio: ainda consulta o kit pelo ID legado. "-": sem par no kit.
  char destinoKit[sizeof ((ColFolder *)0)->id], tituloKit[128];
  int legado;
} CfFixa;

typedef struct {
  const char *const *sufixos;
  const char *const *titulos;
  int n;
} CfKitCabecalhoAlvo;

static CfFixa cfFixas[CF_MAX];
static int  cfN;
static int  cfPerfil = -1;
static unsigned cfRev;
static int cfVersao = 2;
static const CfKitCabecalhoAlvo *cfKitCabecalhoAlvo;

#define CF_CABECALHO "#cf2"
#define CF_LEGADO_ESC "legado:"
// Linha sem ID: o leitor da #877 pula esta extensão sem gastar uma vaga.
#define CF_DESTINO_KIT "\t#kit:"
// Mantem o desfixar offline ligado ao ID legado ate a sincronizacao confirmar a pasta.
#define CF_DESFIXAR_SYNC "!"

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
  cfVersao = 2;
  if (!txt) return 1;
  int primeira = 1;
  char destinoKit[sizeof cfFixas[0].destinoKit] = "", tituloKit[sizeof cfFixas[0].tituloKit] = "";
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
    if (primeira) {
      primeira = 0;
      if (!nul && ((!tab && lim - s == sizeof CF_CABECALHO - 1 &&
                    !memcmp(s, CF_CABECALHO, sizeof CF_CABECALHO - 1)) ||
                   (tab == s && (size_t)(lim - tab - 1) == sizeof CF_CABECALHO - 1 &&
                    !memcmp(tab + 1, CF_CABECALHO, sizeof CF_CABECALHO - 1)))) {
        s = eol ? eol + 1 : fim;
        continue;
      }
      cfVersao = 1;
    }
    size_t nId = (size_t)((tab ? tab : lim) - s);
    size_t nTi = tab ? (size_t)(lim - tab - 1) : 0;
    if (cfVersao == 2 && !nul && lim - s > sizeof CF_DESTINO_KIT - 1 &&
        !memcmp(s, CF_DESTINO_KIT, sizeof CF_DESTINO_KIT - 1)) {
      const char *id = s + sizeof CF_DESTINO_KIT - 1;
      const char *sep = memchr(id, '\t', (size_t)(lim - id));
      size_t n = (size_t)((sep ? sep : lim) - id);
      destinoKit[0] = tituloKit[0] = 0;
      if (n < sizeof destinoKit && ((n == 1 && (*id == '-' || *id == CF_DESFIXAR_SYNC[0])) ||
          (n > 4 && !memcmp(id, "kit_", 4)))) {
        memcpy(destinoKit, id, n);
        destinoKit[n] = 0;
        if (sep && *id != '-' && (size_t)(lim - sep - 1) < sizeof tituloKit) {
          memcpy(tituloKit, sep + 1, (size_t)(lim - sep - 1));
          tituloKit[lim - sep - 1] = 0;
        }
      }
      s = eol ? eol + 1 : fim;
      continue;
    }
    int legado = cfVersao == 1;
    if (!legado && nId >= sizeof CF_LEGADO_ESC - 1 && !memcmp(s, CF_LEGADO_ESC, sizeof CF_LEGADO_ESC - 1)) {
      s += sizeof CF_LEGADO_ESC - 1;
      nId -= sizeof CF_LEGADO_ESC - 1;
      legado = 1;
    }
    if (nId >= sizeof cfFixas[0].id) nId = sizeof cfFixas[0].id - 1;
    if (nTi >= sizeof cfFixas[0].titulo) nTi = sizeof cfFixas[0].titulo - 1;
    if (nId) {
      cfFixas[cfN] = (CfFixa){0};
      memcpy(cfFixas[cfN].id, s, nId); cfFixas[cfN].id[nId] = 0;
      memcpy(cfFixas[cfN].titulo, tab ? tab + 1 : "", nTi); cfFixas[cfN].titulo[nTi] = 0;
      if (legado) {
        snprintf(cfFixas[cfN].destinoKit, sizeof cfFixas[cfN].destinoKit, "%s", destinoKit);
        snprintf(cfFixas[cfN].tituloKit, sizeof cfFixas[cfN].tituloKit, "%s", tituloKit);
      }
      cfFixas[cfN++].legado = legado;
    }
    destinoKit[0] = tituloKit[0] = 0;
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
    cfVersao = 2;
  }
  return cfPerfil == p;
}

static int cfTemLegado(void) {
  if (cfVersao == 1) return 1;
  for (int i = 0; i < cfN; i++) if (cfFixas[i].legado) return 1;
  return 0;
}

static int cfIndice(const char *pastaId) {
  if (!pastaId || !pastaId[0]) return -1;
  for (int i = 0; i < cfN; i++)
    if (!cfFixas[i].legado && !strcmp(cfFixas[i].id, pastaId)) return i;
  return -1;
}

#define CF_TXT_MAX (CF_MAX * (sizeof cfFixas[0].id + sizeof cfFixas[0].titulo + sizeof CF_LEGADO_ESC - 1 \
                    + sizeof CF_DESTINO_KIT - 1 + sizeof cfFixas[0].destinoKit + sizeof cfFixas[0].tituloKit) \
                    + sizeof CF_CABECALHO + 1)

static int cfCabecalhoTabuladoSeguro(void);

static void cfSerializar(char *buf, size_t tam) {
  buf[0] = 0;
  if (!cfN) return;
  const char *cabecalho = cfCabecalhoTabuladoSeguro() ?
      "\t" CF_CABECALHO "\n" : CF_CABECALHO "\n";
  size_t uso = (size_t)snprintf(buf, tam, "%s", cabecalho);
  for (int i = 0; i < cfN; i++) {
    if (cfFixas[i].legado && cfFixas[i].destinoKit[0])
      uso += (size_t)snprintf(buf + uso, tam - uso, CF_DESTINO_KIT "%s%s%s\n",
                              cfFixas[i].destinoKit, cfFixas[i].tituloKit[0] ? "\t" : "", cfFixas[i].tituloKit);
    uso += (size_t)snprintf(buf + uso, tam - uso, "%s%s\t%s\n",
                            cfFixas[i].legado ? CF_LEGADO_ESC : "", cfFixas[i].id, cfFixas[i].titulo);
  }
}

static int cfGravar(void) {
  char nome[64], buf[CF_TXT_MAX];
  cfNome(nome, sizeof nome, cfPerfil);
  cfSerializar(buf, sizeof buf);
  return dados_gravar(nome, buf);
}

typedef struct {
  CfFixa fixas[CF_MAX];
  int n, perfil, versao;
} CfEstado;

static void cfSalvarEstado(CfEstado *antes) {
  memcpy(antes->fixas, cfFixas, sizeof cfFixas);
  antes->n = cfN;
  antes->perfil = cfPerfil;
  antes->versao = cfVersao;
}

static void cfRestaurarEstado(const CfEstado *antes) {
  memcpy(cfFixas, antes->fixas, sizeof cfFixas);
  cfN = antes->n;
  cfPerfil = antes->perfil;
  cfVersao = antes->versao;
}

int cf_lote_executar(int (*fn)(void *), void *contexto) {
  pthread_mutex_lock(&cfTrava);
  int ok = dados_lote_executar(fn, contexto);
  pthread_mutex_unlock(&cfTrava);
  return ok;
}

static int idSinteticoKit(const char *id);

static void cfCopiarTituloKit(char *dst, size_t tam, const char *titulo) {
  snprintf(dst, tam, "%s", titulo);
  for (char *s = dst; *s; s++) if (*s == '\r' || *s == '\n') *s = ' ';
}

static int cfTituloKitConfere(const CfFixa *fixa, const char *titulo) {
  char atual[sizeof fixa->tituloKit];
  cfCopiarTituloKit(atual, sizeof atual, titulo);
  return !strcmp(atual, fixa->tituloKit[0] ? fixa->tituloKit : fixa->titulo);
}

int cf_reconciliar_kit(const char *const *antes, const char *const *depois,
                       const char *const *titulosDepois, int n,
                       const ColFolder *pastas, int nPastas, CfEstadoKit estadoAnterior,
                       int removendo, DadosPersistir persistir, void *contexto) {
  static const char prefixo[] = "kit_";
  if (cfVersao == 1) return 0;
  CfEstado estado;
  cfSalvarEstado(&estado);
  size_t plen = sizeof prefixo - 1;
  int mudou = 0, w = 0;
  for (int i = 0; i < cfN; i++) {
    CfFixa *fixa = &cfFixas[i];
    if (fixa->legado && idSinteticoKit(fixa->id) &&
        (estadoAnterior == CF_KIT_LEGIVEL || fixa->destinoKit[0])) {
      const char *origem = fixa->destinoKit[0] ? fixa->destinoKit : fixa->id;
      const char *tituloAnterior = NULL;
      int par = -1;
      for (int p = 0; p < nPastas; p++) {
        if (strcmp(origem, pastas[p].id)) continue;
        if (((!fixa->destinoKit[0] && fixa->titulo[0]) || fixa->tituloKit[0] ||
             estadoAnterior == CF_KIT_ILEGIVEL) &&
            !cfTituloKitConfere(fixa, pastas[p].title)) break;
        tituloAnterior = pastas[p].title;
        for (int j = 0; j < n; j++) if (!strcmp(origem + plen, antes[j])) { par = j; break; }
        break;
      }
      char destino[sizeof fixa->destinoKit] = "-", titulo[sizeof fixa->tituloKit] = "";
      if (par >= 0) {
        snprintf(destino, sizeof destino, "%s%s", prefixo, depois[par]);
        cfCopiarTituloKit(titulo, sizeof titulo, titulosDepois[par]);
      }
      // Mantem a identidade de uma pasta renomeada mesmo com ID igual.
      // Sem mudanca, nao transforma um pino visivel em pendente.
      int mudouPasta = tituloAnterior && (par < 0 || strcmp(origem, destino) ||
                                        strcmp(tituloAnterior, titulosDepois[par]));
      // Um kit diferente instalado durante a recuperacao nao invalida
      // a ultima identidade confirmada. So remapeia com uma origem verificada.
      if (tituloAnterior && (fixa->destinoKit[0] || mudouPasta) &&
          (strcmp(fixa->destinoKit, destino) || strcmp(fixa->tituloKit, titulo))) {
        snprintf(fixa->destinoKit, sizeof fixa->destinoKit, "%s", destino);
        snprintf(fixa->tituloKit, sizeof fixa->tituloKit, "%s", titulo);
        mudou = 1;
      }
    } else if (!fixa->legado && !strncmp(fixa->id, prefixo, plen)) {
      int j;
      for (j = 0; j < n; j++) if (!strcmp(cfFixas[i].id + plen, antes[j])) break;
      if (j == n) { mudou = 1; continue; }
      if (strcmp(antes[j], depois[j])) {
        snprintf(cfFixas[i].id, sizeof cfFixas[i].id, "%s%s", prefixo, depois[j]);
        mudou = 1;
      }
      if (estadoAnterior == CF_KIT_LEGIVEL && titulosDepois && titulosDepois[j]) {
        char titulo[sizeof fixa->titulo];
        cfCopiarTituloKit(titulo, sizeof titulo, titulosDepois[j]);
        if (strcmp(fixa->titulo, titulo)) {
          snprintf(fixa->titulo, sizeof fixa->titulo, "%s", titulo);
          mudou = 1;
        }
      }
    }
    if (w != i) cfFixas[w] = cfFixas[i];
    w++;
  }
  cfN = w;
  char nome[64], buf[CF_TXT_MAX];
  DadosGravacao gravacao = { nome, buf };
  if (mudou || removendo) {
    CfKitCabecalhoAlvo alvo = { depois, titulosDepois, n };
    const CfKitCabecalhoAlvo *alvoAnterior = cfKitCabecalhoAlvo;
    cfKitCabecalhoAlvo = !removendo && n > 0 ? &alvo : NULL;
    cfNome(nome, sizeof nome, cfPerfil);
    cfSerializar(buf, sizeof buf);
    cfKitCabecalhoAlvo = alvoAnterior;
  }
  int ok = persistir(contexto, mudou || removendo ? &gravacao : NULL);
  if (!ok) cfRestaurarEstado(&estado);
  else if (mudou) cfRev++;
  return ok;
}

int cf_pasta_de_kit(const ColFolder *pasta) {
  return pasta && pasta->extra && !strncmp(pasta->id, "kit_", sizeof "kit_" - 1);
}

static int cfPinId(const char *id, int ehKit, char *dst, size_t tam) {
  if (!dst || !tam) return 0;
  dst[0] = 0;
  if (!id || !*id) return 0;
  const char *prefixo = "";
  if (!ehKit && (*id == '#' || !strncmp(id, "kit_", sizeof "kit_" - 1) ||
                 !strncmp(id, CF_CONTA_ESC, sizeof CF_CONTA_ESC - 1) ||
                 !strncmp(id, CF_LEGADO_ESC, sizeof CF_LEGADO_ESC - 1)))
    prefixo = CF_CONTA_ESC;
  int n = snprintf(dst, tam, "%s%s", prefixo, id);
  if (n >= 0 && (size_t)n < tam) return 1;
  dst[0] = 0;
  return 0;
}

int cf_pin_id_pasta(const ColFolder *pasta, char *dst, size_t tam) {
  return cfPinId(pasta ? pasta->id : NULL, cf_pasta_de_kit(pasta), dst, tam);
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

// Fixtures de homefil.c sem o registro real de colecoes/fileiras.
extern __attribute__((weak)) int col_lote_executar(int (*fn)(void *), void *contexto);
extern __attribute__((weak)) int col_conta_pronta_trancado(int perfil);
extern __attribute__((weak)) int col_tem_kit_trancado(void);
extern __attribute__((weak)) void col_pastas_fixacao_trancado(int perfil, const char *id, const ColFolder **conta,
                                                             const ColFolder **kit);
extern __attribute__((weak)) int fil_perfil_trancado(int p);
extern __attribute__((weak)) int fil_lote_executar(int (*fn)(void *), void *contexto);
extern __attribute__((weak)) int fil_renomear_chaves(const char *const *antes, const char *const *depois,
                                                      int n, DadosPersistir persistir, void *contexto);

static int cfSobColecoes(int (*fn)(void *), void *contexto) {
  return col_lote_executar ? col_lote_executar(fn, contexto) : fn(contexto);
}

static int idSinteticoKit(const char *id) {
  if (strncmp(id, "kit_", sizeof "kit_" - 1)) return 0;
  const char *digitos = "0123456789";
  const char *s = id + sizeof "kit_" - 1;
  size_t n = strspn(s, digitos);
  return n && s[n] == '_' && s[n + 1] && !s[n + 1 + strspn(s + n + 1, digitos)];
}

static void cfProcurarOrigens(int perfil, const char *id, const ColFolder **conta, const ColFolder **kit) {
  if (col_pastas_fixacao_trancado) {
    col_pastas_fixacao_trancado(perfil, id, conta, kit);
    return;
  }
  *conta = *kit = NULL;
  for (int i = 0, n = col_n(); i < n; i++) {
    const ColFolder *p = col_folder(i);
    if (!p || strcmp(p->id, id)) continue;
    if (!p->extra && !*conta) *conta = p;
    if (p->extra && !*kit) *kit = p;
  }
}

enum { CF_KIT_CONSULTAR = -2 };

static int cfContaPronta(int p) {
  return !col_conta_pronta_trancado || col_conta_pronta_trancado(p);
}

static const char *cfTituloKitAlvo(const CfFixa *fixa) {
  if (!cfKitCabecalhoAlvo || strncmp(fixa->id, "kit_", sizeof "kit_" - 1)) return NULL;
  const char *sufixo = fixa->id + sizeof "kit_" - 1;
  for (int i = 0; i < cfKitCabecalhoAlvo->n; i++)
    if (!strcmp(sufixo, cfKitCabecalhoAlvo->sufixos[i])) return cfKitCabecalhoAlvo->titulos[i];
  return NULL;
}

static int cfCabecalhoTabuladoSeguro(void) {
  if (!cfN || !col_conta_pronta_trancado || !cfContaPronta(cfPerfil)) return 0;
  for (int i = 0; i < cfN; i++) {
    const CfFixa *fixa = &cfFixas[i];
    if (fixa->legado || fixa->destinoKit[0] || !idSinteticoKit(fixa->id)) return 0;
    const ColFolder *conta, *kit;
    cfProcurarOrigens(cfPerfil, fixa->id, &conta, &kit);
    const char *tituloKit = cfKitCabecalhoAlvo ? cfTituloKitAlvo(fixa) : kit ? kit->title : NULL;
    if (!tituloKit || (fixa->titulo[0] && strcmp(fixa->titulo, tituloKit)) ||
        (!cfKitCabecalhoAlvo && !kit)) return 0;
    if (conta && (!fixa->titulo[0] || strcmp(fixa->titulo, tituloKit) ||
                  !strcmp(fixa->titulo, conta->title))) return 0;
  }
  return 1;
}

static int cfPinContaNormalizado(const CfFixa *fixa, int p, char *dst, size_t tam) {
  if (fixa->legado || !cfContaPronta(p)) return 0;
  size_t plen = sizeof CF_CONTA_ESC - 1;
  const char *id = fixa->id;
  char candidato[CF_ID_MAX] = "";
  int encontrados = 0;
  while (!strncmp(id, CF_CONTA_ESC, plen)) {
    id += plen;
    const ColFolder *conta, *kit;
    cfProcurarOrigens(p, id, &conta, &kit);
    if (!conta || strcmp(fixa->titulo, conta->title)) continue;
    char pinId[CF_ID_MAX];
    if (!cfPinId(conta->id, 0, pinId, sizeof pinId)) return -1;
    if (!strcmp(pinId, fixa->id)) return 0;
    if (encontrados && strcmp(candidato, pinId)) return 0;
    snprintf(candidato, sizeof candidato, "%s", pinId);
    encontrados++;
  }
  if (encontrados != 1) return 0;
  snprintf(dst, tam, "%s", candidato);
  return 1;
}

static int cfTemKit(void) {
  if (col_tem_kit_trancado) return col_tem_kit_trancado();
  for (int i = 0, n = col_n(); i < n; i++)
    if (cf_pasta_de_kit(col_folder(i))) return 1;
  return 0;
}

static int cfKitEstado(int p) {
  char nome[48];
  size_t tam;
  DadosLerEstado estado;
  snprintf(nome, sizeof nome, "kit-home-p%d.json", p);
  char *json = dados_ler_bytes(nome, &tam, &estado);
  int resultado = -1;
  if (estado == DADOS_LER_AUSENTE) resultado = 0;
  if (estado == DADOS_LER_OK) resultado = fil_kit_corresponde(p, json, tam) && cfTemKit() ? 1 : 2;
  free(json);
  return resultado;
}

static int cfEscolherKit(const CfFixa *fixa, const ColFolder *pConta, const ColFolder *pKit) {
  // No empate (inclusive sem titulo), preserva a fixacao da conta.
  return pKit && (!pConta || (fixa->titulo[0] &&
      (fixa->destinoKit[0] || !strcmp(fixa->titulo, pKit->title)) &&
      strcmp(fixa->titulo, pConta->title)));
}

// Uma copia pode revelar um empate, mas so a rede pode confirmar a origem.
static int cfContaPodeSerDona(const CfFixa *fixa, const ColFolder *pConta) {
  return pConta && (!fixa->titulo[0] || !strcmp(fixa->titulo, pConta->title));
}

static const char *cfIdDeOrigem(const CfFixa *fixa, int ehKit) {
  return ehKit && fixa->destinoKit[0] && fixa->destinoKit[0] != '-' ? fixa->destinoKit : fixa->id;
}

static int cfLegadoContaOfflineCorresponde(const CfFixa *fixa, int p, const char *pinId) {
  if (!fixa->legado || idSinteticoKit(fixa->id) || cfContaPronta(p) ||
      strncmp(fixa->id, CF_CONTA_ESC, sizeof CF_CONTA_ESC - 1)) return 0;
  const ColFolder *pConta, *pKit;
  cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
  if (!pConta || strcmp(fixa->titulo, pConta->title)) return 0;
  char candidato[CF_ID_MAX];
  return cfPinId(cfIdDeOrigem(fixa, 0), 0, candidato, sizeof candidato) && !strcmp(candidato, pinId);
}

static int cfLegadoContaDesfixacaoConfirmada(const CfFixa *fixa, int p) {
  if (!fixa->legado || !cfContaPronta(p) || idSinteticoKit(fixa->id) ||
      strncmp(fixa->id, CF_CONTA_ESC, sizeof CF_CONTA_ESC - 1)) return 0;
  const ColFolder *pConta, *pKit;
  cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
  return pConta != NULL;
}

static int cfPinConflitoOffline(const CfFixa *fixa, int p, const char *pinId) {
  if (cfContaPronta(p)) return 0;
  for (int i = 0; i < cfN; i++) {
    const CfFixa *outra = &cfFixas[i];
    int corresponde = fixa->legado ?
        (outra->legado ? cfLegadoContaOfflineCorresponde(outra, p, pinId) : !strcmp(outra->id, pinId)) :
        (outra->legado && cfLegadoContaOfflineCorresponde(outra, p, pinId));
    if (corresponde && strcmp(outra->titulo, fixa->titulo)) return 1;
  }
  return 0;
}

static int cfPinOfflineConflitante(int p, const char *pinId) {
  if (cfContaPronta(p)) return 0;
  for (int i = 0; i < cfN; i++) {
    const CfFixa *fixa = &cfFixas[i];
    int corresponde = fixa->legado ? cfLegadoContaOfflineCorresponde(fixa, p, pinId) :
        !strcmp(fixa->id, pinId);
    if (corresponde && cfPinConflitoOffline(fixa, p, pinId)) return 1;
  }
  return 0;
}

// Depois de uma troca, o ID legado pode ter sido reutilizado por outra pasta.
static const ColFolder *cfKitPorDestino(const CfFixa *fixa, const ColFolder *pastas, int n) {
  if (fixa->destinoKit[0] == '-') return NULL;
  for (int i = 0; i < n; i++)
    if (!strcmp(pastas[i].id, fixa->destinoKit)) return &pastas[i];
  return NULL;
}

typedef enum { CF_MIGRAR, CF_EXIBIR, CF_ALTERNAR } CfUsoLegado;

static int cfClassificarLegado(const CfFixa *fixa, int p, int *kitEstado, CfUsoLegado uso, int *ehKitOut) {
  *ehKitOut = 0;
  if (!idSinteticoKit(fixa->id)) {
    if (!cfContaPronta(p) && !strncmp(fixa->id, CF_CONTA_ESC, sizeof CF_CONTA_ESC - 1)) {
      if (uso == CF_MIGRAR) return 0;
      const ColFolder *pConta, *pKit;
      cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
      char pinId[CF_ID_MAX];
      return pConta && !strcmp(fixa->titulo, pConta->title) &&
          cfPinId(cfIdDeOrigem(fixa, 0), 0, pinId, sizeof pinId) &&
          !cfPinConflitoOffline(fixa, p, pinId);
    }
    return 1;
  }
  if (*kitEstado == CF_KIT_CONSULTAR) *kitEstado = cfKitEstado(p);
  if (*kitEstado < 0 || *kitEstado == 2) return 0;
  if (*kitEstado == 0 && !fixa->destinoKit[0]) return 1;

  const ColFolder *pConta, *pKit;
  int contaPronta = cfContaPronta(p);
  cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
  if (fixa->destinoKit[0]) {
    // As preferencias ainda estao na chave legada. So publica a fileira
    // quando a migracao gravar a chave nova junto com as preferencias.
    if (uso == CF_EXIBIR || (!contaPronta && uso != CF_ALTERNAR)) return 0;
    const ColFolder *ignorada;
    pKit = NULL;
    if (*kitEstado == CF_KIT_LEGIVEL && fixa->destinoKit[0] != '-')
      cfProcurarOrigens(p, fixa->destinoKit, &ignorada, &pKit);
    if (pKit && (fixa->tituloKit[0] || !contaPronta) && !cfTituloKitConfere(fixa, pKit->title)) pKit = NULL;
    if (!pKit && !cfContaPodeSerDona(fixa, pConta)) return 0;
  }
  if (!contaPronta) {
    if (cfContaPodeSerDona(fixa, pConta)) return 0;
    pConta = NULL;
  }
  if (!pConta && pKit && !contaPronta &&
      (uso == CF_MIGRAR || (!fixa->destinoKit[0] && fixa->titulo[0] && strcmp(fixa->titulo, pKit->title)))) return 0;
  *ehKitOut = cfEscolherKit(fixa, pConta, pKit);
  return pConta || pKit;
}

static int cfClassificarNoKitAnterior(const CfFixa *fixa, int p, CfEstadoKit estadoKit,
                                      const ColFolder *pastas, int n, int *ehKitOut) {
  *ehKitOut = 0;
  int temDestino = fixa->destinoKit[0] != 0;
  if (!idSinteticoKit(fixa->id) || (estadoKit == CF_KIT_AUSENTE && !temDestino)) return 1;
  const ColFolder *pConta, *pKit;
  int contaPronta = cfContaPronta(p);
  cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
  if (!contaPronta) {
    if (cfContaPodeSerDona(fixa, pConta)) return 0;
    pConta = NULL;
  }
  if (temDestino && !contaPronta) return 0;
  // As pastas publicadas podem pertencer a um kit anterior ao JSON em disco.
  pKit = NULL;
  if (temDestino) pKit = cfKitPorDestino(fixa, pastas, n);
  else for (int i = 0; i < n; i++)
    if (!strcmp(pastas[i].id, fixa->id)) { pKit = &pastas[i]; break; }
  // Um kit novo nao prova o conteudo do arquivo ilegivel. So recupera um
  // pino como kit se coincidirem ID e titulo; sem evidencia, guarda o pino.
  if (estadoKit == CF_KIT_ILEGIVEL) {
    if (!pKit || !cfTituloKitConfere(fixa, pKit->title)) pKit = NULL;
    if (!pConta && !pKit) return 0;
  }
  if (!pConta && !contaPronta && (!pKit || !fixa->titulo[0] || strcmp(fixa->titulo, pKit->title))) return 0;
  if (temDestino && pKit && fixa->tituloKit[0] && !cfTituloKitConfere(fixa, pKit->title)) pKit = NULL;
  if (temDestino && !pKit && !cfContaPodeSerDona(fixa, pConta)) return 0;
  *ehKitOut = !pConta && !pKit ? 1 : cfEscolherKit(fixa, pConta, pKit);
  return 1;
}

static int cfPinLegado(const CfFixa *fixa, int p, int *kitEstado, CfUsoLegado uso, char *dst, size_t tam) {
  int ehKit;
  if (fixa->legado && !strcmp(fixa->destinoKit, CF_DESFIXAR_SYNC)) return 0;
  return cfClassificarLegado(fixa, p, kitEstado, uso, &ehKit) &&
      cfPinId(cfIdDeOrigem(fixa, ehKit), ehKit, dst, tam);
}

int cf_precisa_migrar(void) {
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  int precisa = cfPerfil == perfis_ativo() && cfTemLegado();
  pthread_mutex_unlock(&cfTrava);
  return precisa;
}

#define CF_CHAVE_MIGRACAO (sizeof CF_PREFIXO - 1 + sizeof CF_LEGADO_ESC - 1 + sizeof ((ColFolder *)0)->id)

typedef struct {
  OvEstado vistos;
  char antes[CF_MAX][CF_CHAVE_MIGRACAO];
  char depois[CF_MAX][CF_CHAVE_MIGRACAO];
  int n, vistosMudaram;
} CfMigracao;

static int cfPersistirMigracao(void *contexto, const DadosGravacao *fileiras) {
  CfMigracao *m = contexto;
  char nome[64], buf[CF_TXT_MAX], nomeOv[64], bufOv[OV_TXT_MAX];
  DadosGravacao gravacoes[3];
  int n = 0;
  if (fileiras) gravacoes[n++] = *fileiras;
  cfNome(nome, sizeof nome, cfPerfil);
  cfSerializar(buf, sizeof buf);
  gravacoes[n++] = (DadosGravacao){ nome, buf };
  if (m->vistosMudaram) {
    ovNome(nomeOv, sizeof nomeOv, cfPerfil);
    ovSerializar(&m->vistos, bufOv, sizeof bufOv);
    gravacoes[n++] = (DadosGravacao){ nomeOv, bufOv };
  }
  return dados_gravar_lote(gravacoes, n);
}

static int cfTemLegadoRelacionado(const CfFixa *fixa, int n) {
  size_t plen = sizeof CF_CONTA_ESC - 1;
  const char *id = fixa->id;
  while (!strncmp(id, CF_CONTA_ESC, plen)) {
    id += plen;
    for (int i = 0; i < n; i++)
      if (cfFixas[i].legado && !strcmp(cfFixas[i].id, id)) return 1;
  }
  return 0;
}

static void cfFiltrarNormalizacoes(int *normalizar, int *descartar, int *fundir,
                                   const char ids[][CF_ID_MAX], int n) {
  for (int i = 0; i < n; i++) {
    if (!normalizar[i]) continue;
    for (int j = 0; j < i; j++) {
      if (normalizar[j] && !cfFixas[i].legado && !cfFixas[j].legado &&
          !strcmp(cfFixas[i].id, cfFixas[j].id) &&
          !strcmp(cfFixas[i].titulo, cfFixas[j].titulo) && !strcmp(ids[i], ids[j])) {
        descartar[i] = 1;
        normalizar[i] = 0;
        break;
      }
    }
  }
  int mudou;
  do {
    mudou = 0;
    for (int i = 0; i < n; i++) {
      if (!normalizar[i]) continue;
      for (int j = 0; j < n; j++) {
        if (i == j || descartar[j] || cfFixas[j].legado) continue;
        const char *idFinal = normalizar[j] ? ids[j] : cfFixas[j].id;
        if (!strcmp(ids[i], idFinal)) {
          if (!strcmp(cfFixas[i].titulo, cfFixas[j].titulo)) continue;
          normalizar[i] = 0;
          mudou = 1;
          break;
        }
      }
    }
  } while (mudou);
  int corroborada[CF_MAX] = {0};
  for (int i = 0; i < n; i++) {
    if (!normalizar[i]) continue;
    for (int j = i + 1; j < n; j++) {
      if (!normalizar[j] || cfFixas[i].legado || cfFixas[j].legado) continue;
      if (!strcmp(ids[i], cfFixas[j].id) || !strcmp(ids[j], cfFixas[i].id))
        corroborada[i] = corroborada[j] = 1;
    }
  }
  for (int i = 0; i < n; i++) {
    if (!normalizar[i] || corroborada[i] || cfTemLegadoRelacionado(&cfFixas[i], n)) continue;
    for (int j = 0; j < n; j++) {
      if (i == j || normalizar[j] || descartar[j] || cfFixas[j].legado ||
          strcmp(cfFixas[i].titulo, cfFixas[j].titulo) || strcmp(ids[i], cfFixas[j].id)) continue;
      corroborada[i] = 1;
      break;
    }
    if (!corroborada[i]) normalizar[i] = 0;
  }
  for (int i = 0; i < n; i++) {
    if (!normalizar[i]) continue;
    for (int j = 0; j < n; j++) {
      if (i == j || descartar[j] || cfFixas[j].legado ||
          strcmp(cfFixas[i].titulo, cfFixas[j].titulo)) continue;
      const char *idFinal = normalizar[j] ? ids[j] : cfFixas[j].id;
      if (strcmp(ids[i], idFinal)) continue;
      if (!normalizar[j] || j < i) {
        fundir[i] = 1;
        break;
      }
    }
  }
}

// Colecoes -> fileiras -> fixacoes -> dados. nPastasKit < 0 e leitura
// passiva; a reconciliacao recebe as pastas do JSON anterior em disco.
static int cfMigrarTrancado(int p, int temKitDisco, const ColFolder *pastasKit, int nPastasKit,
                           int forcarVersao2, const char *kitAlternado) {
  if (fil_perfil_trancado && !fil_perfil_trancado(p)) return 0;
  CfEstado estado;
  cfSalvarEstado(&estado);
  if (!cfCarregar(p)) return 0;
  int eraVersao1 = cfVersao == 1;
  int normalizar[CF_MAX] = {0};
  int descartar[CF_MAX] = {0};
  int fundir[CF_MAX] = {0};
  char idsNormalizados[CF_MAX][CF_ID_MAX] = {{0}};
  int nNormalizados = 0;
  for (int i = 0; i < cfN; i++) {
    int r = cfPinContaNormalizado(&cfFixas[i], p, idsNormalizados[i], sizeof idsNormalizados[i]);
    if (r < 0) { cfRestaurarEstado(&estado); return 0; }
    normalizar[i] = r;
  }
  cfFiltrarNormalizacoes(normalizar, descartar, fundir, idsNormalizados, cfN);
  for (int i = 0; i < cfN; i++) nNormalizados += normalizar[i];

  int ehKit[CF_MAX], decidiu[CF_MAX], removerAposSync[CF_MAX] = {0};
  int ordem[CF_MAX], nLegadas = 0, nDecididas = 0;
  int kitEstado = temKitDisco == 2 ? 2 : CF_KIT_CONSULTAR;
  for (int i = 0; i < cfN; i++) {
    if (!cfFixas[i].legado) continue;
    int desfixar = !strcmp(cfFixas[i].destinoKit, CF_DESFIXAR_SYNC);
    if (desfixar) {
      decidiu[i] = cfLegadoContaDesfixacaoConfirmada(&cfFixas[i], p);
      ehKit[i] = 0;
      removerAposSync[i] = decidiu[i];
    } else {
      decidiu[i] = nPastasKit < 0 ? cfClassificarLegado(&cfFixas[i], p, &kitEstado, CF_MIGRAR, &ehKit[i]) :
          cfClassificarNoKitAnterior(&cfFixas[i], p, temKitDisco, pastasKit, nPastasKit, &ehKit[i]);
    }
    // O gesto sobre a pasta do kit confirma sua origem se nao houver empate. Antes
    // de desafixar, devolve as preferencias a mesma chave que sera refixada.
    if (!desfixar && !decidiu[i] && kitAlternado && !strcmp(cfIdDeOrigem(&cfFixas[i], 1), kitAlternado) &&
        cfClassificarLegado(&cfFixas[i], p, &kitEstado, CF_ALTERNAR, &ehKit[i]) && ehKit[i])
      decidiu[i] = 1;
    nDecididas += decidiu[i];
    // As chaves de origem tem o mesmo prefixo. Libera a mais longa primeiro
    // para que um ID literal "legado:..." saia antes de receber o pino pendente.
    int j = nLegadas++;
    while (j > 0 && strlen(cfFixas[ordem[j - 1]].id) < strlen(cfFixas[i].id)) {
      ordem[j] = ordem[j - 1];
      j--;
    }
    ordem[j] = i;
  }
  if (!nDecididas && !nNormalizados && (!forcarVersao2 || !eraVersao1)) {
    if (estado.versao != cfVersao || cfPerfil != estado.perfil || cfN != estado.n ||
        memcmp(cfFixas, estado.fixas, (size_t)cfN * sizeof *cfFixas)) {
      cfRev++;
      if (estado.perfil == p && ov.perfil == p) {
        ov.perfil = -1;
        ovRev++;
      }
    }
    return 1;
  }
  CfMigracao *m = calloc(1, sizeof *m);
  if (!m) {
    cfRestaurarEstado(&estado);
    return 0;
  }
  const char *antes[CF_MAX], *depois[CF_MAX];
  int ok = 0;
  for (int i = 0; i < cfN; i++) {
    if (descartar[i]) {
      cfFixas[i].id[0] = 0;
      continue;
    }
    if (!normalizar[i]) continue;
    CfFixa *fixa = &cfFixas[i];
    char idAnterior[CF_ID_MAX];
    snprintf(idAnterior, sizeof idAnterior, "%s", fixa->id);
    int k = m->n;
    int tamAntes = snprintf(m->antes[k], sizeof m->antes[k], CF_PREFIXO "%s", idAnterior);
    int tamDepois = snprintf(m->depois[k], sizeof m->depois[k], CF_PREFIXO "%s", idsNormalizados[i]);
    if (tamAntes < 0 || (size_t)tamAntes >= sizeof m->antes[k] ||
        tamDepois < 0 || (size_t)tamDepois >= sizeof m->depois[k]) goto fim;
    antes[k] = m->antes[k];
    depois[k] = m->depois[k];
    m->n++;
    if (fundir[i]) fixa->id[0] = 0;
    else snprintf(fixa->id, sizeof fixa->id, "%s", idsNormalizados[i]);
  }
  for (int j = 0; j < nLegadas; j++) {
    int i = ordem[j];
    CfFixa *fixa = &cfFixas[i];
    char pinId[CF_ID_MAX];
    if (decidiu[i] && !cfPinId(cfIdDeOrigem(fixa, ehKit[i]), ehKit[i], pinId, sizeof pinId)) goto fim;
    int k = m->n;
    int tamAntes = snprintf(m->antes[k], sizeof m->antes[k], CF_PREFIXO "%s%s",
                            eraVersao1 ? "" : CF_LEGADO_ESC, fixa->id);
    int tamDepois = snprintf(m->depois[k], sizeof m->depois[k], CF_PREFIXO "%s%s",
                             decidiu[i] ? "" : CF_LEGADO_ESC, decidiu[i] ? pinId : fixa->id);
    if (tamAntes < 0 || (size_t)tamAntes >= sizeof m->antes[k] ||
        tamDepois < 0 || (size_t)tamDepois >= sizeof m->depois[k]) goto fim;
    if (strcmp(m->antes[k], m->depois[k])) {
      antes[k] = m->antes[k];
      depois[k] = m->depois[k];
      m->n++;
    }
    if (!decidiu[i]) continue;
    if (removerAposSync[i]) {
      fixa->id[0] = 0;
      continue;
    }
    if (cfIndice(pinId) >= 0) fixa->id[0] = 0;
    else {
      snprintf(fixa->id, sizeof fixa->id, "%s", pinId);
      if (ehKit[i] && fixa->tituloKit[0])
        snprintf(fixa->titulo, sizeof fixa->titulo, "%s", fixa->tituloKit);
      fixa->destinoKit[0] = fixa->tituloKit[0] = 0;
      fixa->legado = 0;
    }
  }
  int w = 0;
  for (int i = 0; i < cfN; i++)
    if (cfFixas[i].id[0]) cfFixas[w++] = cfFixas[i];
  cfN = w;
  if (m->n) {
    if (!ovCarregar(p, &m->vistos)) goto fim;
    OvEstado originais = m->vistos;
    m->vistos.n = 0;
    for (int i = 0; i < originais.n; i++) {
      const char *destino = originais.chaves[i];
      for (int k = 0; k < m->n; k++) {
        if (!strcmp(originais.chaves[i], antes[k])) {
          destino = depois[k];
          break;
        }
      }
      if (ovIndice(&m->vistos, destino) >= 0) {
        m->vistosMudaram = 1;
        continue;
      }
      snprintf(m->vistos.chaves[m->vistos.n++], OV_CHAVE, "%s", destino);
      if (strcmp(originais.chaves[i], destino)) m->vistosMudaram = 1;
    }
  }
  if (fil_renomear_chaves) ok = fil_renomear_chaves(antes, depois, m->n, cfPersistirMigracao, m);
  else ok = cfPersistirMigracao(m, NULL);
  if (ok) {
    cfVersao = 2;
    cfRev++;
    if (m->n) {
      ov = m->vistos;
      ovRev++;
    }
  }
fim:
  if (!ok) cfRestaurarEstado(&estado);
  free(m);
  return ok;
}

int cf_migrar_legado_no_lote(int p, CfEstadoKit estadoKit, const ColFolder *pastasKit, int nPastasKit) {
  return cfMigrarTrancado(p, estadoKit, pastasKit, nPastasKit, 1, NULL);
}

static int cfMigrarPassivo(void *contexto) {
  return cfMigrarTrancado(perfis_ativo(), *(const int *)contexto, NULL, -1, 0, NULL);
}

static int cfMigrarComFileiras(void *contexto) {
  return cf_lote_executar(cfMigrarPassivo, contexto);
}

static int cfMigrarComColecoes(void *contexto) {
  return fil_lote_executar ? fil_lote_executar(cfMigrarComFileiras, contexto) : cfMigrarComFileiras(contexto);
}

int cf_migrar_legado(int temKitDisco) {
  return cfSobColecoes(cfMigrarComColecoes, &temKitDisco);
}

typedef struct {
  const char *pinId;
  CfUsoLegado uso;
} CfConsulta;

static int cfFixadaLegada(void *contexto) {
  const CfConsulta *consulta = contexto;
  const char *pinId = consulta->pinId;
  int fixada = 0;
  pthread_mutex_lock(&cfTrava);
  if (cfGarantir()) {
    int kitEstado = CF_KIT_CONSULTAR;
    fixada = cfIndice(pinId) >= 0;
    for (int i = 0; i < cfN && !fixada; i++) {
      char pin[CF_ID_MAX];
      fixada = cfFixas[i].legado && cfPinLegado(&cfFixas[i], cfPerfil, &kitEstado, consulta->uso, pin, sizeof pin) &&
               !strcmp(pin, pinId);
    }
  }
  pthread_mutex_unlock(&cfTrava);
  return fixada;
}

static int cfFixada(const char *pinId, CfUsoLegado uso) {
  if (!pinId || !*pinId) return 0;
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  int legado = cfTemLegado();
  int fixada = cfIndice(pinId) >= 0, pendente = 0;
  for (int i = 0; i < cfN && !pendente; i++) {
    const CfFixa *fixa = &cfFixas[i];
    char destino[CF_ID_MAX];
    pendente = fixa->legado && !strcmp(fixa->destinoKit, CF_DESFIXAR_SYNC) &&
        cfPinId(fixa->id, 0, destino, sizeof destino) && !strcmp(destino, pinId);
  }
  pthread_mutex_unlock(&cfTrava);
  if (pendente) return 0;
  CfConsulta consulta = { pinId, uso };
  return !fixada && legado ? cfSobColecoes(cfFixadaLegada, &consulta) : fixada;
}

int cf_fixada(const char *pinId) {
  return cfFixada(pinId, CF_EXIBIR);
}

int cf_fixada_para_alternar(const char *pinId) {
  return cfFixada(pinId, CF_ALTERNAR);
}

int cf_fixada_pasta(const ColFolder *pasta) {
  char pinId[CF_ID_MAX];
  return cf_pin_id_pasta(pasta, pinId, sizeof pinId) && cf_fixada_para_alternar(pinId);
}

typedef struct {
  const ColFolder *pasta;
  char pinId[CF_ID_MAX];
  int ligar, bloqueado;
} CfAlternancia;

static int cfAlternarTrancado(void *contexto) {
  CfAlternancia *op = contexto;
  const ColFolder *pasta = op->pasta;
  CfEstado antes;
  cfSalvarEstado(&antes);
  int p = perfis_ativo();
  if ((fil_perfil_trancado && !fil_perfil_trancado(p)) || !cfCarregar(p)) return 0;
  int ehKit = cf_pasta_de_kit(pasta);
  if (ehKit) {
    char nome[48];
    size_t tam;
    DadosLerEstado estado;
    snprintf(nome, sizeof nome, "kit-home-p%d.json", p);
    char *json = dados_ler_bytes(nome, &tam, &estado);
    int corresponde = estado == DADOS_LER_OK && fil_kit_corresponde(p, json, tam);
    free(json);
    if (!corresponde) goto falha;
  }
  if (cfTemLegado()) {
    if (!cfMigrarTrancado(p, -1, NULL, -1, 1, ehKit ? op->pinId : NULL)) goto falha;
    cfSalvarEstado(&antes);
  }
  int conflitoOffline = cfPinOfflineConflitante(p, op->pinId);
  int alvoLegado = 0;
  if (conflitoOffline) {
    int alvoIdentificado = 0;
    for (int i = 0; i < cfN; i++) {
      const CfFixa *fixa = &cfFixas[i];
      int corresponde = fixa->legado ? cfLegadoContaOfflineCorresponde(fixa, p, op->pinId) :
          !strcmp(fixa->id, op->pinId);
      if (corresponde && !strcmp(fixa->titulo, pasta->title)) {
        alvoIdentificado = 1;
        if (fixa->legado) alvoLegado = 1;
      }
    }
    if (!alvoIdentificado) {
      op->bloqueado = 1;
      return 1;
    }
  }
  int w = 0, kitEstado = CF_KIT_CONSULTAR, desfixacaoPendente = 0, cancelouDesfixacao = 0;
  for (int i = 0; i < cfN; i++) {
    CfFixa *fixa = &cfFixas[i];
    char pin[CF_ID_MAX];
    if (conflitoOffline) {
      int corresponde = fixa->legado ? cfLegadoContaOfflineCorresponde(fixa, p, op->pinId) :
          !strcmp(fixa->id, op->pinId);
      if (corresponde && !strcmp(fixa->titulo, pasta->title)) {
        if (fixa->legado) {
          if (!strcmp(fixa->destinoKit, CF_DESFIXAR_SYNC)) {
            fixa->destinoKit[0] = fixa->tituloKit[0] = 0;
            cancelouDesfixacao = 1;
          } else {
            snprintf(fixa->destinoKit, sizeof fixa->destinoKit, "%s", CF_DESFIXAR_SYNC);
            fixa->tituloKit[0] = 0;
            desfixacaoPendente = 1;
          }
          cfFixas[w++] = *fixa;
          continue;
        }
        continue;
      }
    } else if (fixa->legado) {
      if (cfPinLegado(fixa, p, &kitEstado, CF_ALTERNAR, pin, sizeof pin) && !strcmp(pin, op->pinId)) continue;
    } else if (!strcmp(fixa->id, op->pinId)) continue;
    cfFixas[w++] = *fixa;
  }
  op->ligar = desfixacaoPendente ? 0 : cancelouDesfixacao ? 1 : w == cfN;
  if (alvoLegado && !desfixacaoPendente && !cancelouDesfixacao && w == cfN) {
    op->bloqueado = 1;
    return 1;
  }
  cfN = w;
  if (op->ligar && !cancelouDesfixacao) {
    if (cfN == CF_MAX) goto falha;
    snprintf(cfFixas[cfN].id, sizeof cfFixas[cfN].id, "%s", op->pinId);
    snprintf(cfFixas[cfN].titulo, sizeof cfFixas[cfN].titulo, "%s", pasta->title);
    cfFixas[cfN].destinoKit[0] = cfFixas[cfN].tituloKit[0] = 0;
    cfFixas[cfN++].legado = 0;
  }
  if (!cfGravar()) goto falha;
  cfRev++;
  return 1;

falha:
  cfRestaurarEstado(&antes);
  return 0;
}

static int cfAlternarComFileiras(void *contexto) {
  return cf_lote_executar(cfAlternarTrancado, contexto);
}

static int cfAlternarComColecoes(void *contexto) {
  CfAlternancia *op = contexto;
  if (!cf_pin_id_pasta(op->pasta, op->pinId, sizeof op->pinId)) return 0;
  return fil_lote_executar ? fil_lote_executar(cfAlternarComFileiras, contexto) : cfAlternarComFileiras(contexto);
}

int cf_alternar(const ColFolder *pasta) {
  CfAlternancia op = { .pasta = pasta };
  if (!cfSobColecoes(cfAlternarComColecoes, &op)) return 0;
  if (op.bloqueado) {
    printf("[colfixada] conflito offline, sem alteracao %s\n", op.pinId);
    fflush(stdout);
    return 0;
  }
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

typedef struct {
  const CfFixa *fixa;
  char *dst;
  unsigned tam;
} CfResolucao;

static int cfResolverCorrente(void *contexto) {
  const CfResolucao *r = contexto;
  pthread_mutex_lock(&cfTrava);
  int conflito = cfPinConflitoOffline(r->fixa, perfis_ativo(), r->fixa->id);
  pthread_mutex_unlock(&cfTrava);
  if (conflito) return 0;
  snprintf(r->dst, r->tam, "%s", r->fixa->id);
  return 1;
}

static int cfResolverLegado(void *contexto) {
  const CfResolucao *r = contexto;
  int kitEstado = CF_KIT_CONSULTAR;
  pthread_mutex_lock(&cfTrava);
  int resolvido = cfPinLegado(r->fixa, perfis_ativo(), &kitEstado, CF_EXIBIR, r->dst, r->tam);
  pthread_mutex_unlock(&cfTrava);
  return resolvido;
}

static int cfResolverId(const CfFixa *fixa, char *dst, unsigned tam) {
  if (!dst || !tam) return 0;
  dst[0] = 0;
  if (!fixa->id[0]) return 0;
  if (!fixa->legado) {
    CfResolucao r = { fixa, dst, tam };
    return cfSobColecoes(cfResolverCorrente, &r);
  }
  CfResolucao r = { fixa, dst, tam };
  return cfSobColecoes(cfResolverLegado, &r);
}

int cf_id(int i, char *dst, unsigned tam) {
  CfFixa fixa = cfCopiar(i);
  return cfResolverId(&fixa, dst, tam);
}

const ColFolder *cf_buscar_pasta_qualificada(const char *pinId) {
  if (!pinId || !*pinId) return NULL;
  const char *id;
  int ehKit;
  cf_decodificar_pin_id(pinId, &id, &ehKit);
  for (int k = 0, n = col_n(); k < n; k++) {
    const ColFolder *f = col_folder(k);
    if (f && !strcmp(f->id, id) && cf_pasta_de_kit(f) == ehKit) return f;
  }
  return NULL;
}

const ColFolder *cf_buscar_pasta(const char *pinId) {
  if (!pinId || !*pinId) return NULL;
  CfFixa fixa = {0};
  pthread_mutex_lock(&cfTrava);
  if (cfGarantir() && cfTemLegado()) {
    for (int i = 0; i < cfN; i++)
      if (cfFixas[i].legado && !strcmp(cfFixas[i].id, pinId)) {
        fixa = cfFixas[i];
        break;
      }
  }
  pthread_mutex_unlock(&cfTrava);
  if (!fixa.id[0]) return cf_buscar_pasta_qualificada(pinId);
  char canonico[CF_ID_MAX];
  return cfResolverId(&fixa, canonico, sizeof canonico) ? cf_buscar_pasta_qualificada(canonico) : NULL;
}

const ColFolder *cf_pasta(int i) {
  char pinId[CF_ID_MAX];
  return cf_id(i, pinId, sizeof pinId) ? cf_buscar_pasta_qualificada(pinId) : NULL;
}

void cf_titulo(int i, char *dst, unsigned tam) {
  CfFixa fixa = cfCopiar(i);
  char pinId[CF_ID_MAX];
  const ColFolder *f = cfResolverId(&fixa, pinId, sizeof pinId) ? cf_buscar_pasta_qualificada(pinId) : NULL;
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
    if (!cfCarregar(p)) { cfPerfil = -1; cfN = 0; cfVersao = 2; }
    cfRev++;
  }
  pthread_mutex_unlock(&cfTrava);
}

void cf_esquecer(void) {
  pthread_mutex_lock(&cfTrava);
  cfN = 0;
  cfPerfil = perfis_ativo();
  cfVersao = 2;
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
