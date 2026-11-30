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
static char nomeKit[96];
static int perfilLido = -1;
static HkKit kit;   // ~340 KB: estatico, nunca na pilha

static void arquivo(char *dst, unsigned n) { snprintf(dst, n, "kit-home-p%d.json", perfis_ativo()); }

static int addonInstalado(const char *id) {
  for (int i = 0, n = addons_n(); i < n; i++)
    if (!strcmp(addons_id_manifesto(i), id)) return 1;
  return 0;
}

static void limparHome(void) {
  char g[32];
  for (int i = 0; i < HK_GRUPOS_MAX; i++) { hk_grupo_id(i, g, sizeof g); col_extra_definir_grupo(g, NULL, 0); }
}

// `kit` ja validado -> pastas extras, um grupo (uma fileira) por colecao.
static void porNaHome(void) {
  char g[32];
  for (int gi = 0; gi < HK_GRUPOS_MAX; gi++) {
    int ini = -1, n = 0;
    for (int i = 0; i < kit.nPastas; i++)
      if (kit.grupoDe[i] == gi) { if (ini < 0) ini = i; n++; }
    hk_grupo_id(gi, g, sizeof g);
    // grupoDe e crescente (homekit.h): as pastas do grupo sao contiguas.
    col_extra_definir_grupo(g, n ? &kit.pastas[ini] : NULL, n);
  }
  temKit = 1;
  snprintf(nomeKit, sizeof nomeKit, "%s", kit.nome[0] ? kit.nome : "Kit de Home");
}

static void esquecer(void) {
  if (temKit) limparHome();
  temKit = 0;
  nomeKit[0] = 0;
}

static void lerDoPerfil(void) {
  char nome[48], *j;
  esquecer();
  urlAtiva[0] = 0;
  avisoPend[0] = 0;
  resultado = -1;
  ignorados = 0;
  perfilLido = perfis_ativo();
  arquivo(nome, sizeof nome);
  j = dados_ler(nome);
  if (!j) return;
  // O arquivo e o que ESTE app ja aceitou: sem filtro de addon instalado (a
  // lista de addons pode nem ter chegado ainda; fonte de addon que sumiu fica
  // vazia na pasta, como em qualquer colecao da conta).
  if (hk_ler(j, &kit, NULL) == HK_OK) {
    porNaHome();
    printf("[kit] kit de Home do perfil %d: %d pastas em %d fileiras\n", perfilLido, kit.nPastas, kit.nGrupos);
  } else printf("[kit] arquivo do kit de Home ilegivel: ignorado\n");
  free(j);
}

void homekit_iniciar(void) {
  lerDoPerfil();
#ifdef NV_LINUX_DESKTOP
  // So no preview de mesa: importar sem digitar o endereco no teclado da TV.
  //   NUVIO_KIT_URL=http://127.0.0.1:8000/kit.json build/linux/nuvio-native-legacy ...
  { const char *u = getenv("NUVIO_KIT_URL"); if (u && *u) homekit_importar(u); }
#endif
}

static int mesmaIdentidade(const char *idAntes, const char *idDepois,
                           const char *tituloAntes, const char *tituloDepois) {
  // Kits salvos antes de guardar o ID e exports sem ID ainda casam por titulo.
  return idAntes[0] && idDepois[0] ? !strcmp(idAntes, idDepois)
                                   : !strcmp(tituloAntes, tituloDepois);
}

static void reconciliarFileiras(const HkKit *novo) {
  const char *grupoAntes[HK_GRUPOS_MAX], *grupoDepois[HK_GRUPOS_MAX];
  const char *pastaAntes[HK_PASTAS_MAX], *pastaDepois[HK_PASTAS_MAX];
  int grupos = 0, pastas = 0;
  if (novo && temKit) {
    int usadosGrupos[HK_GRUPOS_MAX] = {0}, usadasPastas[HK_PASTAS_MAX] = {0};
    for (int i = 0; i < kit.nPastas; i++) {
      int g = kit.grupoDe[i];
      if (i && kit.grupoDe[i - 1] == g) continue;
      for (int j = 0; j < novo->nPastas; j++) {
        int ng = novo->grupoDe[j];
        if (usadosGrupos[ng] || (j && novo->grupoDe[j - 1] == ng)) continue;
        if (!mesmaIdentidade(kit.idGrupo[g], novo->idGrupo[ng],
                             kit.pastas[i].group, novo->pastas[j].group)) continue;
        usadosGrupos[ng] = 1;
        grupoAntes[grupos] = kit.pastas[i].groupId + strlen("kit_home_");
        grupoDepois[grupos++] = novo->pastas[j].groupId + strlen("kit_home_");
        for (int p = i; p < kit.nPastas && kit.grupoDe[p] == g; p++) {
          for (int q = j; q < novo->nPastas && novo->grupoDe[q] == ng; q++) {
            if (usadasPastas[q] || !mesmaIdentidade(kit.idPasta[p], novo->idPasta[q],
                                                   kit.pastas[p].title, novo->pastas[q].title)) continue;
            usadasPastas[q] = 1;
            pastaAntes[pastas] = kit.pastas[p].id + strlen("kit_");
            pastaDepois[pastas++] = novo->pastas[q].id + strlen("kit_");
            break;
          }
        }
        break;
      }
    }
  }
  fil_reconciliar_prefixo("collection_kit_home_", grupoAntes, grupoDepois, grupos);
  fil_reconciliar_prefixo(CF_PREFIXO "kit_", pastaAntes, pastaDepois, pastas);
  cf_reconciliar_prefixo("kit_", pastaAntes, pastaDepois, pastas);
}

