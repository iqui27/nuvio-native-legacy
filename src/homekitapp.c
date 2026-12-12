#include "homekitapp.h"
#include "addons.h"
#include "colecoes.h"
#include "colfileiras.h"
#include "dados.h"
#include "fileiras.h"
#include "homefil.h"
#include "idioma.h"
#include "perfis.h"
#include "perfisessao.h"
#include "rede.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0 livre, 1 baixando, 3 fio terminou (falta recolher).
static pthread_t fio;
static int fioVivo;
static _Atomic int estado;
static char urlPedida[NV_HK_URL_MAX];
static char urlAtiva[NV_HK_URL_MAX];
static char avisoPend[200];
static char *corpo;
static int perfilDoPedido;
static uint64_t sessaoDoPedido;

// -1 nada a dizer; HkResultado; 100 sem resposta; 101 endereco invalido; 102 endereco grande demais.
static int resultado = -1;
static int ignorados;
static int temKit;
static int kitCorrompido;
static char nomeKit[96];
static int perfilLido = -1;
static int perfilAtual = -1;
// Cada kit aponta para o seu proprio bloco de fontes.
static HkKit kits[2], kitLeitura;
static HkKit *kit = &kits[0];

static void arquivo(char *dst, unsigned n, int p) { snprintf(dst, n, "kit-home-p%d.json", p); }

static int addonInstalado(const char *id) {
  for (int i = 0, n = addons_n(); i < n; i++)
    if (!strcmp(addons_id_manifesto(i), id)) return 1;
  return 0;
}

static void guardarNome(void) {
  temKit = 1;
  kitCorrompido = 0;
  snprintf(nomeKit, sizeof nomeKit, "%s", kit->nome[0] ? kit->nome : "Kit de Home");
}

static void limparKit(void) {
  temKit = 0;
  kitCorrompido = 0;
  nomeKit[0] = 0;
}

static void esquecer(void) {
  if (temKit) col_extra_substituir_prefixo(HK_GRUPO_PREFIXO, NULL, 0, NULL, NULL);
  limparKit();
}

static int sincronizarPerfil(void) {
  int p = perfis_ativo();
  if (p != perfilAtual) {
    esquecer();
    urlAtiva[0] = 0;
    avisoPend[0] = 0;
    resultado = -1;
    ignorados = 0;
    perfilLido = -1;
    perfilAtual = p;
  }
  return p;
}

static int lerKit(const char *json, size_t tam, HkKit *destino) {
  return !memchr(json, '\0', tam) && hk_ler(json, destino, NULL) == HK_OK;
}

static void lerDoPerfil(void) {
  char nome[48];
  size_t tam;
  int p = sincronizarPerfil();
  DadosLerEstado estadoLeitura;
  arquivo(nome, sizeof nome, p);
  char *j = dados_ler_bytes(nome, &tam, &estadoLeitura);
  perfilLido = estadoLeitura == DADOS_LER_ERRO ? -1 : p;
  if (estadoLeitura == DADOS_LER_ERRO) return;
  if (!j) {
    esquecer();
  } else {
    // O arquivo e o que este app ja aceitou, mesmo com addons ainda indisponiveis.
    HkKit *lido = kit == &kits[0] ? &kits[1] : &kits[0];
    if (!lerKit(j, tam, lido)) {
      esquecer();
      kitCorrompido = 1;
      printf("[kit] arquivo do kit de Home ilegivel: ignorado\n");
    } else if (col_extra_substituir_prefixo(HK_GRUPO_PREFIXO, lido->pastas, lido->nPastas, NULL, NULL) >= 0) {
      kit = lido;
      guardarNome();
      printf("[kit] kit de Home do perfil %d: %d pastas em %d fileiras\n", p, kit->nPastas, kit->nGrupos);
    } else {
      perfilLido = -1;
      printf("[kit] sem vagas ou memoria para as pastas do kit\n");
      free(j);
      return;
    }
  }
  fil_kit_carregado(p, j, tam);
  free(j);
}

