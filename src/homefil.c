// Opcoes de FILEIRA da Home 2.1 (design/2.1/home.html): "vistos ocultos" (#366),
// colecao fixada como fileira propria, e ocultar/mover uma fileira pela chave.
// Escolhas LOCAIS e por perfil (ocultavistos*.txt, colfixada*.txt): o servidor
// nao conhece nenhuma delas (NOTAS.md, perguntas em aberto 4), entao nada daqui
// vai para a conta.
#include "homefil.h"
#include "fileiras.h"
#include "catalogo.h"
#include "addons.h"
#include <limits.h>
#include <stdint.h>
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

static void ovRemover(OvEstado *v, int i) {
  v->n--;
  if (i < v->n)
    memmove(v->chaves[i], v->chaves[i + 1], (size_t)(v->n - i) * OV_CHAVE);
}

static int ovAplicarMapas(OvEstado *v, const FilRemapeamento *mapas, int n, int *mudou) {
  for (int m = 0; m < n; m++)
    if (!mapas[m].antes || !mapas[m].depois || mapas[m].n < 0) return 0;
  OvEstado resultado = { .perfil = v->perfil };
  for (int i = 0; i < v->n; i++) {
    char atual[OV_CHAVE], remapeado[OV_CHAVE];
    snprintf(atual, sizeof atual, "%s", v->chaves[i]);
    int remove = 0;
    for (int m = 0; m < n && !remove; m++) {
      const FilRemapeamento *mapa = &mapas[m];
      int j = -1;
      if (!mapa->prefixo) {
        for (j = 0; j < mapa->n; j++) if (!strcmp(atual, mapa->antes[j])) break;
        if (j == mapa->n) continue;
      } else {
        size_t prefixo = strlen(mapa->prefixo);
        if (strncmp(atual, mapa->prefixo, prefixo)) continue;
        for (j = 0; j < mapa->n; j++) if (!strcmp(atual + prefixo, mapa->antes[j])) break;
        if (j == mapa->n) {
          remove = 1;
          break;
        }
      }
      int tam = mapa->prefixo ?
          snprintf(remapeado, sizeof remapeado, "%s%s", mapa->prefixo, mapa->depois[j]) :
          snprintf(remapeado, sizeof remapeado, "%s", mapa->depois[j]);
      if (tam < 0 || (size_t)tam >= sizeof remapeado) return 0;
      if (strcmp(atual, remapeado)) *mudou = 1;
      strcpy(atual, remapeado);
    }
    if (remove) {
      *mudou = 1;
      continue;
    }
    if (ovIndice(&resultado, atual) >= 0) {
      *mudou = 1;
      continue;
    }
    snprintf(resultado.chaves[resultado.n++], OV_CHAVE, "%s", atual);
  }
  if (resultado.n != v->n) *mudou = 1;
  *v = resultado;
  return 1;
}

int ov_reconciliar_lote(int p, const FilRemapeamento *mapas, int n,
                        DadosPersistir persistir, void *contexto) {
  if (p < 1 || n < 0 || (n && !mapas) || !persistir) return 0;
  OvEstado novo = {0};
  if (!ovCarregar(p, &novo)) return 0;
  int mudou = 0;
  if (!ovAplicarMapas(&novo, mapas, n, &mudou)) return 0;
  char nome[64], buf[OV_TXT_MAX];
  DadosGravacao gravacao;
  const DadosGravacao *salvar = NULL;
  if (mudou) {
    ovNome(nome, sizeof nome, p);
    ovSerializar(&novo, buf, sizeof buf);
    gravacao = (DadosGravacao){ nome, buf };
    salvar = &gravacao;
  }
  if (!persistir(contexto, salvar)) return 0;
  int cacheMudou = ov.perfil != p || ov.n != novo.n ||
      memcmp(ov.chaves, novo.chaves, (size_t)novo.n * OV_CHAVE) != 0;
  if (cacheMudou) {
    ov = novo;
    ovRev++;
  }
  return 1;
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
  // Vazio: identidade original. "-": nenhum destino de kit valido.
  char destinoKit[sizeof ((ColFolder *)0)->id], tituloKit[sizeof ((ColFolder *)0)->title];
  char fontesKit[17];
  int legado;
} CfFixa;

typedef struct {
  const ColFolder *pastas;
  int n;
} CfKitCabecalhoAlvo;

static CfFixa cfFixas[CF_MAX];
static int  cfN;
static int  cfPerfil = -1;
static unsigned cfRev;
static int cfVersao = 2;
static const CfKitCabecalhoAlvo *cfKitCabecalhoAlvo;

// Leitores antigos pulam linhas com ID vazio, sem consumir uma vaga.
#define CF_CABECALHO_ANTIGO "#cf2"
#define CF_CABECALHO "\t" CF_CABECALHO_ANTIGO
#define CF_LEGADO_ESC "legado:"
// O leitor #cf2 anterior ignora a linha de extensao porque ela nao tem ID.
#define CF_DESTINO_KIT "\t#kit:"

