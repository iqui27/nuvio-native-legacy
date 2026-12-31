// IALEGTRAD — reproducao simulada: o video "anda" por posicoes e o worker e
// um poster falso. Prova: blocos a frente sao traduzidos a tempo, consenti-
// mento desligado nao envia nada, salto cancela e rearma, somente o trecho
// traduzido entra na segunda faixa. Nenhum byte de rede real.
#include "../src/ialegenda.c"
#include "../src/ialegtrad.c"
#include "ialegtrad_base.h"
#include "ialegtrad_lote.h"
#include "linguas.h"
#include "catalogo.h"
#include <utime.h>
#include <sys/stat.h>
#include <assert.h>
#include <unistd.h>

static int episodioTeste = 1, perfilTeste = 1;
static const char *pastaTeste;
const char *dados_dir(void) { return pastaTeste; }
int dados_apagar(const char *nome) {
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/%s", pastaTeste, nome);
  return remove(caminho) == 0;
}
int perfis_ativo(void) { return perfilTeste; }
unsigned long long farolconsent_identidade(int *via, unsigned long long *g) { return 1; }
int player_indice(void) { return 0; }
void player_episodio_atual(int *t, int *e) { *t = 1; *e = episodioTeste; }
const CatItem *cat_item(int i) {
  static const CatItem item = {.imdb = "tt123"};
  return &item;
}

// ---- poster simulado: traduz ecoando "PT:<texto>" para cada id ------------
int farolconsent_llm_ativo(void) { return 1; }
const char *i18n(const char *s) { return s; }
static int chamadas;
static int segurar;   // 1 = demora propositalmente (simula API lenta)
static char ultimaUrl[512];
static char ultimoCabChave[128];
static int chaveModo; // 0 = sem chave, 1/3 = Gemini valida, 2 = invalida
static int chaveFalsa(char *dst, size_t cap) {
  if (chaveModo == 1 || chaveModo == 3) {
    snprintf(dst, cap, chaveModo == 3 ? "  AIza-SENTINEL-BYOK-1538\n" : "AIza-SENTINEL-BYOK-1538");
    return 1;
  }
  if (chaveModo == 2) {
    snprintf(dst, cap, "chave com espaco");
    return 1;
  }
  if (dst && cap) dst[0] = 0;
  return 0;
}

static void anotarPedido(const char *url, const char *const *cab) {
  snprintf(ultimaUrl, sizeof ultimaUrl, "%s", url ? url : "");
  ultimoCabChave[0] = 0;
  for (int i = 0; cab && cab[i]; i++)
    if (!strncmp(cab[i], "x-goog-api-key: ", 16))
      snprintf(ultimoCabChave, sizeof ultimoCabChave, "%s", cab[i] + 16);
}

// Le os pares escapados dentro do prompt JSON externo. As falas do fixture
// sao ASCII simples; o cliente continua validando a resposta inteira.
static char *respostaGemini(const char *corpo, int *http) {
  *http = 200;
  if (!strstr(corpo, "Brazilian Portuguese") || !strstr(corpo, "responseMimeType") ||
      strstr(corpo, "AIza-SENTINEL")) return NULL;
  {
    AioJsonArena arena;
    AioJsonDoc doc;
    assert(aiojson_arena_init(&arena, 32768));
    assert(aiojson_parse(&arena, corpo, strlen(corpo), &doc) == AIOJSON_OK);
    assert(aiojson_obj_get(doc.root, "contents") && aiojson_obj_get(doc.root, "generationConfig"));
    aiojson_arena_free(&arena);
  }
  static char resp[32768];
  char inner[16384];
  size_t o = 0;
  o += (size_t)snprintf(inner + o, sizeof inner - o, "{\"falas\":{");
  const char *p = corpo;
  int primeiro = 1;
  const char *padraoId = "\\\"id\\\":\\\"";
  const char *padraoTexto = "\\\"texto\\\":\\\"";
  while ((p = strstr(p, padraoId)) != NULL) {
    p += strlen(padraoId);
    char id[24]; int n = 0;
    while (*p && !(*p == '\\' && p[1] == '"') && n < 23) id[n++] = *p++;
    id[n] = 0;
    const char *t = strstr(p, padraoTexto);
    if (!t) break;
    t += strlen(padraoTexto);
    char txt[700]; int m = 0;
    while (*t && !(*t == '\\' && t[1] == '"') && m < 690) txt[m++] = *t++;
    txt[m] = 0;
    if (!primeiro) inner[o++] = ',';
    o += (size_t)snprintf(inner + o, sizeof inner - o, "\"%s\":\"PT:%s\"", id, txt);
    primeiro = 0;
    if (o > sizeof inner - 800) break;
  }
  o += (size_t)snprintf(inner + o, sizeof inner - o, "}}");
  char esc[24576];
  jsEscape(esc, sizeof esc, inner);
  snprintf(resp, sizeof resp,
      "{\"candidates\":[{\"content\":{\"parts\":[{\"text\":\"%s\"}]},\"role\":\"model\"}]}", esc);
  return strdup(resp);
}

