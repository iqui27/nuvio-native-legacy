#include "catordem.h"
#include "js.h"
#include "memtemp.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <pthread.h>

// Chave de DESATIVAR do web (<base>_<tipo>_<catalogoId>_<nome>) nao cabe em 192:
// so a base do Xperience tem 367 caracteres. A lista de ocultos guarda as duas
// formas misturadas, entao ela usa o tamanho da maior.
#define CATORD_DESL 384

// CONCORRENCIA (#203): catordem_ler roda no fio do sync e a `montar` da
// descoberta (e o hash da home) le por catordem_n/catordem_chave em outro. Duas
// bancadas: o leitor monta na que nao esta publicada e so troca o ponteiro
// `vivo` sob `trava`; as consultas olham `vivo` sob a mesma trava. Nenhuma
// chave pode sair por referencia: o sync pode reutilizar a bancada logo depois.
#define CATORD_HASH 4096
#define CATORD_VAZIO 0xffff

// Os textos vivem em blocos alocados quando a lista chega neles e NUNCA soltos
// durante a execucao: as duas bancadas cheias eram
// 2,3 MiB, e uma conta comum grava algumas dezenas de chaves.
#define CATORD_BLOCO 64
#define CATORD_BLOCOS ((CATORD_MAX + CATORD_BLOCO - 1) / CATORD_BLOCO)
typedef struct {
  char (*ord[CATORD_BLOCOS])[CATORD_CHAVE];
  int  no;
  char (*ocu[CATORD_BLOCOS])[CATORD_DESL];
  int  nc;
  // Igualdade exata, nao identidade aproximada: a tabela so escolhe candidatos.
  uint16_t ordCab[CATORD_HASH], ordProx[CATORD_MAX];
  uint16_t ocuCab[CATORD_HASH], ocuProx[CATORD_MAX];
} Banca;
static Banca bancas[2];
static Banca *vivo = &bancas[0];
static Banca *alvo = &bancas[0];   // onde add* escreve (so durante a leitura)
#define BANCA_ORD(b, i) ((b)->ord[(i) / CATORD_BLOCO][(i) % CATORD_BLOCO])
#define BANCA_OCU(b, i) ((b)->ocu[(i) / CATORD_BLOCO][(i) % CATORD_BLOCO])
#define ordem(i) BANCA_ORD(alvo, i)
#define nOrdem  (alvo->no)
#define ocultos(i) BANCA_OCU(alvo, i)
#define nOcultos (alvo->nc)
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static int  temOrdem;
static int  temNLanc, valNLanc, temSublinhado, valSublinhado;
static unsigned revisao;
unsigned catordem_revisao(void) {
  unsigned r;
  pthread_mutex_lock(&trava); r = revisao; pthread_mutex_unlock(&trava);
  return r;
}
// Itens da resposta que nao couberam (ordem ou ocultos), so para o log.
static int nAlem;

// Impressao digital do que foi lido. Substitui as copias inteiras de antes
// (antesOrdem/antesOcultos: 442 KB com 768 itens, 1,2 MB com 2048).
static unsigned long long assinaturaLida(void) {
  unsigned long long h = 1469598103934665603ULL;
  int i;
  const unsigned char *b;
  for (i = 0; i < nOrdem; i++) {
    for (b = (const unsigned char *)ordem(i); *b; b++) h = (h ^ *b) * 1099511628211ULL;
    h = (h ^ 1u) * 1099511628211ULL;
  }
  h = (h ^ (unsigned)nOrdem) * 1099511628211ULL;
  for (i = 0; i < nOcultos; i++) {
    for (b = (const unsigned char *)ocultos(i); *b; b++) h = (h ^ *b) * 1099511628211ULL;
    h = (h ^ 2u) * 1099511628211ULL;
  }
  return (h ^ (unsigned)nOcultos) * 1099511628211ULL;
}

// ---------------------------------------------------------------- leitura