void homekit_iniciar(void) {
  lerDoPerfil();
  if (perfilLido == perfis_ativo() && cf_precisa_migrar()) cf_migrar_legado(kitCorrompido ? 2 : temKit);
#ifdef NV_LINUX_DESKTOP
  // So no preview de mesa: importar sem digitar o endereco no teclado da TV.
  //   NUVIO_KIT_URL=http://127.0.0.1:8000/kit.json build/linux/nuvio-native-legacy ...
  { const char *u = getenv("NUVIO_KIT_URL"); if (u && *u) homekit_importar(u); }
#endif
}

typedef struct {
  const char *id, *titulo, *chave;
  const ColFolder *pastas;
  int nPastas;
  const HkKit *kit;
  int inicio, ehGrupo;
} HkLinha;

static int idCompativel(const char *a, const char *b) {
  return !a[0] || !b[0] || !strcmp(a, b);
}

static int compartilhaIdPasta(const HkLinha *a, const HkLinha *b) {
  if (!a->ehGrupo || !b->ehGrupo) return 0;
  for (int i = 0; i < a->nPastas; i++) {
    const char *idA = a->kit->idPasta[a->inicio + i];
    if (!idA[0]) continue;
    for (int j = 0; j < b->nPastas; j++)
      if (!strcmp(idA, b->kit->idPasta[b->inicio + j])) return 1;
  }
  return 0;
}

static int mesmasFontes(const ColFolder *a, const ColFolder *b) {
  if (a->nSources <= 0 || a->nSources != b->nSources) return 0;
  for (int i = 0; i < a->nSources; i++) {
    const ColSource *f = &a->sources[i], *g = &b->sources[i];
    if (strcmp(f->prov, g->prov) || strcmp(f->addonId, g->addonId) ||
        strcmp(f->base, g->base) || strcmp(f->type, g->type) ||
        strcmp(f->catId, g->catId) || strcmp(f->genre, g->genre) ||
        strcmp(f->tmdbTipo, g->tmdbTipo) || f->tmdbId != g->tmdbId ||
        f->traktLista != g->traktLista || f->traktPropria != g->traktPropria ||
        strcmp(f->midia, g->midia) ||
        strcmp(f->ordenar, g->ordenar) || strcmp(f->ordem, g->ordem) ||
        strcmp(f->filtros, g->filtros)) return 0;
  }
  return 1;
}

static int pastaCompativel(const HkLinha *a, int i, const HkLinha *b, int j) {
  return idCompativel(a->kit->idPasta[a->inicio + i], b->kit->idPasta[b->inicio + j]) &&
         mesmasFontes(&a->pastas[i], &b->pastas[j]);
}

static int emparelharPasta(const HkLinha *a, const HkLinha *b, int i, int *parB, int *visto) {
  for (int j = 0; j < b->nPastas; j++) {
    if (visto[j] || !pastaCompativel(a, i, b, j)) continue;
    visto[j] = 1;
    if (parB[j] < 0 || emparelharPasta(a, b, parB[j], parB, visto)) {
      parB[j] = i;
      return 1;
    }
  }
  return 0;
}

static int mesmoConteudo(const HkLinha *a, const HkLinha *b, int comTituloPasta) {
  if (a->nPastas <= 0 || a->nPastas != b->nPastas) return 0;
  if (comTituloPasta) {
    for (int i = 0; i < a->nPastas; i++)
      if (strcmp(a->pastas[i].title, b->pastas[i].title) || !pastaCompativel(a, i, b, i)) return 0;
    return 1;
  }
  // Caminhos aumentantes permitem realocar uma pasta sem ID quando outra precisa do par.
  int parB[HK_PASTAS_MAX];
  for (int j = 0; j < b->nPastas; j++) parB[j] = -1;
  for (int i = 0; i < a->nPastas; i++) {
    int visto[HK_PASTAS_MAX] = {0};
    if (!emparelharPasta(a, b, i, parB, visto)) return 0;
  }
  return 1;
}

enum { PAREAR_ID, PAREAR_IDS_PASTAS, PAREAR_CONTEUDO, PAREAR_FONTES, PAREAR_TITULO,
       PAREAR_FONTES_COM_ID_PASTA, PAREAR_SO_FONTES };