// ---- poster simulado: traduz ecoando "PT:<texto>" para cada id ------------
static char *posterFalso(const char *url, int segundos, const char *const *cab,
                         const char *corpo, int *http) {
  (void)segundos;
  chamadas++;
  anotarPedido(url, cab);
  if (strstr(url, "generativelanguage.googleapis.com")) return respostaGemini(corpo, http);
  *http = 200;
  if (!strstr(url, "/v1/ia/traduzir")) return NULL;
  if (segurar) usleep(60000);
  // monta {"falas":{"t0":"PT:...","t1":"PT:..."}} a partir dos blocos do corpo
  static char resp[16384];
  size_t o = 0;
  o += (size_t)snprintf(resp + o, sizeof resp - o, "{\"falas\":{");
  const char *p = corpo;
  int primeiro = 1;
  while ((p = strstr(p, "\"id\":\"")) != NULL) {
    p += 6;
    char id[24]; int n = 0;
    while (*p && *p != '"' && n < 23) id[n++] = *p++;
    id[n] = 0;
    const char *t = strstr(p, "\"texto\":\"");
    if (!t) break;
    t += 9;
    char txt[700]; int m = 0;
    while (*t && *t != '"' && m < 690) txt[m++] = *t++;
    txt[m] = 0;
    if (!primeiro) resp[o++] = ',';
    o += (size_t)snprintf(resp + o, sizeof resp - o, "\"%s\":\"PT:%s\"", id, txt);
    primeiro = 0;
    if (o > sizeof resp - 800) break;
  }
  o += (size_t)snprintf(resp + o, sizeof resp - o, "},\"conjunto\":\"x\",\"cache\":0}");
  return strdup(resp);
}

// SRT de 20 cues, 10s cada, cobrindo 200s de video.
static char srt[20000];
static void montarSrt(void) {
  size_t o = 0;
  for (int i = 0; i < 20; i++) {
    o += (size_t)snprintf(srt + o, sizeof srt - o,
        "%d\n00:%02d:%02d,000 --> 00:%02d:%02d,000\nHello world cue %d\n\n",
        i + 1, (i * 10) / 60, (i * 10) % 60,
        (i * 10 + 8) / 60, (i * 10 + 8) % 60, i);
  }
}

static void zerar(void) {
  chamadas = 0; segurar = 0;
  ialegtrad_encerrar();
}

// avanca a reproducao em passos, chamando quadro a cada passo e dando
// tempo dos fios trabalharem
static void reproduzir(double de, double ate, double passo) {
  for (double pos = de; pos <= ate; pos += passo) {
    ialegtrad_quadro(pos);
    usleep(40000);   // margem para o fio do worker simulado ir e voltar
  }
}

static int esperarTraducao(unsigned *geracao) {
  int st = IALEG_PENDENTE;
  for (int i = 0; i < 80 && st == IALEG_PENDENTE; i++) {
    usleep(10000);
    st = ialegenda_traducao_estado(geracao);
  }
  return st;
}

static void provarByok(void) {
  IaLegFala fala = {.id="t0", .texto="Hello BYOK"};
  unsigned gen = 0;
  char texto[128];

  // Sem chave: o mesmo pedido cai no worker autenticado do servidor.
  zerar();
  ialegenda_traducao_cancelar();
  ialegenda_definir_consentimento(1);
  chaveModo = 0;
  ultimaUrl[0] = 0;
  assert(ialegenda_traducao_pedir("fixture", &fala, 1));
  assert(esperarTraducao(&gen) == IALEG_PRONTO);
  assert(strstr(ultimaUrl, "worker.teste.invalid/v1/ia/traduzir"));
  assert(!ultimoCabChave[0]);
  assert(ialegenda_traducao_texto(gen, "t0", texto, sizeof texto));
  assert(!strcmp(texto, "PT:Hello BYOK"));

  // Arquivo ilegivel/invalido tambem fica no servidor: nunca vira cabecalho.
  ialegenda_traducao_cancelar();
  chaveModo = 2;
  ultimaUrl[0] = 0;
  assert(ialegenda_traducao_pedir("fixture", &fala, 1));
  assert(esperarTraducao(&gen) == IALEG_PRONTO);
  assert(strstr(ultimaUrl, "worker.teste.invalid/v1/ia/traduzir"));
  assert(!ultimoCabChave[0]);

  // Com chave valida: Gemini direto, chave so no cabecalho Google.
  ialegenda_traducao_cancelar();
  chaveModo = 3;
  ultimaUrl[0] = 0;
  ultimoCabChave[0] = 0;
  assert(ialegenda_traducao_pedir("fixture", &fala, 1));
  assert(esperarTraducao(&gen) == IALEG_PRONTO);
  assert(strstr(ultimaUrl, "generativelanguage.googleapis.com/v1beta/models/gemini-3.1-flash-lite:generateContent"));
  assert(!strcmp(ultimoCabChave, "AIza-SENTINEL-BYOK-1538"));
  assert(ialegenda_traducao_texto(gen, "t0", texto, sizeof texto));
  assert(!strcmp(texto, "PT:Hello BYOK"));

  // Consentimento desligado: nem worker nem Google recebem nada.
  ialegenda_traducao_cancelar();
  ialegenda_definir_consentimento(0);
  int antes = chamadas;
  assert(!ialegenda_traducao_pedir("fixture", &fala, 1));
  assert(chamadas == antes);
  ialegenda_definir_consentimento(1);
  chaveModo = 0;
  puts("PASS: BYOK direto no Gemini, fallback sem chave e consentimento fechado");
}