// Fim de UM elemento de array. js_fim so sabe andar sobre objeto e array; a
// forma legada e um array de STRINGS, e sem isto js_prox nunca avancava — a
// ordem legada seria lida com um item so, em silencio.
static const char *fimElemento(const char *p) {
  if (*p == '"') {
    const char *q = p + 1;
    while (*q && *q != '"') { if (*q == '\\' && q[1]) q++; q++; }
    return *q ? q + 1 : q;
  }
  return js_fim(p);
}

static void minusculas(char *s) {
  for (; *s; s++) *s = (char)tolower((unsigned char)*s);
}

static unsigned hashChave(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  unsigned h = 2166136261u;
  while (*p) { h ^= *p++; h *= 16777619u; }
  return h;
}

// A dedupe da conta era uma varredura por item recebido. Com CATORD_MAX cheio,
// uma resposta unica fazia mais de dois milhoes de strcmp por lista no fio do
// sync. As cabecas ficam na propria bancada para publicar de forma atomica.
static void addOrdem(const char *chave) {
  unsigned h, hi, x, k;
  if (!chave || !chave[0]) return;
  h = hashChave(chave) & (CATORD_HASH - 1u);
  for (x = alvo->ordCab[h]; x != CATORD_VAZIO; x = alvo->ordProx[x])
    if (!strcmp(ordem(x), chave)) return;
  if (nOrdem >= CATORD_MAX) { nAlem++; return; }
  k = (unsigned)nOrdem;
  if (!alvo->ord[k / CATORD_BLOCO] &&
      !(alvo->ord[k / CATORD_BLOCO] = calloc(CATORD_BLOCO, CATORD_CHAVE))) { nAlem++; return; }
  nOrdem++;
  snprintf(ordem(k), CATORD_CHAVE, "%s", chave);
  // A procura usa a chave recebida, como o strcmp antigo; a insercao usa o
  // texto realmente gravado. Sem isso uma extensao truncada entrava num balde
  // e a chave curta equivalente procurava em outro.
  hi = hashChave(ordem(k)) & (CATORD_HASH - 1u);
  alvo->ordProx[k] = alvo->ordCab[hi];
  alvo->ordCab[hi] = (uint16_t)k;
}

static void addOculto(const char *chave) {
  unsigned h, hi, x, k;
  if (!chave || !chave[0]) return;
  h = hashChave(chave) & (CATORD_HASH - 1u);
  for (x = alvo->ocuCab[h]; x != CATORD_VAZIO; x = alvo->ocuProx[x])
    if (!strcmp(ocultos(x), chave)) return;
  if (nOcultos >= CATORD_MAX) { nAlem++; return; }
  k = (unsigned)nOcultos;
  if (!alvo->ocu[k / CATORD_BLOCO] &&
      !(alvo->ocu[k / CATORD_BLOCO] = calloc(CATORD_BLOCO, CATORD_DESL))) { nAlem++; return; }
  nOcultos++;
  snprintf(ocultos(k), CATORD_DESL, "%s", chave);
  hi = hashChave(ocultos(k)) & (CATORD_HASH - 1u);
  alvo->ocuProx[k] = alvo->ocuCab[hi];
  alvo->ocuCab[hi] = (uint16_t)k;
}

// syncItemKey() do web: colecao vira `collection_<id>`, catalogo vira
// `<addonId>_<tipo>_<catalogoId>`. Sem as tres partes o item NAO tem
// identidade e e descartado — casar pela metade poria a fileira errada no
// lugar da que a pessoa escolheu.
static int chaveDoItem(const char *ini, const char *fim, char *dst, size_t tam) {
  char addon[96], tipo[32], cat[96], col[96], b[32];
  if (js_bruto(ini, fim, "is_collection", b, sizeof b) ||
      js_bruto(ini, fim, "isCollection", b, sizeof b)) {
    if (strstr(b, "true")) {
      col[0] = 0;
      if (!js_texto(ini, fim, "collection_id", col, sizeof col))
        js_texto(ini, fim, "collectionId", col, sizeof col);
      if (!col[0]) return 0;
      snprintf(dst, tam, "collection_%s", col);
      return 1;
    }
  }
  addon[0] = tipo[0] = cat[0] = 0;
  if (!js_texto(ini, fim, "addon_id", addon, sizeof addon))
    js_texto(ini, fim, "addonId", addon, sizeof addon);
  js_texto(ini, fim, "type", tipo, sizeof tipo);
  if (!js_texto(ini, fim, "catalog_id", cat, sizeof cat))
    js_texto(ini, fim, "catalogId", cat, sizeof cat);
  if (!addon[0] || !tipo[0] || !cat[0]) return 0;
  minusculas(tipo);
  snprintf(dst, tam, "%s_%s_%s", addon, tipo, cat);
  return 1;
}