static int mesmoCriterio(const HkLinha *a, const HkLinha *b, int passe) {
  if (passe == PAREAR_ID) return a->id[0] && !strcmp(a->id, b->id);
  if (!idCompativel(a->id, b->id)) return 0;
  if (passe == PAREAR_SO_FONTES) return mesmoConteudo(a, b, 0);
  if (passe == PAREAR_FONTES_COM_ID_PASTA)
    return compartilhaIdPasta(a, b) && mesmoConteudo(a, b, 0);
  if (strcmp(a->titulo, b->titulo)) return 0;
  if (passe == PAREAR_IDS_PASTAS) return compartilhaIdPasta(a, b);
  return passe == PAREAR_TITULO || mesmoConteudo(a, b, passe == PAREAR_CONTEUDO);
}

static void parearLinhas(const HkLinha *antes, int na, const HkLinha *depois, int nd, int *pares) {
  static const int passesGrupos[] = { PAREAR_ID, PAREAR_IDS_PASTAS, PAREAR_CONTEUDO, PAREAR_FONTES,
                                      PAREAR_TITULO, PAREAR_FONTES_COM_ID_PASTA, PAREAR_SO_FONTES };
  // Em pastas, a fonte exata vale mais que um titulo reutilizado; sem isso
  // duas pastas que trocam de fonte prendem os pares fracos uma da outra.
  static const int passesPastas[] = { PAREAR_ID, PAREAR_CONTEUDO, PAREAR_FONTES,
                                      PAREAR_SO_FONTES, PAREAR_TITULO };
  int usados[HK_PASTAS_MAX] = {0};
  int grupos = na > 0 && antes[0].ehGrupo;
  const int *ordem = grupos ? passesGrupos : passesPastas;
  int nPasses = (int)((grupos ? sizeof passesGrupos : sizeof passesPastas) / sizeof ordem[0]);
  for (int i = 0; i < na; i++) pares[i] = -1;
  // Um par por titulo pode desambiguar a fonte compartilhada de outra linha;
  // refaz os criterios fortes ate nao restar nenhum par novo.
  int mudou;
  do {
    mudou = 0;
    for (int passada = 0; passada < nPasses; passada++) {
      int passe = ordem[passada];
      for (int i = 0; i < na; i++) {
        int par = -1, candidatos = 0;
        if (pares[i] >= 0) continue;
        for (int j = 0; j < nd; j++) if (!usados[j] && mesmoCriterio(&antes[i], &depois[j], passe)) {
          par = j;
          candidatos++;
        }
        if (candidatos != 1) continue;
        candidatos = 0;
        for (int k = 0; k < na; k++)
          if (pares[k] < 0 && mesmoCriterio(&antes[k], &depois[par], passe)) candidatos++;
        if (candidatos != 1) continue;
        pares[i] = par;
        usados[par] = 1;
        mudou = 1;
      }
    }
  } while (mudou);
}

static void linhasGrupos(const HkKit *k, HkLinha *linhas) {
  for (int i = 0; i < k->nPastas; ) {
    const ColFolder *p = &k->pastas[i];
    int g = k->grupoDe[i], inicio = i++;
    while (i < k->nPastas && k->grupoDe[i] == g) i++;
    linhas[g] = (HkLinha){ k->idGrupo[g], p->group,
                         p->groupId + sizeof HK_GRUPO_PREFIXO - 1, p, i - inicio, k, inicio, 1 };
  }
}

static void linhasPastas(const HkKit *k, const HkLinha *grupo, HkLinha *linhas) {
  for (int i = 0; i < grupo->nPastas; i++) {
    const ColFolder *p = &grupo->pastas[i];
    int inicio = (int)(p - k->pastas);
    linhas[i] = (HkLinha){ k->idPasta[inicio], p->title, p->id + sizeof "kit_" - 1, p, 1, k, inicio, 0 };
  }
}

static int idPastaUnico(const HkKit *k, const char *id) {
  if (!id[0]) return 0;
  int encontrados = 0;
  for (int i = 0; i < k->nPastas; i++)
    if (!strcmp(k->idPasta[i], id) && ++encontrados > 1) return 0;
  return encontrados == 1;
}