static void capturarEmbutida(void) {
  LegUiCand ativa = {.id="e2", .idioma="es", .formato="SRT", .embutida=1};
  const char *uma = "1\n00:00:03,000 --> 00:00:04,000\nHola\n\n";
  const char *duas = "1\n00:00:01,000 --> 00:00:02,000\nAntes\n\n"
                     "2\n00:00:03,000 --> 00:00:04,000\nHola\n\n";
  IaLegTradLote lote = {0};
  legenda_definir_corpo(uma);
  unsigned g = legenda_geracao();
  LegUiCand externa = {.id="a1", .idioma="es", .formato="SRT"};
  assert(!ialegtrad_capturar_embutida(&lote, 12, g, &externa, "a1", "es"));
  assert(!ialegtrad_capturar_embutida(&lote, 12, g, &ativa, NULL, "es"));
  assert(!ialegtrad_capturar_embutida(&lote, 12, g, &ativa, "e1", "es"));
  assert(!ialegtrad_capturar_embutida(&lote, 12, g, &ativa, "e2", "en"));
  assert(!lote.original);
  assert(ialegtrad_capturar_embutida(&lote, 12, g, &ativa, "e2", "spa"));
  const LegendaDocumentoInfo *info = legenda_documento_info(lote.original);
  assert(info->sessao == 12 && !info->flags && !strcmp(info->origem, "embutida"));
  assert(!strcmp(info->identidade, "e2") && !strcmp(info->idioma, "es"));
  assert(lote.n == 1 && !strcmp(lote.cues[0].texto, "Hola"));
  strcpy(lote.cues[0].texto, "Oi");
  lote.traduzido[0] = 1;

  assert(legenda_atualizar_corpo_se(duas, g));
  assert(ialegtrad_capturar_embutida(&lote, 12, g, &ativa, "e2", NULL));
  assert(lote.n == 2 && !lote.traduzido[0] && !strcmp(lote.cues[0].texto, "Antes"));
  assert(lote.traduzido[1] == 1 && !strcmp(lote.cues[1].texto, "Oi"));
  assert(lote.cues[1].inicio == 3 && lote.cues[1].fim == 4);
  LegendaDocumento *anterior = lote.original;
  assert(!ialegtrad_capturar_embutida(&lote, 13, g, &ativa, "e2", "es"));
  legenda_definir_corpo(duas);
  assert(!ialegtrad_capturar_embutida(&lote, 12, g, &ativa, "e2", "es"));
  assert(!ialegtrad_capturar_embutida(&lote, 12, legenda_geracao(), &ativa, "e2", "es"));
  assert(lote.original == anterior && lote.traduzido[1] == 1);
  legenda_desligar();
  ialegtrad_liberar_lote(&lote);
  puts("PASS: captura cumulativa da embutida por id, idioma, sessao e geracao");
}