// Formato moderno: `items: [{addon_id, type, catalog_id, enabled, order}]`.
// `order` manda, e nao a posicao no array — o web ordena por ele antes de
// gravar, mas nada garante que o servidor devolva ja ordenado.
static int lerItens(const char *ini, const char *fim) {
  typedef struct { char chave[CATORD_CHAVE]; int pos, ligado; } Ent;
  // Applied on the main thread, like the module state. Keep TV stacks small.
  Ent *v NV_TEMP = malloc(sizeof *v * CATORD_MAX);
  int nv = 0, i, j;
  if (!v) return 0;
  const char *p = js_array(ini, fim, "items");
  if (!p) {
    char raw[32];
    if (!js_bruto(ini, fim, "items", raw, sizeof raw)) return 0;
    const char *q = raw;
    while (*q && (unsigned char)*q <= ' ') q++;
    if (*q++ != '[') return 0;
    while (*q && (unsigned char)*q <= ' ') q++;
    return *q == ']';
  }
  for (; p; p = js_prox(fimElemento(p))) {
    const char *f = fimElemento(p);
    char b[32];
    if (*p != '{') continue;
    if (nv >= CATORD_MAX) { nAlem++; continue; }
    if (!chaveDoItem(p, f, v[nv].chave, CATORD_CHAVE)) continue;
    v[nv].pos  = js_int(p, f, "order", nv);
    // `enabled !== false`: ausente significa LIGADO. Tratar ausencia como
    // desligado esconderia toda fileira que o web nunca precisou marcar.
    v[nv].ligado = !(js_bruto(p, f, "enabled", b, sizeof b) && strstr(b, "false"));
    nv++;
  }
  if (!nv) return 0;
  // Ordena indices, nao as Ent de 192+ bytes. O merge e estavel como a
  // insercao antiga, mas o pior caso de 2048 posicoes invertidas nao copia
  // centenas de megabytes dentro da pilha estatica.
  { static uint16_t ix[CATORD_MAX], rasc[CATORD_MAX];
    uint16_t *cur = ix, *tmp = rasc;
    int larg, a, meio, fim;
    for (i = 0; i < nv; i++) ix[i] = (uint16_t)i;
    for (larg = 1; larg < nv; larg *= 2) {
      for (a = 0; a < nv; a += larg * 2) {
        int e = a, d, q = a;
        meio = a + larg < nv ? a + larg : nv;
        fim = a + larg * 2 < nv ? a + larg * 2 : nv;
        d = meio;
        while (e < meio && d < fim)
          tmp[q++] = v[cur[e]].pos <= v[cur[d]].pos ? cur[e++] : cur[d++];
        while (e < meio) tmp[q++] = cur[e++];
        while (d < fim) tmp[q++] = cur[d++];
      }
      { uint16_t *t = cur; cur = tmp; tmp = t; }
    }
    for (j = 0; j < nv; j++) {
      int k = cur[j];
      addOrdem(v[k].chave);
      if (!v[k].ligado) addOculto(v[k].chave);
    }
  }
  return 1;
}