typedef struct {
  const HkKit *novo;
  CfKitAnterior anterior;
  unsigned paresPorId;
  int perfil;
  const FilRemapeamento *mapas;
  int nMapas, indicePastas;
  CfMigracaoLote migracao;
  void *cfAntes;
  const DadosGravacao *kit, *fileiras;
  const DadosGravacao *fixadas;
} HkGravacoes;

static int gravarDadosLote(void *contexto, const DadosGravacao *vistos) {
  const HkGravacoes *h = contexto;
  DadosGravacao gravacoes[4];
  int n = 0;
  if (h->fileiras) gravacoes[n++] = *h->fileiras;
  if (h->fixadas) gravacoes[n++] = *h->fixadas;
  if (vistos) gravacoes[n++] = *vistos;
  gravacoes[n++] = *h->kit;
  return dados_gravar_lote(gravacoes, n);
}

static int gravarLote(void *contexto, const DadosGravacao *fixadas) {
  HkGravacoes *h = contexto;
  h->fixadas = fixadas;
  return ov_reconciliar_lote(h->perfil, h->mapas, h->nMapas, gravarDadosLote, h);
}

static int reconciliarFixadas(void *contexto, const DadosGravacao *fileiras) {
  HkGravacoes *h = contexto;
  h->fileiras = fileiras;
  const FilRemapeamento *pastas = &h->mapas[h->indicePastas];
  return cf_reconciliar_kit(pastas, &h->anterior, h->novo ? h->novo->pastas : NULL,
                           h->novo ? h->novo->nPastas : 0, h->paresPorId, !h->novo,
                           h->migracao.mudou, gravarLote, h);
}