static void selecionarBase(void) {
  LegUiCand faixas[] = {
    {.id="a1", .idioma="eng", .formato="SRT"},
    {.id="e2", .idioma="es", .formato="VTT", .embutida=1},
    {.id="e3", .idioma="EN_us", .formato="ASS", .embutida=1},
    {.id="e4", .idioma="en", .formato="SRT", .embutida=1, .tipo=LING_LEG_SDH},
    {.id="a5", .idioma="en", .formato="VTT"},
  };
  int n = sizeof faixas / sizeof faixas[0];
  assert(!ialegtrad_base(NULL, n, NULL, NULL));
  assert(!ialegtrad_base(faixas, 0, NULL, NULL));
  assert(ialegtrad_base(faixas, n, NULL, NULL) == &faixas[2]);
  assert(ialegtrad_base(faixas, n, "", "spa") == &faixas[1]);
  assert(ialegtrad_base(faixas, n, "e2", NULL) == &faixas[1]);
  assert(ialegtrad_base(faixas, n, "a5", "eng") == &faixas[4]);
  assert(!ialegtrad_base(faixas, n, "e2", "en"));
  assert(!ialegtrad_base(faixas, n, "a5", "fr"));
  assert(!ialegtrad_base(faixas, n - 1, "a5", "en"));
  assert(!ialegtrad_base(faixas, n, NULL, "fr"));
  { int idx[8];
    assert(ialegtrad_base_listar(NULL, n, idx, 8) == 0);
    assert(ialegtrad_base_listar(faixas, n, NULL, 8) == 0);
    assert(ialegtrad_base_listar(faixas, n, idx, 0) == 0);
    int total = ialegtrad_base_listar(faixas, n, idx, 8);
    assert(total == 4 && idx[0] == 2 && idx[1] == 3 && idx[2] == 0 && idx[3] == 4);  // embutidas primeiro
    assert(ialegtrad_base_listar(faixas, n, idx, 2) == 2); }
  faixas[2].letreiro = 1;
  assert(ialegtrad_base(faixas, n, NULL, "en") == &faixas[3]);
  faixas[3].tipo = LING_LEG_FORCADA;
  assert(ialegtrad_base(faixas, n, NULL, "en") == &faixas[0]);
  { int idx[8];
    int total = ialegtrad_base_listar(faixas, n, idx, 8);
    assert(total == 2 && idx[0] == 0 && idx[1] == 4); }

  LegUiCand recusadas[] = {
    {.id="iatrad-1", .idioma="eng", .formato="SRT"},
    {.id="a6", .idioma="en", .formato="VTT", .origem="ia-traducao"},
    {.id="e7", .idioma="eng", .formato="PGS", .embutida=1},
    {.id="a8", .idioma="en", .formato="SRT", .arquivo="Signs & Songs.srt"},
    {.id="a9", .idioma="en", .formato="ASS"},
    {.id="a0", .idioma="en"},
    {.id="e1", .idioma="und", .formato="SRT", .embutida=1},
  };
  for (size_t i = 0; i < sizeof recusadas / sizeof recusadas[0]; i++) {
    faixas[0] = recusadas[i];
    assert(!ialegtrad_base(faixas, 1, NULL, NULL));
    assert(!ialegtrad_base(faixas, n, faixas[0].id, NULL));
  }
  puts("PASS: base por faixa e idioma, sem substituir escolha nem retraduzir a saida");
}

static void planejarLotes(void) {
  const char *uma = "1\n00:00:03,000 --> 00:00:04,000\nFirst\n\n";
  const char *duas = "1\n00:00:03,000 --> 00:00:04,000\nFirst\n\n"
                     "2\n00:10:00,000 --> 00:10:01,000\nLater\n\n";
  const char *tres = "1\n00:00:01,000 --> 00:00:02,000\nEarlier\n\n"
                     "2\n00:00:03,000 --> 00:00:04,000\nFirst\n\n"
                     "3\n00:10:00,000 --> 00:10:01,000\nLater\n\n";
  LegendaDocumentoInfo info = {.sessao=12, .identidade="a1", .origem="addon", .idioma="en"};
  IaLegTradLote lote = {0};
  IaLegFala falas[IALEG_MAX_FALAS];
  int indices[IALEG_MAX_FALAS];
  LegendaDocumento *doc = legenda_documento_criar(uma, &info);
  assert(ialegtrad_mesclar(&lote, 7, doc));
  legenda_documento_liberar(doc);
  assert(ialegtrad_planejar(&lote, 0, falas, indices) == 1);
  assert(indices[0] == 0 && !strcmp(falas[0].texto, "First"));
  strcpy(lote.cues[0].texto, "Primeira");
  lote.traduzido[0] = 1;

  doc = legenda_documento_criar(duas, &info);
  assert(ialegtrad_mesclar(&lote, 7, doc));
  legenda_documento_liberar(doc);
  assert(!ialegtrad_planejar(&lote, 0, falas, indices));
  assert(!ialegtrad_planejar(&lote, 559, falas, indices));
  assert(ialegtrad_planejar(&lote, 560, falas, indices) == 1);
  assert(indices[0] == 1 && !strcmp(falas[0].id, "t1") && !strcmp(falas[0].texto, "Later"));

  doc = legenda_documento_criar(tres, &info);
  assert(ialegtrad_mesclar(&lote, 7, doc));
  legenda_documento_liberar(doc);
  assert(ialegtrad_planejar(&lote, 600, falas, indices) == 1);
  assert(indices[0] == 2 && !strcmp(falas[0].id, "t2") && !strcmp(falas[0].texto, "Later"));
  assert(ialegtrad_planejar(&lote, 0, falas, indices) == 1);
  assert(indices[0] == 0 && !strcmp(falas[0].texto, "Earlier"));

  strcpy(info.identidade, "a2");
  doc = legenda_documento_criar(tres, &info);
  assert(!ialegtrad_mesclar(&lote, 7, doc));
  ialegtrad_liberar_lote(&lote);
  assert(ialegtrad_mesclar(&lote, 8, doc));
  legenda_documento_liberar(doc);
  assert(ialegtrad_planejar(&lote, 0, falas, indices) == 2);
  assert(indices[1] == 1 && !strcmp(falas[1].texto, "First"));
  ialegtrad_liberar_lote(&lote);

  // A primeira captura usa a janela inicial de 180 s, nao a reposicao de 40 s.
  const char *perto = "1\n00:00:03,000 --> 00:00:04,000\nFirst\n\n"
                      "2\n00:01:40,000 --> 00:01:41,000\nSoon\n\n";
  strcpy(info.identidade, "a1");
  doc = legenda_documento_criar(perto, &info);
  assert(ialegtrad_mesclar(&lote, 9, doc));
  legenda_documento_liberar(doc);
  assert(ialegtrad_planejar(&lote, 0, falas, indices) == 2);
  assert(indices[1] == 1 && !strcmp(falas[1].texto, "Soon"));
  ialegtrad_liberar_lote(&lote);
  puts("PASS: janela cumulativa sem reenvio, salto, novos indices e troca de faixa");
}