// Formato legado: arrays de chaves soltas, sob o PRIMEIRO nome que existir.
// Os cinco nomes nao sao invencao: e o que `firstStringArrayFromRaw` procura,
// nessa ordem, porque o blob mudou de nome tres vezes na vida do app web.
static int lerLista(const char *ini, const char *fim, const char *const *nomes,
                    int nNomes, void (*add)(const char *)) {
  int i, achou = 0;
  for (i = 0; i < nNomes && !achou; i++) {
    const char *p = js_array(ini, fim, nomes[i]);
    char bruto[64];
    // Presente porem VAZIO tambem conta como resposta: js_array devolve NULL
    // para `[]`, e sem esta conferencia o leitor cairia no nome seguinte.
    if (!p && js_bruto(ini, fim, nomes[i], bruto, sizeof bruto) && bruto[0] == '[')
      return 1;
    if (!p) continue;
    achou = 1;
    for (; p; p = js_prox(fimElemento(p))) {
      char chave[CATORD_DESL];
      const char *f = fimElemento(p);
      size_t n;
      if (*p != '"') continue;
      n = (size_t)(f - p) - 2;
      if (n + 1 > sizeof chave) continue;
      memcpy(chave, p + 1, n);
      chave[n] = 0;
      add(chave);
    }
  }
  return achou;
}

// O objeto de ajustes dentro da resposta. A RPC devolve `[{...}]`, o campo
// pode chamar `settings_json` ou `settingsJson`, e — como no web — a propria
// linha serve de blob quando nenhum dos dois existe.
static const char *blobDe(const char *resposta, const char **fimOut) {
  const char *p = js_raiz_array(resposta);
  const char *obj = p ? p : resposta;
  const char *fim;
  if (!obj) return NULL;
  while (*obj && (unsigned char)*obj <= ' ') obj++;
  if (*obj != '{') return NULL;
  fim = js_fim(obj);
  { const char *nomes[2] = { "\"settings_json\"", "\"settingsJson\"" };
    int i;
    for (i = 0; i < 2; i++) {
      const char *k = strstr(obj, nomes[i] );
      if (!k || k >= fim) continue;
      k = strchr(k, ':');
      if (!k) continue;
      k++;
      while (*k && (unsigned char)*k <= ' ') k++;
      if (*k != '{') continue;   // string serializada nao e aplicada pela metade
      *fimOut = js_fim(k);
      return k;
    }
  }
  *fimOut = fim;
  return obj;
}

// A resposta que deixou `vivo` como esta. A conta manda a mesma em todo ciclo (e a
// copia local ja a leu no arranque): rele-la no desenho custava 2,2 ms de um ARM de
// servidor com 600 itens, bem mais numa TV, para devolver 0. So quem troca `vivo`
// mexe aqui.
static unsigned long long lidaHash;
static size_t lidaTam;
static unsigned long long somarResposta(const char *s, size_t *tam) {
  unsigned long long h = 14695981039346656037ULL;
  const char *p = s;
  for (; *p; p++) h = (h ^ (unsigned char)*p) * 1099511628211ULL;
  *tam = (size_t)(p - s);
  return h;
}