static int reconciliarLote(void *contexto) {
  HkGravacoes *gravacoes = contexto;
  const HkKit *novo = gravacoes->novo;
  DadosLerEstado estadoLeitura;
  size_t tam;
  char *json = dados_ler_bytes(gravacoes->kit->nome, &tam, &estadoLeitura);
  if (estadoLeitura == DADOS_LER_ERRO) return 0;
  int mesmoKit = fil_kit_corresponde(gravacoes->perfil, json, tam);
  int kitLegivel = json && !(mesmoKit && kitCorrompido) && lerKit(json, tam, &kitLeitura);
  int corrompido = novo && json && !kitLegivel;
  gravacoes->anterior = (CfKitAnterior){
    kitLegivel ? kitLeitura.pastas : (corrompido ? novo->pastas : NULL),
    kitLegivel ? kitLeitura.nPastas : (corrompido ? novo->nPastas : 0),
    kitLegivel ? CF_KIT_LEGIVEL : (json ? CF_KIT_ILEGIVEL : CF_KIT_AUSENTE)
  };
  free(json);
  if (gravacoes->perfil != perfis_ativo()) return 0;
  // A migracao so pode ir a disco depois que o remanejo posicional estiver
  // pronto; gravar o kit novo antes disso prenderia o pino a pasta errada.
  gravacoes->cfAntes = cf_salvar_estado_lote();
  if (!gravacoes->cfAntes ||
      !cf_preparar_migracao_no_lote(gravacoes->perfil, gravacoes->anterior.estado,
                                    gravacoes->anterior.pastas, gravacoes->anterior.n,
                                    corrompido, &gravacoes->migracao)) {
    cf_restaurar_estado_lote(gravacoes->cfAntes);
    gravacoes->cfAntes = NULL;
    return 0;
  }
  const char *grupoAntes[HK_GRUPOS_MAX], *grupoDepois[HK_GRUPOS_MAX];
  const char *pastaAntes[HK_PASTAS_MAX], *pastaDepois[HK_PASTAS_MAX];
  int grupos = 0, pastas = 0;
  if (novo && kitLegivel) {
    const HkKit *anterior = &kitLeitura;
    HkLinha antes[HK_GRUPOS_MAX], depois[HK_GRUPOS_MAX];
    int pares[HK_GRUPOS_MAX];
    int pastasAntesMapeadas[HK_PASTAS_MAX] = {0};
    int pastasDepoisMapeadas[HK_PASTAS_MAX] = {0};
    int depoisDe[HK_PASTAS_MAX], posicaoPar[HK_PASTAS_MAX];
    for (int i = 0; i < HK_PASTAS_MAX; i++) depoisDe[i] = posicaoPar[i] = -1;
    linhasGrupos(anterior, antes);
    linhasGrupos(novo, depois);
    for (int i = 0; i < anterior->nPastas; i++) {
      const char *id = anterior->idPasta[i];
      if (pastasAntesMapeadas[i] || !idPastaUnico(anterior, id)) continue;
      int j = -1, candidatos = 0;
      for (int k = 0; k < novo->nPastas; k++) if (!strcmp(id, novo->idPasta[k])) {
        j = k;
        candidatos++;
      }
      if (candidatos != 1 || pastasDepoisMapeadas[j] || !idPastaUnico(novo, id)) continue;
      pastaAntes[pastas] = anterior->pastas[i].id + sizeof "kit_" - 1;
      gravacoes->paresPorId |= 1u << pastas;
      posicaoPar[i] = pastas;
      depoisDe[i] = j;
      pastaDepois[pastas++] = novo->pastas[j].id + sizeof "kit_" - 1;
      pastasAntesMapeadas[i] = 1;
      pastasDepoisMapeadas[j] = 1;
    }
    parearLinhas(antes, anterior->nGrupos, depois, novo->nGrupos, pares);
    for (int i = 0; i < anterior->nGrupos; i++) {
      if (pares[i] < 0) continue;
      const HkLinha *a = &antes[i], *b = &depois[pares[i]];
      HkLinha pa[HK_PASTAS_MAX], pb[HK_PASTAS_MAX];
      int paresPastas[HK_PASTAS_MAX];
      grupoAntes[grupos] = a->chave;
      grupoDepois[grupos++] = b->chave;
      linhasPastas(anterior, a, pa);
      linhasPastas(novo, b, pb);
      parearLinhas(pa, a->nPastas, pb, b->nPastas, paresPastas);
      for (int p = 0; p < a->nPastas; p++) if (paresPastas[p] >= 0) {
        int indiceAntes = a->inicio + p;
        int indiceDepois = b->inicio + paresPastas[p];
        if (pastasAntesMapeadas[indiceAntes] || pastasDepoisMapeadas[indiceDepois]) continue;
        const char *id = anterior->idPasta[indiceAntes];
        if (!strcmp(id, novo->idPasta[indiceDepois]) && idPastaUnico(anterior, id) && idPastaUnico(novo, id))
          gravacoes->paresPorId |= 1u << pastas;
        pastaAntes[pastas] = pa[p].chave;
        posicaoPar[indiceAntes] = pastas;
        depoisDe[indiceAntes] = indiceDepois;
        pastaDepois[pastas++] = pb[paresPastas[p]].chave;
        pastasAntesMapeadas[indiceAntes] = 1;
        pastasDepoisMapeadas[indiceDepois] = 1;
      }
    }
    // Sem ID explicito, uma assinatura de fontes so e identidade quando e
    // unica dos dois lados. Isso cobre grupo renomeado/expandido sem deixar
    // uma pasta alheia com ID proprio ou uma duplicata herdar o pino.
    for (int i = 0; i < anterior->nPastas; i++) {
      int parFraco = 0;
      if (pastasAntesMapeadas[i]) {
        int atual = depoisDe[i];
        parFraco = atual >= 0 && !(gravacoes->paresPorId & (1u << posicaoPar[i])) &&
                   !mesmasFontes(&anterior->pastas[i], &novo->pastas[atual]);
        if (!parFraco || anterior->idPasta[i][0]) continue;
      } else if (anterior->idPasta[i][0]) continue;
      int repetidas = 0;
      for (int k = 0; k < anterior->nPastas; k++)
        if (!anterior->idPasta[k][0] && mesmasFontes(&anterior->pastas[i], &anterior->pastas[k])) repetidas++;
      if (repetidas != 1) continue;
      int j = -1, candidatos = 0;
      for (int k = 0; k < novo->nPastas; k++) {
        if (novo->idPasta[k][0] || !mesmasFontes(&anterior->pastas[i], &novo->pastas[k])) continue;
        candidatos++;
        if (!pastasDepoisMapeadas[k]) j = k;
      }
      if (candidatos != 1 || j < 0) continue;
      if (parFraco) {
        pastasDepoisMapeadas[depoisDe[i]] = 0;
        pastaDepois[posicaoPar[i]] = novo->pastas[j].id + sizeof "kit_" - 1;
        depoisDe[i] = j;
      } else {
        pastaAntes[pastas] = anterior->pastas[i].id + sizeof "kit_" - 1;
        posicaoPar[i] = pastas;
        depoisDe[i] = j;
        pastaDepois[pastas++] = novo->pastas[j].id + sizeof "kit_" - 1;
        pastasAntesMapeadas[i] = 1;
      }
      pastasDepoisMapeadas[j] = 1;
    }
  } else if (corrompido && novo) {
    HkLinha linhas[HK_GRUPOS_MAX];
    linhasGrupos(novo, linhas);
    for (int i = 0; i < novo->nGrupos; i++) {
      grupoAntes[grupos] = grupoDepois[grupos] = linhas[i].chave;
      grupos++;
    }
    for (int i = 0; i < novo->nPastas; i++) {
      pastaAntes[pastas] = pastaDepois[pastas] = novo->pastas[i].id + sizeof "kit_" - 1;
      pastas++;
    }
  }
  FilRemapeamento mapas[3];
  int nMapas = 0;
  if (gravacoes->migracao.n)
    mapas[nMapas++] = (FilRemapeamento){ NULL, gravacoes->migracao.antes,
                                        gravacoes->migracao.depois, gravacoes->migracao.n };
  mapas[nMapas++] = (FilRemapeamento){ "collection_" HK_GRUPO_PREFIXO, grupoAntes, grupoDepois, grupos };
  gravacoes->indicePastas = nMapas;
  mapas[nMapas++] = (FilRemapeamento){ CF_PREFIXO "kit_", pastaAntes, pastaDepois, pastas };
  gravacoes->mapas = mapas;
  gravacoes->nMapas = nMapas;
  int ok = fil_reconciliar_prefixos(mapas, nMapas, mesmoKit, !novo, reconciliarFixadas, gravacoes);
  if (ok) cf_descartar_estado_lote(gravacoes->cfAntes);
  else cf_restaurar_estado_lote(gravacoes->cfAntes);
  gravacoes->cfAntes = NULL;
  return ok;
}