static void mesclarLotes(void) {
  const char *primeira = "1\n00:00:03,000 --> 00:00:04,000\nHello\n\n";
  const char *duas = "1\n00:00:01,000 --> 00:00:02,000\nHello\n\n"
                     "2\n00:00:03,000 --> 00:00:04,000\nHello\n\n";
  const char *alterada = "1\n00:00:01,000 --> 00:00:02,000\nHello\n\n"
                         "2\n00:00:03,000 --> 00:00:04,000\nGoodbye\n\n";
  LegendaDocumentoInfo info = {.sessao=12, .identidade="a1", .origem="addon", .idioma="en"};
  IaLegTradLote lote = {0};
  LegendaDocumento *doc = legenda_documento_criar(primeira, &info);
  assert(ialegtrad_mesclar(&lote, 7, doc));
  legenda_documento_liberar(doc);
  assert(lote.n == 1 && !lote.traduzido[0]);
  strcpy(lote.cues[0].texto, "Oi");
  lote.traduzido[0] = 1;

  doc = legenda_documento_criar(duas, &info);
  assert(!ialegtrad_mesclar(&lote, 6, doc));
  assert(ialegtrad_mesclar(&lote, 7, doc));
  legenda_documento_liberar(doc);
  assert(lote.n == 2 && !lote.traduzido[0] && lote.traduzido[1] == 1);
  assert(!strcmp(lote.cues[0].texto, "Hello") && !strcmp(lote.cues[1].texto, "Oi"));
  assert(lote.cues[1].inicio == 3 && lote.cues[1].fim == 4);
  strcpy(lote.cues[0].texto, "Ola");
  lote.traduzido[0] = 2;
  assert(ialegtrad_mesclar(&lote, 7, lote.original));

  LegendaDocumentoInfo outras[] = {info, info, info, info};
  outras[0].sessao++;
  strcpy(outras[1].identidade, "a2");
  strcpy(outras[2].idioma, "es");
  strcpy(outras[3].origem, "outro");
  for (size_t i = 0; i < sizeof outras / sizeof outras[0]; i++) {
    doc = legenda_documento_criar(duas, &outras[i]);
    assert(doc && !ialegtrad_mesclar(&lote, 7, doc));
    legenda_documento_liberar(doc);
  }
  doc = legenda_documento_criar(alterada, &info);
  assert(doc && !ialegtrad_mesclar(&lote, 7, doc));
  legenda_documento_liberar(doc);
  doc = legenda_documento_criar(primeira, &info);
  assert(doc && !ialegtrad_mesclar(&lote, 7, doc));
  legenda_documento_liberar(doc);
  assert(lote.n == 2 && lote.traduzido[0] == 2 && lote.traduzido[1] == 1);
  assert(!strcmp(lote.cues[0].texto, "Ola") && !strcmp(lote.cues[1].texto, "Oi"));
  ialegtrad_liberar_lote(&lote);
  puts("PASS: mescla cumulativa por fala e rejeicao de captura obsoleta ou de outra base");
}

// Episodio inteiro: o passado entra no lote do MAIS PERTO para o mais longe —
// voltar no tempo e sempre para perto; com mais passado que lugares, o corte
// fica no longe e nao no perto.
static void passadoPertoPrimeiro(void) {
  static LegendaCue cues[100];
  static unsigned short traduzido[100];
  IaLegTradLote lote = {0};
  IaLegFala falas[IALEG_MAX_FALAS];
  int indices[IALEG_MAX_FALAS];
  memset(cues, 0, sizeof cues);
  memset(traduzido, 0, sizeof traduzido);
  for (int i = 0; i < 100; i++) {
    cues[i].inicio = 30.0 * i;
    cues[i].fim = 30.0 * i + 20.0;
    snprintf(cues[i].texto, sizeof cues[i].texto, "fala %d", i);
    if (cues[i].fim >= 1800.0 - 8.0) traduzido[i] = 1;   // o futuro ja coberto
  }
  lote.cues = cues; lote.traduzido = traduzido; lote.n = 100;
  ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_EPISODIO);
  int nf = ialegtrad_planejar(&lote, 1800.0, falas, indices);
  // 60 falas no passado (0..59), 48 lugares: a escolha e 59, 58, ..., 12 —
  // mas o envio ao worker vai cronologico, 12..59, para o modelo ler o
  // dialogo na ordem certa.
  assert(nf == 48);
  for (int k = 0; k < nf; k++) assert(indices[k] == 12 + k);
  ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_POSICAO);
  printf("PASS: episodio inteiro cobre o passado do mais perto para o mais longe\n");
}