int catordem_ler(const char *resposta) {
  unsigned long long antes;
  int nAntesOrdem, nAntesOcultos, mudou = 0;
  int nlAntes = temNLanc, vnlAntes = valNLanc;
  int suAntes = temSublinhado, vsuAntes = valSublinhado;
  int nlNovo = temNLanc, vnlNovo = valNLanc, suNovo = temSublinhado, vsuNovo = valSublinhado;
  const char *fim = NULL, *blob;
  static const char *NOMES_ORDEM[4] = {
    "catalog_order_keys", "home_catalog_order", "catalog_order", "order"
  };
  static const char *NOMES_OFF[5] = {
    "disabled_catalog_keys", "hidden_catalog_keys", "catalog_disabled_keys",
    "home_catalog_disabled", "disabled"
  };
  alvo = vivo;                    // so este fio troca `vivo`: ler sem trava
  if (!resposta || !*resposta) { printf("[catordem] resposta vazia\n"); return 0; }
  size_t tam;
  unsigned long long hash = somarResposta(resposta, &tam);
  if (tam == lidaTam && hash == lidaHash) return 0;
  blob = blobDe(resposta, &fim);
  // DIZ QUAL DOS CASOS E. Este ponto ja devolveu 0 em silencio uma vez, e do
  // lado de fora "a home nao obedeceu" ficava indistinguivel de "o servidor
  // nao tem a funcao".
  //
  // E separa o `[]` do resto: MEDIDO na conta real, a RPC responde 200 com
  // array VAZIO quando ninguem gravou ordem naquele perfil. Isso e o servidor
  // funcionando e a conta sem configuracao — chamar de "blob irreconhecivel"
  // mandaria procurar defeito onde nao ha. Os 80 primeiros bytes bastam para
  // reconhecer a forma das outras respostas sem despejar o blob inteiro no log
  // a cada ciclo de sync.
  if (!blob) {
    const char *q = resposta;
    while (*q && (unsigned char)*q <= ' ') q++;
    if (q[0] == '[' && q[1] == ']')
      printf("[catordem] a conta nao gravou ordem de catalogos neste perfil\n");
    else
      printf("[catordem] sem settings_json reconhecivel em: %.80s\n", resposta);
    return 0;
  }

  antes = assinaturaLida();
  nAntesOrdem = nOrdem; nAntesOcultos = nOcultos;
  // Monta na bancada que NAO esta publicada; se nenhum formato responder, `vivo`
  // continua intacto e nada precisa ser desfeito.
  nAlem = 0;
  alvo = (vivo == &bancas[0]) ? &bancas[1] : &bancas[0];
  nOrdem = nOcultos = 0;
  memset(alvo->ordCab, 0xff, sizeof alvo->ordCab);
  memset(alvo->ocuCab, 0xff, sizeof alvo->ocuCab);

  if (!lerItens(blob, fim)) {
    int a = lerLista(blob, fim, NOMES_ORDEM, 4, addOrdem);
    int d = lerLista(blob, fim, NOMES_OFF, 5, addOculto);
    // Nenhum dos dois formatos respondeu: a conta nao tem ordem gravada. Nao e
    // ordem VAZIA — devolver a lista local para o comeco aqui apagaria a home.
    if (!a && !d) {
      printf("[catordem] a conta nao gravou ordem nem catalogos ocultos\n");
      alvo = vivo;
      return 0;
    }
  }

  { char b[16];
    if (js_bruto(blob, fim, "hide_unreleased_content", b, sizeof b)) {
      nlNovo = 1; vnlNovo = strstr(b, "true") != NULL;
    }
    if (js_bruto(blob, fim, "hide_catalog_underline", b, sizeof b)) {
      suNovo = 1; vsuNovo = strstr(b, "true") != NULL;
    } }

  if (nOrdem != nAntesOrdem || nOcultos != nAntesOcultos || assinaturaLida() != antes) mudou = 1;
  if (nlAntes != nlNovo || vnlAntes != vnlNovo ||
      suAntes != suNovo || vsuAntes != vsuNovo) mudou = 1;
  pthread_mutex_lock(&trava);
  vivo = alvo;
  temOrdem = nOrdem > 0 || nOcultos > 0;
  temNLanc = nlNovo; valNLanc = vnlNovo; temSublinhado = suNovo; valSublinhado = vsuNovo;
  if (mudou) revisao++;
  pthread_mutex_unlock(&trava);
  lidaHash = hash; lidaTam = tam;
  // Imprime TAMBEM quando nao mudou nada, e dizendo qual dos dois casos e. Uma
  // conta sem ordem configurada e uma leitura que falhou davam a mesma linha
  // (nenhuma), e "a home nao obedeceu" nao tem como ser respondido assim.
  if (mudou)
    printf("[catordem] %d na ordem da conta, %d desligadas\n", nOrdem, nOcultos);
  // O TETO NAO E MAIS MUDO (#255): o que passou dele perde posicao e o
  // "desligado" — um catalogo desligado no web pode voltar como fileira.
  if (nAlem)
    printf("[catordem] %d item(ns) da conta alem do teto de %d: ficam sem posicao e sem desligar\n",
           nAlem, CATORD_MAX);
  else if (!temOrdem)
    printf("[catordem] a conta nao tem ordem de catalogos gravada\n");
  return mudou;
}