static int reconciliarSobTrava(void *contexto) {
  return cf_lote_executar(reconciliarLote, contexto);
}

static int reconciliarFileiras(int perfil, const HkKit *novo, const DadosGravacao *gravacaoKit) {
  // colTrava -> fileiras -> fixadas -> dados. A leitura e o commit usam
  // a mesma trava de dados e as pastas so sao publicadas apos o commit.
  HkGravacoes gravacoes = { .novo = novo, .perfil = perfil, .kit = gravacaoKit };
  return fil_lote_executar(reconciliarSobTrava, &gravacoes);
}

typedef struct {
  const HkKit *kit;
  const char *json;
} HkImportacao;

static int gravarKit(void *contexto) {
  const HkImportacao *importacao = contexto;
  char nome[48];
  arquivo(nome, sizeof nome, perfilAtual);
  DadosGravacao gravacao = { nome, importacao->json };
  return reconciliarFileiras(perfilAtual, importacao->kit, &gravacao);
}

HkResultado homekit_aplicar_json(const char *json) {
  int p = sincronizarPerfil();
  HkResultado r = hk_ler(json, &kitLeitura, addonInstalado);
  if (r != HK_OK) return r;
  int pulAddon = kitLeitura.pulAddon, pulFonte = kitLeitura.pulFonte;
  int pulPasta = kitLeitura.pulPasta, pulArte = kitLeitura.pulArte;
  HkKit *validado = kit == &kits[0] ? &kits[1] : &kits[0];
  char *s = hk_serializar(&kitLeitura);
  if (!s || hk_ler(s, validado, NULL) != HK_OK) { free(s); return HK_ERR_JSON; }
  HkImportacao importacao = { validado, s };
  int instaladas = col_extra_substituir_prefixo(HK_GRUPO_PREFIXO, validado->pastas,
                                               validado->nPastas, gravarKit, &importacao);
  if (instaladas >= 0) fil_kit_carregado(p, s, strlen(s));
  free(s);
  if (instaladas < 0) return HK_ERR_SALVAR;
  kit = validado;
  perfilLido = p;
  guardarNome();
  ignorados = pulAddon + pulFonte + pulPasta + pulArte;
  if (cf_precisa_migrar()) cf_migrar_legado(CF_KIT_LEGIVEL);
  colfileiras_sincronizar();
  printf("[kit] kit de Home importado: %d pastas em %d fileiras; fora: %d addon, %d fonte, %d pasta, %d arte\n",
         kit->nPastas, kit->nGrupos, pulAddon, pulFonte, pulPasta, pulArte);
  return HK_OK;
}