static void provarCache(void) {
  zerar();
  pastaTeste = getenv("PASTA_TRAD");
  assert(pastaTeste);
  chaveModo = 1;
  ialegenda_definir_consentimento(1);
  ialegtrad_alimentar(srt, "eng", 200);
  reproduzir(157, 158, 0.5);
  assert(traduzidoN == 5 && chamadas == 1);
  zerar();
  episodioTeste++;
  ialegtrad_alimentar(srt, "eng", 200);
  assert(!traduzidoN);
  episodioTeste--;
  perfilTeste++;
  ialegtrad_alimentar(srt, "eng", 200);
  assert(!traduzidoN);
  perfilTeste--;
  ialegtrad_alimentar(srt, "en-US", 200);
  assert(!traduzidoN);
  chaveModo = 0;
  ialegtrad_alimentar(srt, "eng", 200);
  assert(!traduzidoN);
  chaveModo = 1;
  char *fala = strstr(srt, "Hello");
  *fala = 'Y';
  ialegtrad_alimentar(srt, "eng", 200);
  assert(!traduzidoN);
  *fala = 'H';
  ialegtrad_alimentar(srt, "eng", 200);
  assert(traduzidoN == 5 && ialegtrad_cobre(151));
  assert(!strcmp(ativo.cues[15].texto, "PT:Hello world cue 15"));
  ialegtrad_quadro(157);
  assert(!pendN && !chamadas);
  ialegtrad_quadro(0);
  assert(pendN == 15);
  reproduzir(0, 1, 0.5);
  assert(traduzidoN == 20 && chamadas == 1);
  zerar();
  ialegtrad_alimentar(srt, "eng", 200);
  ialegtrad_quadro(0);
  assert(!pendN && !chamadas && traduzidoN == 20 && ialegtrad_cobre(1));
  zerar();
  // Envelhece a primeira entrada para tornar a expulsao deterministica.
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/ialeg-00.bin", pastaTeste);
  struct stat st;
  assert(!stat(caminho, &st) && st.st_size > 1);
  assert(!truncate(caminho, st.st_size - 1));
  ialegtrad_alimentar(srt, "eng", 200);
  assert(traduzidoN == 19 && !ativo.traduzido[14]);
  zerar();
  struct utimbuf antigo = {1, 1};
  assert(!utime(caminho, &antigo));
  for (episodioTeste = 2; episodioTeste <= 13; episodioTeste++) {
    ialegtrad_alimentar(srt, "eng", 200);
    ialegtrad_quadro(157);
    unsigned gen;
    assert(esperarTraducao(&gen) == IALEG_PRONTO);
    ialegtrad_quadro(157);
    assert(traduzidoN == 5);
  }
  episodioTeste = 1;
  ialegtrad_alimentar(srt, "eng", 200);
  assert(!traduzidoN);
  episodioTeste = 2;
  ialegtrad_alimentar(srt, "eng", 200);
  assert(traduzidoN == 5);
  zerar();
  episodioTeste = 42;
  ialegtrad_alimentar(srt, "eng", 200);
  ialegtrad_quadro(157);
  ialegtrad_cache_esquecer();
  unsigned gen;
  assert(esperarTraducao(&gen) == IALEG_PRONTO);
  ialegtrad_quadro(157);
  for (int i = 0; i < 12; i++) {
    snprintf(caminho, sizeof caminho, "%s/ialeg-%02d.bin", pastaTeste, i);
    assert(access(caminho, F_OK) == -1);
  }
  zerar();
  puts("PASS: lote em voo nao recria o cache apagado");
  puts("PASS: limite do cache expulsa a faixa mais antiga");
  puts("PASS: cache parcial, isolamento e reabertura completa sem rede");
}