// ---------------------------------------------------------------- consulta

static int lerInt(const int *p) {
  int v;
  pthread_mutex_lock(&trava); v = *p; pthread_mutex_unlock(&trava);
  return v;
}
int         catordem_tem_ordem(void) { return lerInt(&temOrdem); }
int         catordem_n(void) {
  int v;
  pthread_mutex_lock(&trava); v = vivo->no; pthread_mutex_unlock(&trava);
  return v;
}

// fil_migrar_197 recebe varias chaves juntas. Um unico buffer por fio
// repetiria a ultima chave em todas as posicoes. Aloque por bloco sob demanda.
typedef struct {
  char (*ord[CATORD_BLOCOS])[CATORD_CHAVE];
} CopiaOrdem;

static pthread_key_t copiaKey;
static pthread_once_t copiaOnce = PTHREAD_ONCE_INIT;
static int copiaOk;

static void liberarCopia(void *p) {
  CopiaOrdem *copia = p;
  for (int i = 0; i < CATORD_BLOCOS; i++) free(copia->ord[i]);
  free(copia);
}

static void criarChaveCopia(void) {
  copiaOk = pthread_key_create(&copiaKey, liberarCopia) == 0;
}

const char *catordem_chave(int i) {
  const char *r = "";
  if (i < 0 || i >= CATORD_MAX) return "";
  pthread_once(&copiaOnce, criarChaveCopia);
  if (!copiaOk) return "";
  CopiaOrdem *copia = pthread_getspecific(copiaKey);
  if (!copia) {
    copia = calloc(1, sizeof *copia);
    if (!copia || pthread_setspecific(copiaKey, copia)) {
      free(copia);
      return "";
    }
  }
  int bloco = i / CATORD_BLOCO;
  if (!copia->ord[bloco]) {
    copia->ord[bloco] = calloc(CATORD_BLOCO, CATORD_CHAVE);
    if (!copia->ord[bloco]) return "";
  }
  pthread_mutex_lock(&trava);
  if (i < vivo->no) r = strcpy(BANCA_ORD(copia, i), BANCA_ORD(vivo, i));
  pthread_mutex_unlock(&trava);
  return r;
}

static int hashOcultaTem(const Banca *b, const char *chave) {
  unsigned x;
  if (!chave || !chave[0] || !b->nc) return 0;
  for (x = b->ocuCab[hashChave(chave) & (CATORD_HASH - 1u)]; x != CATORD_VAZIO; x = b->ocuProx[x])
    if (!strcmp(BANCA_OCU(b, x), chave)) return 1;
  return 0;
}