static int idSinteticoKit(const char *id);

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
  CfFixa destino = {0};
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
      if (!nul &&
          ((lim - s == sizeof CF_CABECALHO - 1 && !memcmp(s, CF_CABECALHO, sizeof CF_CABECALHO - 1)) ||
           (lim - s == sizeof CF_CABECALHO_ANTIGO - 1 &&
            !memcmp(s, CF_CABECALHO_ANTIGO, sizeof CF_CABECALHO_ANTIGO - 1)))) {
        s = eol ? eol + 1 : fim;
        continue;
      }
      cfVersao = 1;
    }
    size_t nId = (size_t)((tab ? tab : lim) - s);
    size_t nTi = tab ? (size_t)(lim - tab - 1) : 0;
    if (cfVersao == 2 && !nul && lim - s >= sizeof CF_DESTINO_KIT - 1 &&
        !memcmp(s, CF_DESTINO_KIT, sizeof CF_DESTINO_KIT - 1)) {
      const char *id = s + sizeof CF_DESTINO_KIT - 1;
      const char *sep = memchr(id, '\t', (size_t)(lim - id));
      size_t n = (size_t)((sep ? sep : lim) - id);
      destino = (CfFixa){0};
      if (n < sizeof destino.destinoKit) {
        memcpy(destino.destinoKit, id, n);
        if (strcmp(destino.destinoKit, "-") && strcmp(destino.destinoKit, "-?") &&
            !idSinteticoKit(destino.destinoKit)) destino.destinoKit[0] = 0;
        const size_t digitos = sizeof destino.fontesKit - 1;
        if (sep && lim - sep > digitos + 2 && sep[1] == '@' && sep[digitos + 2] == '\t' &&
            strspn(sep + 2, "0123456789abcdef") == digitos) {
          memcpy(destino.fontesKit, sep + 2, digitos);
          sep += digitos + 2;
        }
        if (sep && lim - sep - 1 < sizeof destino.tituloKit)
          memcpy(destino.tituloKit, sep + 1, (size_t)(lim - sep - 1));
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
      cfFixas[cfN] = legado ? destino : (CfFixa){0};
      memcpy(cfFixas[cfN].id, s, nId); cfFixas[cfN].id[nId] = 0;
      memcpy(cfFixas[cfN].titulo, tab ? tab + 1 : "", nTi); cfFixas[cfN].titulo[nTi] = 0;
      cfFixas[cfN++].legado = legado;
    }
    destino = (CfFixa){0};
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

// Compare with planned destinations, not keys another pin will vacate.
static int cfIndiceFuturo(const char *pastaId, int ignorar,
                          char corrigidas[CF_MAX][CF_ID_MAX]) {
  for (int i = 0; i < cfN; i++) {
    if (i == ignorar || cfFixas[i].legado || !cfFixas[i].id[0]) continue;
    const char *destino = corrigidas[i][0] ? corrigidas[i] : cfFixas[i].id;
    if (!strcmp(destino, pastaId)) return i;
  }
  return -1;
}

#define CF_TXT_MAX (CF_MAX * (sizeof cfFixas[0].id + sizeof cfFixas[0].titulo + sizeof CF_LEGADO_ESC - 1 \
                    + sizeof CF_DESTINO_KIT - 1 + sizeof cfFixas[0].destinoKit + sizeof cfFixas[0].tituloKit \
                    + sizeof cfFixas[0].fontesKit + 2) \
                    + sizeof CF_CABECALHO + 1)

static int cfCabecalhoTabuladoSeguro(void);