static int removerKitCb(void *contexto) {
  int p = *(const int *)contexto;
  char nome[48];
  arquivo(nome, sizeof nome, p);
  DadosGravacao remocaoKit = { nome, NULL };
  return reconciliarFileiras(p, NULL, &remocaoKit);
}

int homekit_remover(void) {
  int p = perfis_ativo();
  if (col_extra_substituir_prefixo(HK_GRUPO_PREFIXO, NULL, 0, removerKitCb, &p) < 0) return 0;
  // O download termina, mas a resposta e descartada depois do commit.
  perfilDoPedido = -1;
  perfilAtual = perfilLido = p;
  fil_kit_carregado(p, NULL, 0);
  limparKit();
  urlAtiva[0] = 0;
  avisoPend[0] = 0;
  resultado = -1;
  ignorados = 0;
  colfileiras_sincronizar();
  return 1;
}

void homekit_esquecer_disco(void) {
  char nome[48];
  int maxP = CONTA_PERFIL_MAX > 16 ? CONTA_PERFIL_MAX : 16;
  for (int p = 1; p <= maxP; p++) {
    arquivo(nome, sizeof nome, p);
    dados_apagar(nome);
  }
  esquecer();
  if (!fioVivo) urlPedida[0] = 0;
  urlAtiva[0] = 0;
  avisoPend[0] = 0;
  perfilDoPedido = -1;
  sessaoDoPedido = 0;
  perfilLido = -1;
  perfilAtual = -1;
  fil_kit_carregado(-1, NULL, 0);
  resultado = -1;
  ignorados = 0;
}

static void *baixarFio(void *u) {
  // O servidor do kit e um desconhecido: o download para um byte alem do teto,
  // e esse byte a mais faz o hk_ler recusar pelo tamanho. Mesmo caminho do
  // rede_baixar (inclusive a reserva sem libcurl), so que com teto.
  RedeControle c = { (long)HK_CORPO_MAX + 1, NULL };
  RedeMedida m;
  (void)u;
  memset(&m, 0, sizeof m);
  corpo = rede_baixar_medido_controle(urlPedida, 20, NULL, &c, &m);
  // Pagina de erro que por acaso e um kit valido nao troca o kit em uso.
  if (corpo && m.status >= 400) { free(corpo); corpo = NULL; }
  atomic_store_explicit(&estado, 3, memory_order_release);
  return NULL;
}