int catordem_unir(const char *const *locais, int nLocais, int *saida, int max) {
  int n = 0, i, j;
  Banca *b;
  // Locais vem do registro de fileiras (FIL_MAX) ou dos catalogos declarados;
  // nao do tamanho da ordem da conta. Pilha fixa, como era (6 KB).
  char usado[6144];
  uint16_t *mem = NULL, *cab = NULL, *prox = NULL;
  int nBaldes = 16, temRemoto;
  if (!locais || !saida || nLocais < 1) return 0;
  if (nLocais > (int)sizeof usado) nLocais = (int)sizeof usado;
  memset(usado, 0, (size_t)nLocais);
  // Sem ordem remota nao ha o que procurar; nao aloque indice so para devolver
  // a identidade. A leitura e so heuristica de custo: se uma publicacao cruzar
  // aqui, o percurso linear abaixo continua correto sob a trava.
  pthread_mutex_lock(&trava);
  temRemoto = vivo->no > 0;
  pthread_mutex_unlock(&trava);
  while (nBaldes < nLocais * 2) nBaldes <<= 1;
  if (temRemoto)
    mem = malloc(sizeof *mem * (size_t)(nBaldes + nLocais));
  if (mem) {
    cab = mem;
    prox = mem + nBaldes;
    memset(cab, 0xff, sizeof *cab * (size_t)nBaldes);
    for (j = 0; j < nLocais; j++) {
      unsigned h;
      if (!locais[j] || !locais[j][0]) continue;
      h = hashChave(locais[j]) & (unsigned)(nBaldes - 1);
      prox[j] = cab[h];
      cab[h] = (uint16_t)j;
    }
  }
  pthread_mutex_lock(&trava);
  b = vivo;
  if (mem) {
    // Indice transitario das chaves locais: no maximo ~45 KiB com o teto de
    // 6144 entradas. Em colisao, o menor indice livre vence — exatamente o
    // primeiro que a varredura antiga encontraria. Sem malloc, o percurso
    // linear abaixo e preservado byte a byte.
    for (i = 0; i < b->no && n < max; i++) {
      unsigned x = cab[hashChave(BANCA_ORD(b, i)) & (unsigned)(nBaldes - 1)];
      int melhor = -1;
      while (x != CATORD_VAZIO) {
        if (!usado[x] && locais[x] && !strcmp(locais[x], BANCA_ORD(b, i)) &&
            (melhor < 0 || (int)x < melhor)) melhor = (int)x;
        x = prox[x];
      }
      if (melhor >= 0) { saida[n++] = melhor; usado[melhor] = 1; }
    }
    pthread_mutex_unlock(&trava);
    free(mem);
  } else {
    for (i = 0; i < b->no; i++)
      for (j = 0; j < nLocais && n < max; j++)
        if (!usado[j] && locais[j] && !strcmp(locais[j], BANCA_ORD(b, i))) {
          saida[n++] = j; usado[j] = 1; break;
        }
    pthread_mutex_unlock(&trava);
  }
  // O QUE O REMOTO NAO CONHECE NAO SE PERDE: vai para o fim, na ordem em que
  // ja estava. Sem este laco, todo catalogo instalado depois de a ordem ter
  // sido gravada sumiria da home a cada sync.
  for (j = 0; j < nLocais && n < max; j++) if (!usado[j]) saida[n++] = j;
  return n;
}

typedef struct {
  int cab, prox;  // indice por chave, elos guardados como indice + 1
  int visitada, selecionada;
  int ordem;
} Projecao;

static int buscarLinha(const CatordemLinha *linhas, const Projecao *p, int n,
                       const char *instalacao, const char *chave) {
  int elo = p[hashChave(chave) % n].cab;
  while (elo) {
    int i = elo - 1;
    if (!strcmp(linhas[i].chave, chave) && !strcmp(linhas[i].instalacao, instalacao))
      return i;
    elo = p[i].prox;
  }
  return -1;
}