HkResultado homekit_aplicar_json(const char *json) {
  // Valida num kit a parte: um JSON ruim nao derruba o kit que esta na Home.
  static HkKit novo, validado;
  char nome[48], *s;
  HkResultado r = hk_ler(json, &novo, addonInstalado);
  if (perfilLido != perfis_ativo()) lerDoPerfil();
  ignorados = novo.pulAddon + novo.pulFonte + novo.pulPasta + novo.pulArte;
  if (r != HK_OK) return r;
  s = hk_serializar(&novo);
  if (!s || hk_ler(s, &validado, NULL) != HK_OK) { free(s); return HK_ERR_JSON; }
  arquivo(nome, sizeof nome);
  if (!dados_gravar(nome, s)) printf("[kit] nao deu para guardar o kit: vale so ate fechar o app\n");
  reconciliarFileiras(&validado);
  // Relido do proprio texto guardado: `kit` fica com os ponteiros dele mesmo.
  if (hk_ler(s, &kit, NULL) != HK_OK) { free(s); return HK_ERR_JSON; }
  free(s);
  porNaHome();
  colfileiras_sincronizar();
  printf("[kit] kit de Home importado: %d pastas em %d fileiras; fora: %d addon, %d fonte, %d pasta, %d arte\n",
         kit.nPastas, kit.nGrupos, novo.pulAddon, novo.pulFonte, novo.pulPasta, novo.pulArte);
  return HK_OK;
}

void homekit_remover(void) {
  char nome[48];
  // So o fio principal usa o perfil do pedido. O download termina e o
  // passo recolhe o fio e libera o corpo, sem aplicar a resposta.
  perfilDoPedido = -1;
  arquivo(nome, sizeof nome);
  dados_apagar(nome);
  esquecer();
  reconciliarFileiras(NULL);
  colfileiras_sincronizar();
  urlAtiva[0] = 0;
  avisoPend[0] = 0;
  resultado = -1;
  ignorados = 0;
}

void homekit_esquecer_disco(void) {
  char nome[48];
  int maxP = CONTA_PERFIL_MAX > 16 ? CONTA_PERFIL_MAX : 16;
  for (int p = 1; p <= maxP; p++) {
    snprintf(nome, sizeof nome, "kit-home-p%d.json", p);
    dados_apagar(nome);
  }
  esquecer();
  if (!fioVivo) urlPedida[0] = 0;
  urlAtiva[0] = 0;
  avisoPend[0] = 0;
  perfilDoPedido = -1;
  sessaoDoPedido = 0;
  perfilLido = -1;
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
  if (!n) { homekit_remover(); return; }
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
  if (fioVivo && atomic_load_explicit(&estado, memory_order_acquire) == 3) {
    pthread_join(fio, NULL);
    fioVivo = 0;
    atomic_store_explicit(&estado, 0, memory_order_release);
    // Uma remocao ou troca de perfil invalida a resposta.
    if (perfilDoPedido == perfis_ativo() && sessaoDoPedido == perfis_sessao_geracao()) {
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
        const char *msg = homekit_estado_texto();
        if (msg) snprintf(avisoPend, sizeof avisoPend, "%s", i18n(msg));
        printf("[kit] importacao recusada (%d): %s\n", resultado, rede_url_publica(urlPedida, (char[160]){0}, 160));
      }
    }
    free(corpo); corpo = NULL;
  }
  if (perfilLido != perfis_ativo()) lerDoPerfil();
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
  if (homekit_baixando()) return "baixando…";
  switch (resultado) {
    case HK_ERR_JSON:   return "isso não é um kit de Home";
    case HK_ERR_VERSAO: return "kit feito para uma versão mais nova do app";
    case HK_ERR_VAZIO:  return "nenhuma fileira do kit serve aqui";
    case HK_ERR_GRANDE: return "kit grande demais";
    case 100:           return "sem resposta do servidor";
    case 101:           return "o endereço precisa começar com http";
    case 102:           return "o endereço é grande demais";
    default:            return NULL;
  }
}