int main(void) {
  planejarLotes();
  passadoPertoPrimeiro();
  mesclarLotes();
  selecionarBase();
  montarSrt();
  capturarEmbutida();
  ialegenda_definir_poster(posterFalso);
  ialegenda_definir_chavegemini(chaveFalsa);
  ialegenda_definir_url("https://worker.teste.invalid");
  ialegenda_definir_sem_auth(1);
  ialegenda_definir_ativo(1);

  // ---- sem consentimento: nada alimenta, nada sai -------------------------
  zerar();
  ialegenda_definir_consentimento(0);
  ialegtrad_alimentar(srt, "eng", 200.0);
  reproduzir(0, 2, 0.5);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 0 && chamadas == 0);
    printf("PASS: sem consentimento o driver nem alimenta\n");
  }

  // ---- com consentimento: janelas a frente traduzem progressivamente ------
  zerar();
  ialegenda_definir_consentimento(1);
  ialegtrad_alimentar(srt, "eng", 200.0);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 20);
  }
  reproduzir(0, 1.5, 0.3);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.pedidos >= 1);
    assert(st.cuesTraduzidos > 0);
    printf("PASS: primeira janela traduzida com reproducao andando\n");
  }
  // segue o video: cobertura cresce acompanhando a posicao
  reproduzir(2, 60, 1.0);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTraduzidos >= 10);
    printf("PASS: cobertura acompanha a posicao (%d/20 cues)\n", st.cuesTraduzidos);
  }

  // ---- salto: cancela em voo e rearma no trecho novo ----------------------
  zerar();
  ialegenda_definir_consentimento(1);
  segurar = 1;
  ialegtrad_alimentar(srt, "eng", 200.0);
  ialegtrad_quadro(0);
  usleep(30000);           // pedido em voo
  ialegtrad_invalidar();   // SALTOU para 150s
  reproduzir(150, 154, 0.5);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    // os cues do trecho 150s+ sao os traduzidos, nao os do comeco
    assert(st.cuesTraduzidos > 0);
    assert(ativo.traduzido[15] || ativo.traduzido[16] || ativo.traduzido[17]);
    printf("PASS: salto rearma a janela no trecho novo\n");
  }

  // O trecho inedito so aparece na original. A segunda conserva tempos.
  {
    int cobertos = 0;
    LegendaCue *doc = copiarTraduzidas(&cobertos);
    assert(doc != NULL && cobertos > 0 && cobertos == traduzidoN);
    assert(!ativo.traduzido[0]);
    for (int i = 0; i < cobertos; i++) {
      assert(doc[i].inicio >= 140 && doc[i].fim == doc[i].inicio + 8);
      assert(strstr(doc[i].texto, "PT:Hello world") == doc[i].texto);
    }
    free(doc);
    printf("PASS: somente falas traduzidas, tempos originais preservados\n");
  }

  // ---- troca de episodio: encerrar limpa tudo ------------------------------
  ialegtrad_encerrar();
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 0 && st.cuesTraduzidos == 0);
    printf("PASS: encerrar limpa estado\n");
  }

  // ---- legenda nao-ingles nao alimenta -------------------------------------
  zerar();
  ialegenda_definir_consentimento(1);
  ialegtrad_alimentar(srt, "por", 200.0);
  reproduzir(0, 1, 0.5);
  {
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 0 && chamadas == 0);
    printf("PASS: piloto so aceita ingles\n");
  }

  // ---- progresso: o denominador so conta fala traduzivel -------------------
  zerar();
  ialegenda_definir_consentimento(1);
  {
    char parcial[4000];
    size_t o = 0;
    // 2 cues muito antes do ponto de entrada (nunca entram na janela)
    o += (size_t)snprintf(parcial + o, sizeof parcial - o,
        "1\n00:00:10,000 --> 00:00:18,000\nHello world early A\n\n"
        "2\n00:00:20,000 --> 00:00:28,000\nHello world early B\n\n");
    // 3 validos a partir de 500 s
    for (int i = 0; i < 3; i++) {
      int ini = 500 + i * 10, fim = ini + 8;
      o += (size_t)snprintf(parcial + o, sizeof parcial - o,
          "%d\n00:%02d:%02d,000 --> 00:%02d:%02d,000\nHello world mid %d\n\n",
          i + 3, ini / 60, ini % 60, fim / 60, fim % 60, i);
    }
    // 1 invalido (endereco) dentro do trecho
    o += (size_t)snprintf(parcial + o, sizeof parcial - o,
        "6\n00:09:10,000 --> 00:09:18,000\nvisite http://example.com agora\n\n");
    ialegtrad_alimentar(parcial, "eng", 600.0);
    reproduzir(500, 556, 1.0);
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTotal == 3);
    assert(st.cuesTraduzidos == 3);
    printf("PASS: denominador do progresso alcanca 100%% (%d/%d)\n",
           st.cuesTraduzidos, st.cuesTotal);
    ialegtrad_encerrar();
  }

  // ---- salto para a frente: o trecho pulado sai do denominador -------------
  zerar();
  ialegenda_definir_consentimento(1);
  {
    // Video de 20 min: a janela inicial nao cobre o meio, e o trecho pulado
    // (200-880 s) nunca recebe traducao.
    static char longo[24000];
    size_t o = 0;
    for (int i = 0; i < 100; i++)
      o += (size_t)snprintf(longo + o, sizeof longo - o,
          "%d\n00:%02d:%02d,000 --> 00:%02d:%02d,000\nHello world cue %d\n\n",
          i + 1, (i * 12) / 60, (i * 12) % 60, (i * 12 + 8) / 60, (i * 12 + 8) % 60, i);
    ialegtrad_alimentar(longo, "eng", 1200.0);
    reproduzir(0, 30, 2.0);
    ialegtrad_invalidar();      // salto para 900s
    reproduzir(900, 1100, 2.0);
    IaLegTradStats st; ialegtrad_stats(&st);
    assert(st.cuesTraduzidos == st.cuesTotal && st.cuesTotal > 0);
    printf("PASS: salto a frente fecha 100%% (%d/%d)\n", st.cuesTraduzidos, st.cuesTotal);
    ialegtrad_encerrar();
  }

  // ---- episodio inteiro: o passado em traducao fica no denominador --------
  zerar();
  ialegenda_definir_consentimento(1);
  {
    ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_EPISODIO);
    static char longo2[24000];
    size_t o = 0;
    for (int i = 0; i < 100; i++)
      o += (size_t)snprintf(longo2 + o, sizeof longo2 - o,
          "%d\n00:%02d:%02d,000 --> 00:%02d:%02d,000\nHello world cue %d\n\n",
          i + 1, (i * 12) / 60, (i * 12) % 60, (i * 12 + 8) / 60, (i * 12 + 8) % 60, i);
    ialegtrad_alimentar(longo2, "eng", 1200.0);
    segurar = 1;                // resposta lenta: nada traduz antes da leitura
    ialegtrad_quadro(900);      // reprodutora abre aos 15 min de 20
    IaLegTradStats st; ialegtrad_stats(&st);
    // No episodio inteiro o passado segue em traducao: as 100 falas validas
    // continuam no denominador mesmo atras da posicao, e o progresso nao
    // fecha 100% com as centenas de falas anteriores ainda sem traducao.
    assert(st.cuesTotal == 100);
    assert(st.cuesTraduzidos < st.cuesTotal);
    printf("PASS: episodio inteiro mantem o passado no denominador (%d/%d)\n",
           st.cuesTraduzidos, st.cuesTotal);
    ialegtrad_definir_fluxo(IALEGTRAD_FLUXO_POSICAO);
    ialegtrad_encerrar();
  }

  // ---- fala traduzida longa fica no denominador (invariante do clamp) ------
  zerar();
  ialegenda_definir_consentimento(1);
  {
    // Original valida de 498 bytes: a traducao "PT:"+texto passa de 500 e
    // falha iaTexto. Sem contar a traduzida primeiro, ela saia do denominador
    // com o numerador contando-a — traduzidas > total, escondido pelo clamp.
    static char longas[8000];
    size_t o = 0;
    char falaLonga[499];
    memset(falaLonga, 'a', 498); falaLonga[498] = 0;
    o += (size_t)snprintf(longas + o, sizeof longas - o,
        "1\n00:00:10,000 --> 00:00:18,000\n%s\n\n", falaLonga);
    for (int i = 1; i < 6; i++) {
      int ini = 10 + i * 10, fim = ini + 8;
      o += (size_t)snprintf(longas + o, sizeof longas - o,
          "%d\n00:%02d:%02d,000 --> 00:%02d:%02d,000\nHello world cue %d\n\n",
          i + 1, ini / 60, ini % 60, fim / 60, fim % 60, i);
    }
    ialegtrad_alimentar(longas, "eng", 200.0);
    reproduzir(0, 60, 1.0);
    IaLegTradStats st; ialegtrad_stats(&st);
    // A invariante que o clamp esconde: numerador nunca passa do denominador.
    // Compara o contador SEM clamp — o clampado nunca falha, stats() o aplica
    // antes de devolver; se a conta furar (bruto > total) este assert pega.
    assert(st.cuesTraduzidosBruto <= st.cuesTotal);
    assert(st.cuesTraduzidos <= st.cuesTotal);
    assert(st.cuesTotal == 6);
    printf("PASS: fala traduzida longa fica no denominador (%d/%d)\n",
           st.cuesTraduzidos, st.cuesTotal);
    ialegtrad_encerrar();
  }

  // ---- seek: o denominador nao relarga no transient do invalidar -----------
  zerar();
  ialegenda_definir_consentimento(1);
  {
    static char longo3[24000];
    size_t o = 0;
    for (int i = 0; i < 100; i++)
      o += (size_t)snprintf(longo3 + o, sizeof longo3 - o,
          "%d\n00:%02d:%02d,000 --> 00:%02d:%02d,000\nHello world cue %d\n\n",
          i + 1, (i * 12) / 60, (i * 12) % 60, (i * 12 + 8) / 60, (i * 12 + 8) % 60, i);
    ialegtrad_alimentar(longo3, "eng", 1200.0);
    segurar = 1;                // sem traducao: o denominador e so posicional
    reproduzir(900, 910, 2.0);
    IaLegTradStats antes; ialegtrad_stats(&antes);
    assert(antes.cuesTotal > 0 && antes.cuesTotal < 100);
    ialegtrad_invalidar();      // SEEK: ate o primeiro quadro o ponto velho vale
    IaLegTradStats depois; ialegtrad_stats(&depois);
    assert(depois.cuesTotal == antes.cuesTotal);
    printf("PASS: seek nao relarga o denominador (%d -> %d)\n",
           antes.cuesTotal, depois.cuesTotal);
    segurar = 0;
    ialegtrad_encerrar();
  }

  provarByok();
  provarCache();

  printf("ialegtrad: ok\n");
  return 0;
}