int catordem_projetar(const CatordemLinha *linhas, const int *manual, int n,
                      int perfil, const char *seguir, const CatordemManifesto *manifesto,
                      int *saida) {
  if (!n) return 0;
  if (n < 0 || !linhas || !manual || !saida || manual == saida) return -1;
  Projecao *p = calloc((size_t)n, sizeof *p);
  if (!p) return -1;
  int visiveis = 0;
  for (int k = 0; k < n; k++) {
    int i = manual[k];
    if (i < 0 || i >= n || p[i].visitada) {
      free(p);
      return -1;
    }
    p[i].visitada = 1;
    const CatordemLinha *l = &linhas[i];
    if (l->oculta) continue;
    // Sem identidade completa (ex.: fileira do app), preserve a posicao.
    if (l->instalacao && *l->instalacao && l->chave && *l->chave) {
      if (buscarLinha(linhas, p, n, l->instalacao, l->chave) >= 0) continue;
      unsigned h = hashChave(l->chave) % n;
      p[i].prox = p[h].cab;
      p[h].cab = i + 1;
    }
    saida[visiveis++] = i;
  }

  if (seguir && *seguir && manifesto && manifesto->perfil == perfil &&
      manifesto->instalacao && !strcmp(manifesto->instalacao, seguir) && manifesto->chaves) {
    int livres = 0;
    for (int novas = 0; novas <= 1; novas++) {
      for (int k = 0; k < manifesto->n; k++) {
        const char *chave = manifesto->chaves[k];
        if (!chave || !*chave) continue;
        int i = buscarLinha(linhas, p, n, seguir, chave);
        if (i < 0 || p[i].selecionada || linhas[i].fixada || linhas[i].manual ||
            !!linhas[i].nova != novas) continue;
        p[i].selecionada = 1;
        p[livres++].ordem = i;
      }
    }
    // A mesma selecao define destinos e origens, mesmo com manifesto parcial.
    int pos = 0;
    for (int k = 0; k < visiveis; k++)
      if (p[saida[k]].selecionada) saida[k] = p[pos++].ordem;
  }
  free(p);
  return visiveis;
}

int catordem_oculta(const char *chave, const char *chaveDesativar) {
  int r;
  pthread_mutex_lock(&trava);
  r = hashOcultaTem(vivo, chave) || hashOcultaTem(vivo, chaveDesativar);
  pthread_mutex_unlock(&trava);
  return r;
}

// Era uma volta em catordem_n/catordem_chave por fileira visivel, duas travas de
// mutex por par: centenas de fileiras x centenas de chaves da conta, boa parte
// dos 15-25 ms de colfileiras_sincronizar na TCL. A tabela da ordem ja existia.
void catordem_situacao(const char *const *chaves, int n, int *ocultas, char *naOrdem) {
  pthread_mutex_lock(&trava);
  const Banca *b = vivo;
  for (int i = 0; i < n; i++) {
    unsigned x;
    ocultas[i] = hashOcultaTem(b, chaves[i]);
    naOrdem[i] = 0;
    // Sem itens as cabecas podem estar zeradas (catordem_esquecer), nao vazias.
    if (!b->no || !chaves[i] || !chaves[i][0]) continue;
    for (x = b->ordCab[hashChave(chaves[i]) & (CATORD_HASH - 1u)]; x != CATORD_VAZIO; x = b->ordProx[x])
      if (!strcmp(BANCA_ORD(b, x), chaves[i])) { naOrdem[i] = 1; break; }
  }
  pthread_mutex_unlock(&trava);
}

int catordem_tem_ocultar_nao_lancados(void) { return lerInt(&temNLanc); }
int catordem_ocultar_nao_lancados(void)     { return lerInt(&valNLanc); }
int catordem_tem_ocultar_sublinhado(void)   { return lerInt(&temSublinhado); }
int catordem_ocultar_sublinhado(void)       { return lerInt(&valSublinhado); }

void catordem_esquecer(void) {
  pthread_mutex_lock(&trava);
  revisao++;
  temOrdem = 0;
  temNLanc = valNLanc = temSublinhado = valSublinhado = 0;
  lidaTam = 0;
  for (int b = 0; b < 2; b++) {         // as duas: n=0 e sem chave de quem saiu
    Banca *z = &bancas[b];
    z->no = z->nc = 0;
    for (int i = 0; i < CATORD_BLOCOS; i++) {
      if (z->ord[i]) memset(z->ord[i], 0, CATORD_BLOCO * sizeof *z->ord[i]);
      if (z->ocu[i]) memset(z->ocu[i], 0, CATORD_BLOCO * sizeof *z->ocu[i]);
    }
    memset(z->ordCab, 0, sizeof z->ordCab); memset(z->ordProx, 0, sizeof z->ordProx);
    memset(z->ocuCab, 0, sizeof z->ocuCab); memset(z->ocuProx, 0, sizeof z->ocuProx);
  }
  pthread_mutex_unlock(&trava);
}