void homekit_importar(const char *url) {
  char t[NV_HK_URL_MAX];
  size_t n;
  while (url && (*url == ' ' || *url == '\t')) url++;
  n = url ? strlen(url) : 0;
  while (n && (url[n - 1] == ' ' || url[n - 1] == '\t' || url[n - 1] == '\n' || url[n - 1] == '\r')) n--;
  if (!n) {
    if (!homekit_remover()) {
      resultado = HK_ERR_SALVAR;
      snprintf(avisoPend, sizeof avisoPend, "%s", i18n(homekit_estado_texto()));
    }
    return;
  }
  sincronizarPerfil();
  if (fioVivo) return;
  // Nunca um endereco cortado: o que nao cabe e recusado.
  if (n >= sizeof t) {
    resultado = 102;
    snprintf(avisoPend, sizeof avisoPend, "%s", i18n("o endereço é grande demais"));
    return;
  }
  memcpy(t, url, n); t[n] = 0;
  if (!hk_url_valida(t)) {
    resultado = 101;
    snprintf(avisoPend, sizeof avisoPend, "%s", i18n("o endereço precisa começar com http"));
    return;
  }
  memcpy(urlAtiva, t, n + 1);
  memcpy(urlPedida, t, n + 1);
  perfilDoPedido = perfis_ativo();
  sessaoDoPedido = perfis_sessao_geracao();
  resultado = -1;
  atomic_store_explicit(&estado, 1, memory_order_release);
  if (pthread_create(&fio, NULL, baixarFio, NULL) != 0) {
    resultado = 100;
    snprintf(avisoPend, sizeof avisoPend, "%s", i18n("sem resposta do servidor"));
    atomic_store_explicit(&estado, 0, memory_order_release);
    return;
  }
  fioVivo = 1;
}

void homekit_passo(void) {
  int p = sincronizarPerfil();
  if (fioVivo && atomic_load_explicit(&estado, memory_order_acquire) == 3) {
    pthread_join(fio, NULL);
    fioVivo = 0;
    atomic_store_explicit(&estado, 0, memory_order_release);
    // Uma remocao ou troca de perfil invalida a resposta.
    int falhou = 0;
    if (perfilDoPedido == p && sessaoDoPedido == perfis_sessao_geracao()) {
      resultado = corpo ? (int)homekit_aplicar_json(corpo) : 100;
      if (resultado == HK_OK) {
        if (ignorados > 0)
          snprintf(avisoPend, sizeof avisoPend,
                   i18n("Kit de Home aplicado: %s (%d itens ignorados)"), nomeKit, ignorados);
        else
          snprintf(avisoPend, sizeof avisoPend,
                   i18n("Kit de Home aplicado: %s"), nomeKit);
        resultado = -1;
      } else {
        falhou = 1;
        const char *msg = homekit_estado_texto();
        if (msg) snprintf(avisoPend, sizeof avisoPend, "%s", i18n(msg));
        printf("[kit] importacao recusada (%d): %s\n", resultado, rede_url_publica(urlPedida, (char[160]){0}, 160));
      }
    }
    free(corpo); corpo = NULL;
    if (falhou) return;
  }
  if (perfilLido != p) lerDoPerfil();
}

int homekit_tem(void) { return temKit; }
const char *homekit_nome(void) { return nomeKit; }
const char *homekit_url(void) { return urlAtiva; }
int homekit_ignorados(void) { return ignorados; }
int homekit_baixando(void) { return atomic_load_explicit(&estado, memory_order_acquire) != 0; }

int homekit_consumir_aviso(char *dst, size_t cap) {
  if (!avisoPend[0] || !dst || !cap) return 0;
  snprintf(dst, cap, "%s", avisoPend);
  avisoPend[0] = 0;
  if (temKit && !homekit_baixando()) resultado = -1;
  return 1;
}

void homekit_limpar_erro(void) {
  if (!homekit_baixando()) resultado = -1;
}

const char *homekit_estado_texto(void) {
  if (homekit_baixando() && resultado != HK_ERR_SALVAR) return "baixando…";
  switch (resultado) {
    case HK_ERR_JSON:   return "isso não é um kit de Home";
    case HK_ERR_VERSAO: return "kit feito para uma versão mais nova do app";
    case HK_ERR_VAZIO:  return "nenhuma fileira do kit serve aqui";
    case HK_ERR_GRANDE: return "kit grande demais";
    case HK_ERR_SALVAR: return "Não foi possível salvar";
    case 100:           return "sem resposta do servidor";
    case 101:           return "o endereço precisa começar com http";
    case 102:           return "o endereço é grande demais";
    default:            return NULL;
  }
}