static void cfSerializar(char *buf, size_t tam) {
  buf[0] = 0;
  if (!cfN) return;
  const char *cabecalho = cfCabecalhoTabuladoSeguro() ? CF_CABECALHO "\n" : CF_CABECALHO_ANTIGO "\n";
  size_t uso = (size_t)snprintf(buf, tam, "%s", cabecalho);
  for (int i = 0; i < cfN; i++) {
    const CfFixa *fixa = &cfFixas[i];
    if (fixa->legado && fixa->destinoKit[0])
      uso += (size_t)snprintf(buf + uso, tam - uso, CF_DESTINO_KIT "%s%s%s%s%s\n", fixa->destinoKit,
                              fixa->fontesKit[0] ? "\t@" : "", fixa->fontesKit,
                              fixa->tituloKit[0] || fixa->fontesKit[0] ? "\t" : "", fixa->tituloKit);
    uso += (size_t)snprintf(buf + uso, tam - uso, "%s%s\t%s\n",
                            fixa->legado ? CF_LEGADO_ESC : "", fixa->id, fixa->titulo);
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

void *cf_salvar_estado_lote(void) {
  CfEstado *estado = malloc(sizeof *estado);
  if (estado) cfSalvarEstado(estado);
  return estado;
}

void cf_restaurar_estado_lote(void *estado) {
  if (!estado) return;
  cfRestaurarEstado(estado);
  free(estado);
}

void cf_descartar_estado_lote(void *estado) {
  free(estado);
}

int cf_lote_executar(int (*fn)(void *), void *contexto) {
  pthread_mutex_lock(&cfTrava);
  int ok = dados_lote_executar(fn, contexto);
  pthread_mutex_unlock(&cfTrava);
  return ok;
}

static const ColFolder *cfPastaPorId(const ColFolder *pastas, int n, const char *id) {
  for (int i = 0; i < n; i++) if (!strcmp(pastas[i].id, id)) return &pastas[i];
  return NULL;
}

static void cfProcurarOrigens(int perfil, const char *id, const ColFolder **conta, const ColFolder **kit);
static int cfContaPronta(int p);

static int cfGrupoKitConhecido(const ColFolder *pastas, int n, const char *id) {
  if (!idSinteticoKit(id)) return 0;
  const char *s = id + sizeof "kit_" - 1;
  unsigned grupoAlvo = 0;
  while (*s >= '0' && *s <= '9') {
    unsigned digito = (unsigned)(*s++ - '0');
    if (grupoAlvo > (UINT_MAX - digito) / 10) return 0;
    grupoAlvo = grupoAlvo * 10 + digito;
  }
  if (*s++ != '_') return 0;
  unsigned grupoAtual = UINT_MAX;
  for (int i = 0; i < n; i++) {
    if (i == 0 || strcmp(pastas[i - 1].group, pastas[i].group)) {
      if (grupoAtual == UINT_MAX) grupoAtual = 0;
      else grupoAtual++;
    }
    if (grupoAtual == grupoAlvo) return 1;
  }
  return 0;
}

static void cfTituloDoKit(char *dst, size_t tam, const ColFolder *pasta) {
  snprintf(dst, tam, "%s", pasta->title);
  for (char *s = dst; *s; s++) if (*s == '\r' || *s == '\n') *s = ' ';
}

static int cfTituloConfere(const ColFolder *pasta, const char *titulo) {
  char salvo[sizeof pasta->title];
  if (!pasta) return 0;
  cfTituloDoKit(salvo, sizeof salvo, pasta);
  return !strcmp(salvo, titulo);
}

// A URL do addon pode ser resolvida ao publicar a pasta. Usa o ID do
// manifesto, quando presente, para a assinatura sobreviver a essa resolucao.
static uint64_t cfFontesKit(const ColFolder *pasta) {
  uint64_t hash = UINT64_C(14695981039346656037);
  for (int i = 0; i < pasta->nSources; i++) {
    const ColSource *f = &pasta->sources[i];
    char ids[80];
    snprintf(ids, sizeof ids, "%ld/%ld/%d", f->tmdbId, f->traktLista, f->traktPropria);
    const char *campos[] = { f->prov, f->addonId[0] ? f->addonId : f->base, f->type,
      f->catId, f->genre, f->tmdbTipo, ids, f->midia, f->ordenar, f->ordem, f->filtros };
    for (size_t k = 0; k < sizeof campos / sizeof campos[0]; k++) {
      const unsigned char *s = (const unsigned char *)campos[k];
      do { hash = (hash ^ *s) * UINT64_C(1099511628211); } while (*s++);
    }
  }
  return hash;
}

static void cfFormatarFontes(char *dst, size_t tam, const ColFolder *pasta) {
  snprintf(dst, tam, "%016llx", (unsigned long long)cfFontesKit(pasta));
}

static int cfDestinoConfere(const CfFixa *fixa, const ColFolder *pasta) {
  char fontes[sizeof fixa->fontesKit];
  if (!cfTituloConfere(pasta, fixa->tituloKit)) return 0;
  if (!fixa->fontesKit[0]) return 1;
  cfFormatarFontes(fontes, sizeof fontes, pasta);
  return !strcmp(fontes, fixa->fontesKit);
}

static const ColFolder *cfBuscarDestinoUnico(const CfFixa *fixa, const ColFolder *pastas, int n) {
  const ColFolder *encontrada = NULL;
  if (!fixa->fontesKit[0]) return NULL;
  for (int i = 0; i < n; i++) {
    if (!cfDestinoConfere(fixa, &pastas[i])) continue;
    if (encontrada) return NULL;
    encontrada = &pastas[i];
  }
  return encontrada;
}

static int cfReconciliarDestino(CfFixa *fixa, const FilRemapeamento *mapa, const CfKitAnterior *anterior,
                                 const ColFolder *novas, int nNovas, unsigned paresPorId, int removendo) {
  if (!idSinteticoKit(fixa->id) || fixa->destinoKit[0] == '-') return 0;
  int temDestino = fixa->destinoKit[0] != 0;
  const char *origem = temDestino ? fixa->destinoKit : fixa->id;
  const char *titulo = temDestino ? fixa->tituloKit : fixa->titulo;
  if (anterior->estado == CF_KIT_AUSENTE && !(removendo && temDestino)) return 0;
  if (anterior->estado == CF_KIT_ILEGIVEL && !temDestino) {
    if (!cfGrupoKitConhecido(novas, nNovas, fixa->id)) {
      snprintf(fixa->destinoKit, sizeof fixa->destinoKit, "%s",
               cfContaPronta(cfPerfil) ? "-?" : "-");
      return 1;
    }
    return 0;
  }
  const ColFolder *pasta = cfPastaPorId(anterior->pastas, anterior->n, origem);
  if (temDestino ? !cfDestinoConfere(fixa, pasta) : (titulo[0] && !cfTituloConfere(pasta, titulo))) pasta = NULL;
  if (removendo && !temDestino) {
    const ColFolder *pConta, *pKit;
    cfProcurarOrigens(cfPerfil, fixa->id, &pConta, &pKit);
    if (pConta && pConta->nSources > 0 &&
        (!fixa->titulo[0] || cfTituloConfere(pConta, fixa->titulo))) {
      snprintf(fixa->destinoKit, sizeof fixa->destinoKit, "-");
      cfFormatarFontes(fixa->fontesKit, sizeof fixa->fontesKit, pConta);
      return 1;
    }
  }
  const ColFolder *destino = NULL;
  if (pasta) {
    size_t prefixo = sizeof "kit_" - 1;
    for (int j = 0; j < mapa->n; j++) {
      if (strcmp(origem + prefixo, mapa->antes[j])) continue;
      char id[sizeof fixa->destinoKit];
      snprintf(id, sizeof id, "kit_%s", mapa->depois[j]);
      destino = cfPastaPorId(novas, nNovas, id);
      if (destino && !(paresPorId & (1u << j)) && cfFontesKit(destino) != cfFontesKit(pasta)) destino = NULL;
      break;
    }
  } else if (temDestino) {
    if (!removendo) {
      destino = cfBuscarDestinoUnico(fixa, novas, nNovas);
      if (!destino) return 0;
    }
  } else if (!cfTituloConfere(cfPastaPorId(novas, nNovas, origem), titulo)) {
    // Uma reinstalacao divergente conserva o ultimo destino conhecido.
    return 0;
  }
  char tituloNovo[sizeof fixa->tituloKit] = "";
  char fontesNovas[sizeof fixa->fontesKit] = "";
  if (destino) {
    cfTituloDoKit(tituloNovo, sizeof tituloNovo, destino);
    cfFormatarFontes(fontesNovas, sizeof fontesNovas, destino);
  }
  if (!temDestino && destino && !strcmp(origem, destino->id) && cfTituloConfere(pasta, tituloNovo) &&
      cfFontesKit(pasta) == cfFontesKit(destino)) return 0;
  const char *idNovo = destino ? destino->id : "-";
  if (!strcmp(fixa->destinoKit, idNovo) && !strcmp(fixa->tituloKit, tituloNovo) &&
      !strcmp(fixa->fontesKit, fontesNovas)) return 0;
  snprintf(fixa->destinoKit, sizeof fixa->destinoKit, "%s", idNovo);
  snprintf(fixa->tituloKit, sizeof fixa->tituloKit, "%s", tituloNovo);
  snprintf(fixa->fontesKit, sizeof fixa->fontesKit, "%s", fontesNovas);
  return 1;
}

int cf_reconciliar_kit(const FilRemapeamento *mapa, const CfKitAnterior *anterior,
                       const ColFolder *novas, int nNovas, unsigned paresPorId, int removendo,
                       int gravarSempre, DadosPersistir persistir, void *contexto) {
  if (cfVersao == 1) return 0;
  CfEstado estado;
  cfSalvarEstado(&estado);
  static const char prefixo[] = "kit_";
  size_t plen = sizeof prefixo - 1;
  int mudou = 0, w = 0;
  for (int i = 0; i < cfN; i++) {
    if (cfFixas[i].legado) {
      mudou |= cfReconciliarDestino(&cfFixas[i], mapa, anterior, novas, nNovas, paresPorId, removendo);
    } else if (!strncmp(cfFixas[i].id, prefixo, plen)) {
      int j;
      for (j = 0; j < mapa->n; j++) if (!strcmp(cfFixas[i].id + plen, mapa->antes[j])) break;
      if (j == mapa->n) { mudou = 1; continue; }
      if (strcmp(mapa->antes[j], mapa->depois[j])) {
        snprintf(cfFixas[i].id, sizeof cfFixas[i].id, "%s%s", prefixo, mapa->depois[j]);
        mudou = 1;
      }
      if (anterior && anterior->estado == CF_KIT_LEGIVEL) {
        char idNovo[sizeof cfFixas[i].id];
        int n = snprintf(idNovo, sizeof idNovo, "%s%s", prefixo, mapa->depois[j]);
        const ColFolder *pasta = n >= 0 && (size_t)n < sizeof idNovo ?
            cfPastaPorId(novas, nNovas, idNovo) : NULL;
        if (pasta) {
          char titulo[sizeof cfFixas[i].titulo];
          cfTituloDoKit(titulo, sizeof titulo, pasta);
          if (strcmp(cfFixas[i].titulo, titulo)) {
            snprintf(cfFixas[i].titulo, sizeof cfFixas[i].titulo, "%s", titulo);
            mudou = 1;
          }
        }
      }
    }
    if (w != i) cfFixas[w] = cfFixas[i];
    w++;
  }
  cfN = w;
  char nome[64], buf[CF_TXT_MAX];
  DadosGravacao gravacao = { nome, buf };
  if (mudou || removendo || gravarSempre) {
    CfKitCabecalhoAlvo alvo = { novas, nNovas };
    const CfKitCabecalhoAlvo *alvoAnterior = cfKitCabecalhoAlvo;
    cfKitCabecalhoAlvo = !removendo && novas && nNovas > 0 ? &alvo : NULL;
    cfNome(nome, sizeof nome, cfPerfil);
    cfSerializar(buf, sizeof buf);
    cfKitCabecalhoAlvo = alvoAnterior;
  }
  int ok = persistir(contexto, mudou || removendo || gravarSempre ? &gravacao : NULL);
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
extern __attribute__((weak)) int col_titulo_conta_existe_trancado(const char *titulo);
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

static int cfCabecalhoTabuladoSeguro(void) {
  if (!cfN || !col_conta_pronta_trancado || !cfContaPronta(cfPerfil)) return 0;
  for (int i = 0; i < cfN; i++) {
    const CfFixa *fixa = &cfFixas[i];
    if (fixa->legado || fixa->destinoKit[0] || !idSinteticoKit(fixa->id)) return 0;
    const ColFolder *conta, *kit;
    cfProcurarOrigens(cfPerfil, fixa->id, &conta, &kit);
    const ColFolder *alvo = cfKitCabecalhoAlvo ?
        cfPastaPorId(cfKitCabecalhoAlvo->pastas, cfKitCabecalhoAlvo->n, fixa->id) : kit;
    const char *tituloKit = alvo ? alvo->title : NULL;
    if (!tituloKit || (fixa->titulo[0] && strcmp(fixa->titulo, tituloKit)) ||
        (!cfKitCabecalhoAlvo && !kit)) return 0;
    if (conta && (!fixa->titulo[0] || strcmp(fixa->titulo, tituloKit) ||
                  !strcmp(fixa->titulo, conta->title))) return 0;
  }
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
  if (estado == DADOS_LER_AUSENTE) resultado = CF_KIT_AUSENTE;
  if (estado == DADOS_LER_OK)
    resultado = fil_kit_corresponde(p, json, tam) && cfTemKit() ? CF_KIT_LEGIVEL : CF_KIT_ILEGIVEL;
  free(json);
  return resultado;
}

static int cfEscolherKit(const CfFixa *fixa, const ColFolder *pConta, const ColFolder *pKit) {
  // No empate (inclusive sem titulo), preserva a fixacao da conta.
  return pKit && (!pConta || (fixa->titulo[0] && !cfTituloConfere(pConta, fixa->titulo)));
}

static int cfContaPodeSerDona(const CfFixa *fixa, const ColFolder *pConta) {
  if (!pConta) return 0;
  if (fixa->destinoKit[0] == '-' && fixa->fontesKit[0]) {
    char fontes[sizeof fixa->fontesKit];
    cfFormatarFontes(fontes, sizeof fontes, pConta);
    if (!strcmp(fixa->fontesKit, fontes)) return 1;
  }
  return !fixa->titulo[0] || cfTituloConfere(pConta, fixa->titulo);
}

static int cfTemDestinoKit(const CfFixa *fixa) {
  return fixa->destinoKit[0] && fixa->destinoKit[0] != '-';
}

static const char *cfIdClassificado(const CfFixa *fixa, int ehKit) {
  return ehKit && cfTemDestinoKit(fixa) ? fixa->destinoKit : fixa->id;
}

static const ColFolder *cfValidarKit(const CfFixa *fixa, const ColFolder *pasta) {
  if (!pasta || fixa->destinoKit[0] == '-') return NULL;
  if (cfTemDestinoKit(fixa)) return cfDestinoConfere(fixa, pasta) ? pasta : NULL;
  return !fixa->titulo[0] || cfTituloConfere(pasta, fixa->titulo) ? pasta : NULL;
}

static int cfClassificarLegado(const CfFixa *fixa, int p, int *kitEstado, int provisorio, int *ehKitOut) {
  *ehKitOut = 0;
  if (!idSinteticoKit(fixa->id)) {
    size_t prefixo = sizeof CF_CONTA_ESC - 1;
    if (strncmp(fixa->id, CF_CONTA_ESC, prefixo)) return 1;
    if (cfContaPronta(p)) return 1;
    if (!provisorio) return 0;
    const ColFolder *pConta, *pKit;
    cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
    return cfContaPodeSerDona(fixa, pConta);
  }
  if (*kitEstado == CF_KIT_CONSULTAR) *kitEstado = cfKitEstado(p);
  if (*kitEstado < 0 || *kitEstado == CF_KIT_ILEGIVEL) return 0;

  const ColFolder *pConta, *pKit;
  int contaPronta = cfContaPronta(p);
  cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
  if (cfTemDestinoKit(fixa)) {
    const ColFolder *ignorada;
    cfProcurarOrigens(p, fixa->destinoKit, &ignorada, &pKit);
  }
  pKit = *kitEstado == CF_KIT_LEGIVEL ? cfValidarKit(fixa, pKit) : NULL;
  int contaExataSemKit = contaPronta && pConta && *kitEstado == CF_KIT_AUSENTE &&
      !fixa->destinoKit[0];
  if (contaPronta && !contaExataSemKit && !cfContaPodeSerDona(fixa, pConta)) pConta = NULL;
  // Um destino remapeado tem as preferencias na chave legada ate a migracao.
  if ((provisorio && fixa->destinoKit[0]) ||
      (!contaPronta && (!provisorio || cfContaPodeSerDona(fixa, pConta)))) return 0;
  if (!contaPronta || (cfTemDestinoKit(fixa) && !pKit && !cfContaPodeSerDona(fixa, pConta))) pConta = NULL;
  *ehKitOut = cfEscolherKit(fixa, pConta, pKit);
  return pConta || pKit;
}

static int cfClassificarNoKitAnterior(const CfFixa *fixa, int p, int estadoKit,
                                      const ColFolder *pastas, int n, int kitIlegivel, int *ehKitOut) {
  *ehKitOut = 0;
  if (!idSinteticoKit(fixa->id)) {
    size_t prefixo = sizeof CF_CONTA_ESC - 1;
    return strncmp(fixa->id, CF_CONTA_ESC, prefixo) != 0 || cfContaPronta(p);
  }
  if (estadoKit == CF_KIT_AUSENTE && !fixa->destinoKit[0]) return 1;
  const ColFolder *pConta, *pKit;
  int contaPronta = cfContaPronta(p);
  cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
  if (!contaPronta) {
    if (fixa->destinoKit[0] || cfContaPodeSerDona(fixa, pConta)) return 0;
    pConta = NULL;
  }
  // As pastas publicadas podem pertencer a um kit anterior ao JSON em disco.
  const ColFolder *candidata = cfPastaPorId(pastas, n, cfIdClassificado(fixa, 1));
  pKit = cfValidarKit(fixa, candidata);
  if (contaPronta && !cfContaPodeSerDona(fixa, pConta)) pConta = NULL;
  if (!pConta && (kitIlegivel || !contaPronta) &&
      (!pKit || !fixa->titulo[0] || strcmp(fixa->titulo, pKit->title))) return 0;
  if (estadoKit == CF_KIT_ILEGIVEL) {
    // Um destino salvo so se resolve apos o commit do kit recuperado.
    if (cfTemDestinoKit(fixa)) return 0;
    if (!fixa->titulo[0]) pKit = NULL;
  }
  if (!pConta && !contaPronta && (!pKit || !fixa->titulo[0])) return 0;
  if (!pKit && cfTemDestinoKit(fixa) && !cfContaPodeSerDona(fixa, pConta)) pConta = NULL;
  if (!pConta && !pKit) {
    // Limpa o orfao do kit anterior apenas se nenhum ID corresponder.
    if (estadoKit != CF_KIT_LEGIVEL || candidata || fixa->destinoKit[0]) return 0;
    *ehKitOut = 1;
    return 1;
  }
  *ehKitOut = cfEscolherKit(fixa, pConta, pKit);
  return 1;
}

static int cfKitRenomeadoUnico(const CfFixa *fixa, int indice, int p, int temKitDisco,
                               const ColFolder *pastas, int n, int kitIlegivel,
                               char *dst, size_t tam) {
  const ColFolder *candidato = NULL;
  int usarTitulo = !cfTemDestinoKit(fixa);
  if (!kitIlegivel || !cfContaPronta(p) ||
      (fixa->destinoKit[0] == '-' && fixa->fontesKit[0]) ||
      (usarTitulo && !fixa->titulo[0]) || n <= 0) return 0;
  if (usarTitulo)
    for (int i = 0; i < cfN; i++) {
      if (i == indice || !cfFixas[i].legado || cfTemDestinoKit(&cfFixas[i]) ||
          (cfFixas[i].destinoKit[0] == '-' && cfFixas[i].fontesKit[0]) ||
          strcmp(cfFixas[i].titulo, fixa->titulo)) continue;
      return 0;
    }
  for (int i = 0; i < n; i++) {
    if (!idSinteticoKit(pastas[i].id) ||
        (usarTitulo ? strcmp(fixa->titulo, pastas[i].title) : !cfDestinoConfere(fixa, &pastas[i])))
      continue;
    if (candidato) return 0;
    candidato = &pastas[i];
  }
  if (!candidato) return 0;
  // Keep a same-title fallback from claiming a replacement that another
  // pin already identifies as a kit. An account pin may share the raw legacy ID.
  for (int i = 0; i < cfN; i++) {
    if (i == indice || strcmp(cfFixas[i].id, candidato->id)) continue;
    // A canonical unqualified kit ID is authoritative even when its saved
    // title predates the current kit; only ambiguous legacy IDs need inference.
    if (!cfFixas[i].legado) return 0;
    int outroEhKit = 0;
    if (!cfClassificarNoKitAnterior(&cfFixas[i], p, temKitDisco, pastas, n,
                                    kitIlegivel, &outroEhKit) || outroEhKit) return 0;
  }
  // A fresh account folder with the same title makes the replacement ambiguous.
  if (col_titulo_conta_existe_trancado && col_titulo_conta_existe_trancado(fixa->titulo)) return 0;
  int nEscrito = snprintf(dst, tam, "%s", candidato->id);
  return nEscrito >= 0 && (size_t)nEscrito < tam;
}

static int cfKitJaTemPinCanonico(const CfFixa *fixa, int indice, int p,
                                 const ColFolder *pastas, int n) {
  const ColFolder *candidato = NULL;
  if (!cfContaPronta(p) || !fixa->titulo[0] || n <= 0) return 0;
  for (int i = 0; i < n; i++) {
    if (!idSinteticoKit(pastas[i].id) || strcmp(fixa->titulo, pastas[i].title)) continue;
    if (candidato) return 0;
    candidato = &pastas[i];
  }
  if (!candidato) return 0;
  if (col_titulo_conta_existe_trancado && col_titulo_conta_existe_trancado(fixa->titulo)) return 0;
  for (int i = 0; i < cfN; i++) {
    if (i == indice || strcmp(cfFixas[i].id, candidato->id)) continue;
    if (!cfFixas[i].legado || !strcmp(cfFixas[i].titulo, candidato->title)) return 1;
  }
  return 0;
}

static int cfIdContaDuplo(const char *id) {
  size_t n = sizeof CF_CONTA_ESC - 1;
  return id && !strncmp(id, CF_CONTA_ESC, n) && !strncmp(id + n, CF_CONTA_ESC, n);
}

// Recupera uma conta: duplicada por uma versão anterior ao cabeçalho com tab.
// Só corrige quando o ID e o título da conta fresca confirmam a chave canônica.
// Um ID literal existente no caminho bloqueia a descida até haver corroboração.
static int cfCorrigirContaDupla(const CfFixa *fixa, int p, char *dst, size_t tam, int *bloqueada) {
  size_t prefixo = sizeof CF_CONTA_ESC - 1;
  char candidato[CF_ID_MAX], encontrado[CF_ID_MAX] = "";
  int encontrados = 0;
  if (bloqueada) *bloqueada = 0;
  if (!cfIdContaDuplo(fixa->id) || !fixa->titulo[0] || !cfContaPronta(p) ||
      strlen(fixa->id + prefixo) >= sizeof candidato) return 0;
  snprintf(candidato, sizeof candidato, "%s", fixa->id + prefixo);
  while (candidato[0]) {
    const ColFolder *pConta, *pKit;
    cfProcurarOrigens(p, candidato, &pConta, &pKit);
    if (pConta) {
      char canonico[CF_ID_MAX];
      if (!cfPinId(pConta->id, 0, canonico, sizeof canonico)) return 0;
      if (!strcmp(canonico, fixa->id) && !strcmp(fixa->titulo, pConta->title)) return 0;
      if (!strcmp(fixa->titulo, pConta->title)) {
        if (encontrados && strcmp(encontrado, canonico)) return 0;
        snprintf(encontrado, sizeof encontrado, "%s", canonico);
        encontrados++;
      } else if (bloqueada && !encontrados) *bloqueada = 1;
    }
    if (strncmp(candidato, CF_CONTA_ESC, prefixo)) break;
    memmove(candidato, candidato + prefixo, strlen(candidato + prefixo) + 1);
  }
  if (encontrados != 1) return 0;
  int n = snprintf(dst, tam, "%s", encontrado);
  return n >= 0 && (size_t)n < tam;
}

static int cfContaDuplaTemLegadoRelacionado(const CfFixa *fixa) {
  size_t prefixo = sizeof CF_CONTA_ESC - 1;
  const char *id = fixa->id;
  while (!strncmp(id, CF_CONTA_ESC, prefixo)) {
    id += prefixo;
    for (int i = 0; i < cfN; i++)
      if (cfFixas[i].legado && !strcmp(cfFixas[i].id, id)) return 1;
  }
  return 0;
}

static int cfContaDuplaCorroborada(int indice, char ids[][CF_ID_MAX]) {
  const CfFixa *fixa = &cfFixas[indice];
  if (cfContaDuplaTemLegadoRelacionado(fixa)) return 1;
  for (int j = 0; j < cfN; j++) {
    if (j == indice || cfFixas[j].legado || !cfFixas[j].id[0]) continue;
    if (!ids[j][0] && !strcmp(cfFixas[j].id, ids[indice]) &&
        !strcmp(cfFixas[j].titulo, fixa->titulo)) return 1;
    if (ids[j][0] && (!strcmp(cfFixas[j].id, ids[indice]) ||
                      !strcmp(ids[j], fixa->id))) return 1;
  }
  return 0;
}

static int cfLegadoSemOrigemFresca(const CfFixa *fixa, int p, int kitEstado, int nPastasKit) {
  int kitConhecido = nPastasKit >= 0 || (kitEstado >= 0 && kitEstado != 2);
  if (!idSinteticoKit(fixa->id) || !cfContaPronta(p) || !kitConhecido) return 0;
  const ColFolder *pConta, *pKit;
  cfProcurarOrigens(p, fixa->id, &pConta, &pKit);
  return !pConta && !pKit;
}

static int cfPinLegado(const CfFixa *fixa, int p, int *kitEstado, char *dst, size_t tam) {
  int ehKit;
  return cfClassificarLegado(fixa, p, kitEstado, 1, &ehKit) &&
         cfPinId(cfIdClassificado(fixa, ehKit), ehKit, dst, tam);
}

int cf_precisa_migrar(void) {
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  int precisa = cfPerfil == perfis_ativo() && cfTemLegado();
  for (int i = 0; !precisa && i < cfN; i++)
    precisa = !cfFixas[i].legado && cfIdContaDuplo(cfFixas[i].id);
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
  DadosGravacao gravacoes[4];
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

// Colecoes -> fileiras -> fixacoes -> dados. nPastasKit < 0 e leitura
// passiva; a reconciliacao recebe as pastas do JSON anterior em disco.
static int cfMigrarTrancado(int p, int temKitDisco, const ColFolder *pastasKit, int nPastasKit,
                            int kitIlegivel, int forcarVersao2, const char *kitDesfixado,
                            CfMigracaoLote *adiado) {
  if (fil_perfil_trancado && !fil_perfil_trancado(p)) return 0;
  CfEstado estado;
  cfSalvarEstado(&estado);
  if (!cfCarregar(p)) return 0;
  int eraVersao1 = cfVersao == 1;

  int ehKit[CF_MAX], decidiu[CF_MAX], descarta[CF_MAX] = {0};
  int ordem[CF_MAX], nLegadas = 0, nDecididas = 0, nCorrigidos = 0;
  char contaCorrigida[CF_MAX][CF_ID_MAX] = {{0}};
  int contaBloqueada[CF_MAX] = {0};
  char kitCorrigida[CF_MAX][CF_ID_MAX] = {{0}};
  int kitEstado = temKitDisco == 2 ? 2 : CF_KIT_CONSULTAR;
  for (int i = 0; i < cfN; i++) {
    if (!cfFixas[i].legado) continue;
    decidiu[i] = nPastasKit < 0 ? cfClassificarLegado(&cfFixas[i], p, &kitEstado, 0, &ehKit[i]) :
        cfClassificarNoKitAnterior(&cfFixas[i], p, temKitDisco, pastasKit, nPastasKit, kitIlegivel, &ehKit[i]);
    if (!decidiu[i] && cfKitRenomeadoUnico(&cfFixas[i], i, p, temKitDisco, pastasKit,
                                           nPastasKit, kitIlegivel, kitCorrigida[i],
                                           sizeof kitCorrigida[i])) {
      decidiu[i] = 1;
      ehKit[i] = 1;
    }
    // O gesto explícito sobre o kit provisório dá destino às preferências
    // antes de remover o pino. Refixar a mesma pasta recupera essas escolhas.
    if (!decidiu[i] && kitDesfixado && !strcmp(kitDesfixado, cfFixas[i].id) &&
        cfClassificarLegado(&cfFixas[i], p, &kitEstado, 1, &ehKit[i]) && ehKit[i])
      decidiu[i] = 1;
    int kitGrupoConhecido = nPastasKit >= 0 && cfGrupoKitConhecido(pastasKit, nPastasKit, cfFixas[i].id);
    int preservarSemOrigem = cfFixas[i].destinoKit[0] == '-' &&
        (cfFixas[i].destinoKit[1] == '?' || cfFixas[i].fontesKit[0]);
    int semIdentidadeConfirmada = !cfFixas[i].destinoKit[0] ||
        (cfFixas[i].destinoKit[0] == '-' && !cfFixas[i].fontesKit[0]);
    int substituidaPorPinCanonico = !decidiu[i] && semIdentidadeConfirmada &&
        kitIlegivel && cfKitJaTemPinCanonico(&cfFixas[i], i, p, pastasKit, nPastasKit);
    if (substituidaPorPinCanonico) descarta[i] = 1;
    else if (!decidiu[i] && (!kitIlegivel || kitGrupoConhecido) && !preservarSemOrigem &&
        !cfTemDestinoKit(&cfFixas[i]) &&
        cfLegadoSemOrigemFresca(&cfFixas[i], p, kitEstado, nPastasKit)) descarta[i] = 1;
    nDecididas += decidiu[i] || descarta[i];
    // As chaves de origem tem o mesmo prefixo. Libera a mais longa primeiro
    // para que um ID literal "legado:..." saia antes de receber o pino pendente.
    int j = nLegadas++;
    while (j > 0 && strlen(cfFixas[ordem[j - 1]].id) < strlen(cfFixas[i].id)) {
      ordem[j] = ordem[j - 1];
      j--;
    }
    ordem[j] = i;
  }
  for (int i = 0; i < cfN; i++)
    if (!cfFixas[i].legado && cfCorrigirContaDupla(&cfFixas[i], p, contaCorrigida[i],
                                                   sizeof contaCorrigida[i], &contaBloqueada[i])) nCorrigidos++;
  for (int i = 0; i < cfN; i++) {
    if (!contaCorrigida[i][0] || !contaBloqueada[i] || cfContaDuplaCorroborada(i, contaCorrigida)) continue;
    contaCorrigida[i][0] = 0;
    nCorrigidos--;
  }
  if (!nDecididas && !nCorrigidos && (!forcarVersao2 || !eraVersao1)) {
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
  for (int j = 0; j < nLegadas; j++) {
    int i = ordem[j];
    CfFixa *fixa = &cfFixas[i];
    if (descarta[i]) {
      fixa->id[0] = 0;
      continue;
    }
    char pinId[CF_ID_MAX];
    if (decidiu[i]) {
      if (kitCorrigida[i][0]) snprintf(pinId, sizeof pinId, "%s", kitCorrigida[i]);
      else if (!cfPinId(cfIdClassificado(fixa, ehKit[i]), ehKit[i], pinId, sizeof pinId)) goto fim;
    }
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
    if (cfIndiceFuturo(pinId, i, contaCorrigida) >= 0) fixa->id[0] = 0;
    else {
      if (ehKit[i] && cfTemDestinoKit(fixa)) snprintf(fixa->titulo, sizeof fixa->titulo, "%s", fixa->tituloKit);
      snprintf(fixa->id, sizeof fixa->id, "%s", pinId);
      fixa->destinoKit[0] = fixa->tituloKit[0] = fixa->fontesKit[0] = 0;
      fixa->legado = 0;
    }
  }
  for (int i = 0; i < cfN; i++) {
    if (!contaCorrigida[i][0]) continue;
    if (m->n >= CF_MAX) goto fim;
    CfFixa *fixa = &cfFixas[i];
    int k = m->n;
    int tamAntes = snprintf(m->antes[k], sizeof m->antes[k], CF_PREFIXO "%s", fixa->id);
    int tamDepois = snprintf(m->depois[k], sizeof m->depois[k], CF_PREFIXO "%s", contaCorrigida[i]);
    if (tamAntes < 0 || (size_t)tamAntes >= sizeof m->antes[k] ||
        tamDepois < 0 || (size_t)tamDepois >= sizeof m->depois[k]) goto fim;
    antes[k] = m->antes[k];
    depois[k] = m->depois[k];
    m->n++;
    if (cfIndiceFuturo(contaCorrigida[i], i, contaCorrigida) >= 0) fixa->id[0] = 0;
    else memcpy(fixa->id, contaCorrigida[i], sizeof fixa->id);
  }
  int w = 0;
  for (int i = 0; i < cfN; i++)
    if (cfFixas[i].id[0]) cfFixas[w++] = cfFixas[i];
  cfN = w;
  if (adiado) {
    adiado->n = m->n;
    adiado->mudou = 1;
    for (int k = 0; k < m->n; k++) {
      snprintf(adiado->antesTxt[k], sizeof adiado->antesTxt[k], "%s", m->antes[k]);
      snprintf(adiado->depoisTxt[k], sizeof adiado->depoisTxt[k], "%s", m->depois[k]);
      adiado->antes[k] = adiado->antesTxt[k];
      adiado->depois[k] = adiado->depoisTxt[k];
    }
    cfVersao = 2;
    cfRev++;
    free(m);
    return 1;
  }
  if (m->n) {
    if (!ovCarregar(p, &m->vistos)) goto fim;
    char temporarias[CF_MAX][OV_CHAVE];
    unsigned char movidas[CF_MAX] = {0};
    static unsigned serialTemporario;
    for (int k = 0; k < m->n; k++) {
      if (!strcmp(antes[k], depois[k])) continue;
      int i = ovIndice(&m->vistos, antes[k]);
      if (i < 0) continue;
      int disponivel = 0;
      for (unsigned tentativa = 0; tentativa < 1000; tentativa++) {
        int n = snprintf(temporarias[k], sizeof temporarias[k],
                         "__cf_migracao_%p_%d_%u", (void *)m, k, ++serialTemporario);
        if (n < 0 || (size_t)n >= sizeof temporarias[k] ||
            ovIndice(&m->vistos, temporarias[k]) >= 0) continue;
        int usada = 0;
        for (int j = 0; j < m->n; j++)
          if (!strcmp(temporarias[k], antes[j]) || !strcmp(temporarias[k], depois[j])) {
            usada = 1;
            break;
          }
        if (!usada) { disponivel = 1; break; }
      }
      if (!disponivel) goto fim;
      memcpy(m->vistos.chaves[i], temporarias[k], sizeof temporarias[k]);
      movidas[k] = 1;
      m->vistosMudaram = 1;
    }
    for (int k = 0; k < m->n; k++) {
      if (!movidas[k]) continue;
      int i = ovIndice(&m->vistos, temporarias[k]);
      if (i < 0) continue;
      if (ovIndice(&m->vistos, depois[k]) >= 0) {
        m->vistos.n--;
        memmove(m->vistos.chaves + i, m->vistos.chaves + i + 1, (size_t)(m->vistos.n - i) * OV_CHAVE);
      } else {
        snprintf(m->vistos.chaves[i], OV_CHAVE, "%s", depois[k]);
      }
      m->vistosMudaram = 1;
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

int cf_preparar_migracao_no_lote(int p, int temKitDisco, const ColFolder *pastasKit, int nPastasKit,
                                 int kitIlegivel, CfMigracaoLote *migracao) {
  memset(migracao, 0, sizeof *migracao);
  return cfMigrarTrancado(p, temKitDisco, pastasKit, nPastasKit, kitIlegivel, 1, NULL, migracao);
}

static int cfMigrarPassivo(void *contexto) {
  return cfMigrarTrancado(perfis_ativo(), *(const int *)contexto, NULL, -1, 0, 0, NULL, NULL);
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

static int cfFixadaLegada(void *contexto) {
  const char *pinId = contexto;
  int fixada = 0;
  pthread_mutex_lock(&cfTrava);
  if (cfGarantir()) {
    int kitEstado = CF_KIT_CONSULTAR;
    fixada = cfIndice(pinId) >= 0;
    for (int i = 0; i < cfN && !fixada; i++) {
      char pin[CF_ID_MAX];
      fixada = cfFixas[i].legado && cfPinLegado(&cfFixas[i], cfPerfil, &kitEstado, pin, sizeof pin) &&
               !strcmp(pin, pinId);
    }
  }
  pthread_mutex_unlock(&cfTrava);
  return fixada;
}

int cf_fixada(const char *pinId) {
  if (!pinId || !*pinId) return 0;
  pthread_mutex_lock(&cfTrava);
  cfGarantir();
  int legado = cfTemLegado();
  int fixada = cfIndice(pinId) >= 0;
  pthread_mutex_unlock(&cfTrava);
  return !fixada && legado ? cfSobColecoes(cfFixadaLegada, (void *)pinId) : fixada;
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
  if ((fil_perfil_trancado && !fil_perfil_trancado(p)) || !cfCarregar(p)) return 0;
  if (cfTemLegado()) {
    if (!cfMigrarTrancado(p, -1, NULL, -1, 0, 1,
                          cf_pasta_de_kit(pasta) ? pasta->id : NULL, NULL)) goto falha;
    cfSalvarEstado(&antes);
  }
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
  int w = 0, kitEstado = CF_KIT_CONSULTAR;
  for (int i = 0; i < cfN; i++) {
    const CfFixa *fixa = &cfFixas[i];
    char pin[CF_ID_MAX];
    if (fixa->legado) {
      if (!strcmp(fixa->id, pasta->id) && cfPinLegado(fixa, p, &kitEstado, pin, sizeof pin) &&
          !strcmp(pin, op->pinId)) continue;
    } else if (!strcmp(fixa->id, op->pinId)) continue;
    cfFixas[w++] = *fixa;
  }
  op->ligar = w == cfN;
  cfN = w;
  if (op->ligar) {
    if (cfN == CF_MAX) goto falha;
    cfFixas[cfN] = (CfFixa){0};
    snprintf(cfFixas[cfN].id, sizeof cfFixas[cfN].id, "%s", op->pinId);
    snprintf(cfFixas[cfN].titulo, sizeof cfFixas[cfN].titulo, "%s", pasta->title);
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

static int cfResolverLegado(void *contexto) {
  const CfResolucao *r = contexto;
  int kitEstado = CF_KIT_CONSULTAR;
  return cfPinLegado(r->fixa, perfis_ativo(), &kitEstado, r->dst, r->tam);
}

static int cfResolverId(const CfFixa *fixa, char *dst, unsigned tam) {
  if (!dst || !tam) return 0;
  dst[0] = 0;
  if (!fixa->id[0]) return 0;
  if (!fixa->legado) {
    snprintf(dst, tam, "%s", fixa->id);
    return 1;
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
