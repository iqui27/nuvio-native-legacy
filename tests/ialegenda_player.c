// Integracao da traducao da 2.1. Usa o carregamento externo, o leitor da
// URL do app, o Farol, o cliente IA e ambas as faixas reais. Somente os
// dados, a identidade, o vinculo e o fio HTTP sao simulados.
#include "catalogo.h"
#include "farolconsent.h"
#include "ialegenda.h"
#include "ialegtrad.h"
#include "ialegtrad_base.h"
#include "legenda2.h"
#include "rede.h"
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define ESPERAR(cond) do { int teto = 3000; \
  while (!(cond) && --teto) { usleep(1000); } assert(teto); } while (0)

static atomic_int perfil = 1, identidade = 1, bloqueio, recomendar = 1, ligado = 1;
static atomic_int capacidades = REDE_CAP_CORPO, pedidos, downloads, entregue;
static atomic_int aguardar, emVoo, cancelados, falhar, semVinculo, segurarAuth, autenticando;
static char dados[9][128];
static FILE *captura;
static atomic_int conta, falhaDeAdocao;
static atomic_int tk, geracaoTk, rotacaoTk, legadoTk, forcarNuvio, perfilAoLer;
static atomic_int falharSerie;
static int falhaDeCopia, usosDoMapa;
static double posOriginal = NAN;
static int episodioCache;
const char *dados_dir(void) { return episodioCache ? getenv("PASTA_TRAD") : ""; }
int player_indice(void) { return 0; }
void player_episodio_atual(int *t, int *e) { *t = 1; *e = episodioCache; }
const CatItem *cat_item(int i) {
  static const CatItem item = {.imdb = "tt123"};
  return &item;
}

const char *sessao_usuario(void) { return conta ? "segunda-conta" : "conta-de-ensaio"; }
unsigned long long trakt_credencial_geracao(void) { return geracaoTk; }
int trakt_nota_vinculo(int p, char *out) {
  int atual = tk;
  if (!atual || legadoTk || p != perfil) return 0;
  memset(out, atual == 1 ? 'a' : 'b', 64); out[64] = 0;
  return 1;
}
int trakt_conta_assinatura(char out[65]) {
  if (!tk) return 0;
  memset(out, rotacaoTk ? '2' : '1', 64); out[64] = 0;
  return 1;
}
int falharCopiaTraduzida(void) { return falhaDeCopia; }
int falharAdocaoTraduzida(void) { return falhaDeAdocao; }
double player_posicao_legenda_efetiva(void) {
  IaLegTradStats st;
  ialegtrad_stats(&st); // a consulta ao player precisa estar fora da trava
  return posOriginal;
}
static double mapaManual(double pos) { usosDoMapa++; return pos + 1.0; }

int perfis_ativo(void) { return perfil; }
uint64_t perfis_identidade_geracao(void) { return identidade; }
int perfil_infantil(int p) { return p == 3; }
int perfil_infantil_ativo(void) { return perfil == 3; }
int perfil_ajustes_travados(int p) { (void)p; return bloqueio; }
int farolsinal_recomendar(void) { return recomendar; }
int recomenda_ativo(void) { return ligado; }
unsigned rede_pedido_capacidades(void) { return capacidades; }
const char *i18n(const char *s) { return s; }

static int arquivoSerie(const char *nome, char *caminho, size_t tam) {
  if (strncmp(nome, "ialeg-serie-", 12)) return 0;
  assert(!strchr(nome, '/') && getenv("NUVIO_DADOS"));
  assert(snprintf(caminho, tam, "%s/%s", getenv("NUVIO_DADOS"), nome) < (int)tam);
  return 1;
}

static int indice(const char *nome) {
  int p;
  assert(sscanf(nome, "farol-consent-p%d.txt", &p) == 1 && p > 0 && p <= 8);
  return p;
}
char *dados_ler(const char *nome) {
  char caminho[1024], valor[128];
  if (arquivoSerie(nome, caminho, sizeof caminho)) {
    FILE *f = fopen(caminho, "r");
    if (!f) return NULL;
    char *linha = fgets(valor, sizeof valor, f);
    fclose(f);
    return linha ? strdup(linha) : NULL;
  }
  if (!strcmp(nome, "nuvio-backend.txt")) return strdup("https://ensaio.invalid///");
  if (!strcmp(nome, "gemini.txt")) return NULL;   // sem BYOK neste ensaio: caminho do worker
  int mudar = atomic_exchange(&perfilAoLer, 0);
  if (mudar) perfil = mudar;
  const char *d = dados[indice(nome)];
  return *d ? strdup(d) : NULL;
}
int dados_gravar(const char *nome, const char *valor) {
  char caminho[1024];
  if (arquivoSerie(nome, caminho, sizeof caminho)) {
    if (falharSerie) return 0;
    FILE *f = fopen(caminho, "w");
    assert(f && fputs(valor, f) >= 0);
    return fclose(f) == 0;
  }
  assert(!strncmp(valor, "FC_CONSENT ", 11));
  snprintf(dados[indice(nome)], sizeof dados[0], "%s", valor);
  return 1;
}
int dados_apagar(const char *nome) {
  char caminho[1024];
  if (arquivoSerie(nome, caminho, sizeof caminho)) return remove(caminho) == 0;
  if (!strncmp(nome, "ialeg-", 6)) {
    assert(snprintf(caminho, sizeof caminho, "%s/%s", getenv("NUVIO_DADOS"), nome) < (int)sizeof caminho);
    remove(caminho);
    return 1;
  }
  dados[indice(nome)][0] = 0;
  return 1;
}

int recomenda_cabecalhos(const char **cab, char *aut, size_t na, char *via, size_t nv,
                         char *perfilCab, size_t np) {
  autenticando++;
  ESPERAR(!segurarAuth);
  autenticando--;
  if (semVinculo) return 0;
  snprintf(aut, na, "Authorization: ensaio");
  snprintf(via, nv, "X-Nuvio-Auth: %s", tk && !forcarNuvio ? "trakt" : "nuvio");
  snprintf(perfilCab, np, "X-Nuvio-Perfil: %d", (int)perfil);
  cab[0] = aut; cab[1] = via; cab[2] = perfilCab; cab[3] = NULL;
  return 1;
}

static void capturar(const char *const *cab, const char *corpo) {
  assert(!strcmp(cab[0], "Content-Type: application/json"));
  assert(!strcmp(cab[1], "Authorization: ensaio"));
  assert(!strcmp(cab[2], tk ? "X-Nuvio-Auth: trakt" : "X-Nuvio-Auth: nuvio") && cab[3] && !cab[4]);
  assert(!strstr(corpo, "perfil") && !strstr(corpo, "posicao") && !strstr(corpo, "-->"));
  assert(!strstr(corpo, "www.") && !strstr(corpo, "://") && !strstr(corpo, "@"));
  assert(!strstr(corpo, "privado") && !strstr(corpo, "ensaio.invalid"));
  fprintf(captura, "%s\n", corpo);
}

char *rede_postar_st(const char *url, int prazo, const char *const *cab, const char *corpo, int *http) {
  assert(!strcmp(url, "https://ensaio.invalid/v1/ia/legenda") && prazo > 0);
  capturar(cab, corpo);
  *http = 200;
  return strdup("{\"ordem\":[\"l1\",\"l0\"]}");
}

int rede_pedir(const RedePedido *p, RedeResposta *r) {
  assert(!strcmp(p->url, "https://ensaio.invalid/v1/ia/traduzir"));
  assert(!strcmp(p->metodo, "POST") && !p->seguir && p->parar && p->parar_usuario);
  assert(p->prazo_ms && p->max_bytes && p->n_corpo == strlen(p->corpo));
  capturar(p->cabecalhos, p->corpo);
  pedidos++;
  emVoo++;
  ESPERAR(!aguardar || p->parar(p->parar_usuario));
  if (p->parar(p->parar_usuario)) {
    cancelados++;
    r->erro = REDE_CANCELADO;
    emVoo--;
    return 0;
  }
  r->status = falhar == 1 || falhar >= 5 ? 503 : falhar >= 3 ? 429 : 200;
  r->retry_after_s = falhar == 4 ? 60 : 0;
  char buf[4096] = "{\"falas\":{";
  size_t n = strlen(buf);
  int nf = 0;
  for (const char *t = p->corpo; (t = strstr(t, "\"id\":\"t")); t++) {
    int i;
    assert(sscanf(t, "\"id\":\"t%d\"", &i) == 1);
    n += (size_t)snprintf(buf + n, sizeof buf - n, "%s\"t%d\":\"Fala %d\"", nf ? "," : "", i, i);
    assert(n < sizeof buf - 32);
    nf++;
  }
  assert(nf > 0 && nf <= 48);
  strcat(buf, "},\"conjunto\":\"tv-srt-v1\"}");
  const char *erros[] = {"{\"erro\":\"traducao desligada\"}", "{\"erro\":\"ia desligada\"}",
                         "{\"erro\":\"ia sem configuracao\"}"};
  r->corpo = strdup(falhar >= 5 ? erros[falhar - 5] :
                    falhar == 2 ? "{\"falas\":{\"t0\":\"incompleta\"}}" : buf);
  r->n_corpo = strlen(r->corpo);
  emVoo--;
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); free(r->cabecalhos); }

char *rede_baixar_bin(const char *url, int prazo, long *n) {
  (void)prazo;
  downloads++;
  const char *srt =
    "1\n00:00:00,000 --> 00:00:09,999\n<i>Look north.</i>\n\n"
    "2\n00:00:10,000 --> 00:00:19,999\nwww.privado.invalid\n\n"
    "3\n00:00:20,000 --> 00:00:29,999\nDo you see that light?\n\n"
    "4\n00:00:30,000 --> 00:00:39,999\nIt goes all the way to the sea.\n\n"
    "5\n00:00:40,000 --> 00:00:49,999\nI could stay here all night.\n\n"
    "6\n00:00:50,000 --> 00:00:59,999\nLet's watch it again.\n\n"
    "7\n00:30:00,000 --> 00:30:09,999\nAt the end.\n\n";
  if (strstr(url, "vtt")) srt = "WEBVTT\n\n00:00:00.000 --> 00:00:08.000\nYes.\n\n";
  if (strstr(url, "links")) srt = "1\n00:00:00,000 --> 00:00:05,000\nWWW.privado.invalid\n\n";
  if (strstr(url, "longa") || strstr(url, "filme")) {
    int filme = strstr(url, "filme") != NULL, linhas = filme ? 1440 : 1602;
    char *doc = malloc((size_t)linhas * 96);
    assert(doc);
    *n = 0;
    for (int i = 0; i < linhas; i++) {
      int a = i * (filme ? 5 : 1), b = a + (filme ? 2 : 0);
      *n += snprintf(doc + *n, 96, "%d\n%02d:%02d:%02d,000 --> %02d:%02d:%02d,900\nLine %d\n\n",
                     i + 1, a / 3600, a / 60 % 60, a % 60, b / 3600, b / 60 % 60, b % 60, i);
    }
    return doc;
  }
  if (strstr(url, "ass")) srt = "[Script Info]\nScriptType: v4.00+\n[Events]\n"
    "Dialogue: 0,0:00:01.00,0:00:02.00,Default,,0,0,0,,No.\n";
  *n = (long)strlen(srt);
  return strdup(srt);
}

static int manual(const char *url, long teto, unsigned prazo, int (*parar)(void *), void *ctx,
                  char **texto, long *n) {
  assert(!strcmp(url, "local://manual") && !parar(ctx) && prazo);
  *texto = strdup("1\n00:00:00,000 --> 00:00:59,999\nFaixa manual\n\n");
  *n = (long)strlen(*texto);
  assert(*n <= teto);
  return 0;
}

static void pronta(const char *corpo, unsigned g, int vigente, void *u) {
  (void)u;
  assert(corpo && vigente);
  entregue = (int)g;
}
static void carregar(const char *url, const char *idioma) {
  unsigned g = legenda_carregar_idioma(url, idioma, pronta, NULL);
  assert(g);
  ESPERAR(entregue == (int)g);
}
static int leu(double pos, const char *esperado) {
  LegendaCue c;
  ialegtrad_quadro(pos);
  return legenda2_cues(pos, &c, 1) == 1 && !strcmp(c.texto, esperado);
}
static void limpa(void) {
  IaLegTradStats st;
  ialegtrad_stats(&st);
  assert(!st.cuesTotal && !st.cuesTraduzidos && !legenda2_traduzida());
  assert(ialegenda_traducao_estado(NULL) == IALEG_DESOCUPADO);
}
static void ativar(void) {
  assert(ialegtrad_permitir(1));
  assert(ialegtrad_disponibilidade() == IALEGTRAD_ATIVA);
  ESPERAR(leu(2, "Fala 0"));
  assert(legenda2_traduzida());
}
static void iniciarLento(void) {
  aguardar = 1;
  assert(ialegtrad_permitir(1));
  ialegtrad_quadro(2);
  ESPERAR(emVoo);
}
static void cancelou(int antes) {
  ESPERAR(!emVoo);
  assert(cancelados == antes + 1);
  aguardar = 0;
  limpa();
}
static void fracassou(void) {
  ialegtrad_quadro(2);
  ESPERAR((ialegtrad_quadro(2), ialegtrad_disponibilidade() == IALEGTRAD_FALHA));
  limpa();
  int antes = pedidos;
  for (int i = 0; i < 50; i++) ialegtrad_quadro(i);
  assert(antes == pedidos && ialegenda_consentimento());
}

static void conferirRelogio(void) {
  LegendaCue a, b;
  const double tempos[] = {18, 31, 30.5 * .96};
  const int ajustes[] = {2500, -2500, 0};
  for (int i = 0; i < 3; i++) {
    double efetiva = tempos[i] + ajustes[i] / 1000.;
    assert(legenda_cues(tempos[i], ajustes[i], &a, 1) == 1);
    assert(legenda2_cues(efetiva, &b, 1) == 1 && !strcmp(b.texto, "Fala 2"));
    assert(a.inicio == b.inicio && a.fim == b.fim);
  }
  assert(!legenda2_documento_manual() && !usosDoMapa && !legenda2_offset_total());
}

static void filmeInteiro(void) {
  LegendaCue c;
  IaLegTradStats st;
  carregar("local://filme.srt", "en");
  int antes = pedidos;
  ativar();
  for (int i = 0; i < 1440; i += 48) {
    char esperado[32];
    snprintf(esperado, sizeof esperado, "Fala %d", i + 47);
    ESPERAR((ialegtrad_quadro(i * 5 + 1), legenda2_cues((i + 47) * 5 + 1, &c, 1) &&
              !strcmp(c.texto, esperado)));
    for (int j = 0; j < 48; j++) {
      double pos = (i + j) * 5 + 1;
      ialegtrad_quadro(pos);
      assert(legenda2_cues(pos, &c, 1) && ialegtrad_cobre(pos));
    }
  }
  ialegtrad_stats(&st);
  assert(st.cuesTotal == 1440 && st.cuesTraduzidos == 1440 && pedidos - antes == 30);
  assert(ialegtrad_cobre(4) && ialegtrad_cobre(478) && !ialegtrad_cobre(7200));
  puts("PASS: 2h, 1440 falas em 30 POSTs, indicador estavel durante pausas");
}

static void conferirRetomada(void) {
  LegendaCue c;
  carregar("local://filme.srt", "en");
  ativar();
  int antes = pedidos;
  falhar = 1;
  posOriginal = 201;
  ESPERAR((ialegtrad_quadro(5), ialegtrad_disponibilidade() == IALEGTRAD_FALHA));
  posOriginal = NAN;
  assert(pedidos == antes + 1 && leu(201, "Fala 40") && ialegtrad_cobre(201));
  assert(!legenda2_cues(241, &c, 1) && !ialegtrad_cobre(241));
  assert(legenda_cues(241, 0, &c, 1) && !strcmp(c.texto, "Line 48"));
  for (int i = 0; i < 100; i++) ialegtrad_quadro(201);
  assert(pedidos == antes + 1);
  falhar = 0;
  assert(ialegtrad_permitir(1));
  ESPERAR(leu(201, "Fala 40") && legenda2_cues(241, &c, 1));
  assert(!strcmp(c.texto, "Fala 48") && pedidos == antes + 2);
  falhar = 3;
  ESPERAR((ialegtrad_quadro(441), ialegtrad_disponibilidade() == IALEGTRAD_COTA));
  assert(leu(441, "Fala 88") && !legenda2_cues(481, &c, 1));
  assert(!ialegtrad_cobre(481) && !ialegenda_traducao_em_intervalo());
  assert(ialegenda_traducao_espera_s() == 0);
  falhar = 0;
  assert(ialegtrad_permitir(1));
  ESPERAR(leu(441, "Fala 88") && legenda2_cues(481, &c, 1));
  assert(!strcmp(c.texto, "Fala 96") && pedidos == antes + 4);
  puts("PASS: antecipacao no tempo efetivo, falha e 429 conservam as traducoes prontas");

  falhaDeCopia = 1;
  ESPERAR((ialegtrad_quadro(681), ialegtrad_disponibilidade() == IALEGTRAD_FALHA));
  assert(leu(681, "Fala 136") && !legenda2_cues(721, &c, 1) && !ialegtrad_cobre(721));
  assert(pedidos == antes + 5 && !ialegtrad_permitir(1));
  falhaDeCopia = 0;
  assert(ialegtrad_permitir(1));
  ESPERAR(leu(721, "Fala 144"));
  assert(ialegtrad_cobre(721) && pedidos == antes + 5);
  puts("PASS: falha de alocacao na publicacao, repetir publica localmente sem novo POST");

  falhaDeAdocao = 1;
  ESPERAR((ialegtrad_quadro(921), ialegtrad_disponibilidade() == IALEGTRAD_FALHA));
  assert(leu(921, "Fala 184") && !legenda2_cues(961, &c, 1) && !ialegtrad_cobre(961));
  assert(pedidos == antes + 6);
  falhaDeAdocao = 0;
  assert(ialegtrad_permitir(1));
  ESPERAR(leu(961, "Fala 192"));
  assert(ialegtrad_cobre(961) && pedidos == antes + 6);
  puts("PASS: falha de adocao no fio de publicacao mantem o documento e evita reenvio");

  falhar = 4;
  time_t inicio = time(NULL);
  ESPERAR((ialegtrad_quadro(1161), ialegtrad_disponibilidade() == IALEGTRAD_COTA));
  assert(ialegenda_traducao_em_intervalo() && !ialegtrad_permitir(1));
  int espera = ialegenda_traducao_espera_s();
  assert(espera > 0 && espera <= 60 && espera >= 60 - difftime(time(NULL), inicio));
  perfil = 2;
  assert(ialegenda_traducao_espera_s() == 0);
  perfil = 1;
  assert(ialegenda_traducao_espera_s() > 0);
  assert(pedidos == antes + 7 && leu(1161, "Fala 232"));
  falhar = 0;
  identidade++;
  ialegtrad_quadro(1161);
  assert(!ialegenda_traducao_em_intervalo());
  assert(ialegenda_traducao_espera_s() == 0);
  limpa();
  puts("PASS: Retry-After bloqueia repeticao antecipada sem vazar para outra identidade");
}

static void *esquecer(void *arg) {
  farolconsent_esquecer_perfil(*(int *)arg);
  return NULL;
}
static void conferirConta(void) {
  pthread_t fio;
  int p = 1;
  carregar("local://original.srt", "en");
  ativar();
  assert(farolconsent_definir_perfil(2, FAROL_CONSENT_SIM));
  farolconsent_esquecer_perfil(0);
  farolconsent_esquecer_perfil(9);
  farolconsent_esquecer_perfil(2);
  assert(!dados[2][0] && dados[1][0] && !strstr(dados[1], "conta-de-ensaio"));
  assert(legenda2_traduzida() && ialegenda_consentimento());
  conta = 1;
  assert(farolconsent_estado() == FAROL_CONSENT_NAO_PERGUNTADO);
  limpa();
  assert(!ialegenda_consentimento() && !ialegtrad_permitir(1));
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  assert(!ialegenda_consentimento());
  int antes = cancelados;
  iniciarLento();
  assert(!pthread_create(&fio, NULL, esquecer, &p));
  assert(!pthread_join(fio, NULL));
  cancelou(antes);
  assert(!dados[1][0] && !farolconsent_llm_ativo());
  snprintf(dados[1], sizeof dados[1], "FC_CONSENT 1\nestado=2\n");
  farolconsent_trocar_perfil(1);
  assert(farolconsent_estado() == FAROL_CONSENT_NAO_PERGUNTADO);
  conta = 0;
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  farolconsent_invalidar();
  perfilAoLer = 2;
  assert(!farolconsent_llm_ativo() && perfil == 2);
  farolconsent_trocar_perfil(1);
  assert(!farolconsent_llm_ativo());
  perfil = 1;
  assert(farolconsent_llm_ativo());
  puts("PASS: contas distintas, exclusao em segundo plano e registro antigo sem dono");
}

static void conferirTrakt(void) {
  int id = identidade, antes = cancelados;
  perfil = 2;
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  perfil = 1;
  assert(farolconsent_llm_ativo());
  ativar();
  tk = 1; geracaoTk++;
  assert(!farolconsent_llm_ativo() && !ialegenda_consentimento());
  assert(farolconsent_estado_perfil(2) == FAROL_CONSENT_SO_TV);
  conta = 1;
  assert(farolconsent_estado_perfil(2) == FAROL_CONSENT_NAO_PERGUNTADO);
  conta = 0;
  limpa();
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  iniciarLento();
  rotacaoTk = 1; geracaoTk++; // refresh comprovado, mesma autorizacao
  ialegtrad_quadro(2);
  assert(farolconsent_llm_ativo() && ialegenda_consentimento() && emVoo);
  aguardar = 0;
  ESPERAR(leu(2, "Fala 0"));
  assert(cancelados == antes);
  tk = 2; geracaoTk++;
  assert(!ialegenda_consentimento());
  tk = 1; geracaoTk++;
  assert(!ialegenda_consentimento() && farolconsent_llm_ativo());
  ialegtrad_quadro(2);
  limpa();
  ativar();
  aguardar = 1;
  ialegtrad_quadro(1802);
  ESPERAR(emVoo);
  tk = 2; geracaoTk++; // outro Trakt, mesmo Nuvio, perfil e sessao
  ESPERAR(!emVoo);
  assert(!ialegenda_consentimento() && !farolconsent_llm_ativo());
  cancelou(antes++);
  assert(identidade == id && !ialegtrad_permitir(1));
  assert(farolconsent_definir(FAROL_CONSENT_SIM) && !ialegenda_consentimento());
  int envios = pedidos;
  forcarNuvio = 1;
  assert(ialegtrad_permitir(1));
  fracassou();
  assert(pedidos == envios);
  forcarNuvio = 0;
  segurarAuth = 1;
  assert(ialegtrad_permitir(1));
  ialegtrad_quadro(2);
  ESPERAR(autenticando);
  tk = 1; geracaoTk++;
  segurarAuth = 0;
  ESPERAR(!autenticando);
  ialegtrad_quadro(2);
  assert(!farolconsent_llm_ativo() && pedidos == envios);
  limpa();
  legadoTk = 1;
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  ativar();
  rotacaoTk = 0; geracaoTk++; // legado sem prova: assinatura mudou
  assert(!farolconsent_llm_ativo() && !ialegenda_consentimento());
  limpa();
  tk = 0; geracaoTk++; legadoTk = 0;
  assert(!farolconsent_llm_ativo() && farolconsent_definir(FAROL_CONSENT_SIM));
  perfil = 2;
  assert(farolconsent_llm_ativo());
  assert(farolconsent_definir(FAROL_CONSENT_SO_TV));
  tk = 1; geracaoTk++;
  assert(farolconsent_estado() == FAROL_CONSENT_SO_TV);
  perfil = 1;
  assert(farolconsent_estado_perfil(2) == FAROL_CONSENT_SO_TV);
  tk = 0; geracaoTk++;
  assert(farolconsent_llm_ativo());
  puts("PASS: perfil inativo segue elegivel sem herdar permissao externa de outro Trakt");
  puts("PASS: Trakt A e B, troca em voo e ao autenticar, refresh comprovado e sem prova");
}

static void conferirPrevia(void) {
  carregar("local://filme.srt", "en");
  ativar();
  int antes = pedidos;
  for (int i = 0; i < 80; i++) {
    posOriginal = 240.0 + i * 60.0;
    ialegtrad_quadro(NAN);
    assert(ialegenda_traducao_estado(NULL) == IALEG_DESOCUPADO);
  }
  posOriginal = NAN;
  assert(leu(2, "Fala 0") && pedidos == antes);
  int parou = cancelados;
  aguardar = 1;
  ialegtrad_quadro(201);
  ESPERAR(emVoo);
  posOriginal = 3200;
  for (int i = 0; i < 50; i++) ialegtrad_quadro(NAN);
  posOriginal = NAN;
  assert(emVoo && cancelados == parou && pedidos == antes + 1);
  aguardar = 0; // cancelar a previa conserva a resposta da posicao real
  ESPERAR(leu(241, "Fala 48"));
  aguardar = 1;
  ialegtrad_quadro(441);
  ESPERAR(emVoo);
  ialegtrad_invalidar(); // salto confirmado
  ESPERAR(!emVoo);
  assert(cancelados == parou + 1);
  aguardar = 0;
  ESPERAR(leu(3201, "Fala 640"));
  LegendaCue c;
  assert(legenda2_cues(241, &c, 1) && !strcmp(c.texto, "Fala 48"));
  assert(!legenda2_cues(481, &c, 1) && !ialegtrad_cobre(481));
  assert(pedidos == antes + 3);
  puts("PASS: previa sem pedidos, cancelamento preserva POST, salto confirmado cancela o lote lento");
}

static void conferirDesligada(void) {
  LegendaCue c;
  for (falhar = 5; falhar <= 7; falhar++) {
    carregar("local://original.srt", "en");
    int antes = pedidos;
    assert(ialegtrad_permitir(1));
    ESPERAR((ialegtrad_quadro(2), ialegtrad_disponibilidade() == IALEGTRAD_DESLIGADA));
    assert(!ialegtrad_permitir(1));
    for (int i = 0; i < 100; i++) ialegtrad_quadro(2);
    assert(pedidos == antes + 1 && !legenda2_cues(2, &c, 1));
    assert(legenda_cues(2, 0, &c, 1) && !strcmp(c.texto, "Look north."));
    assert(ialegtrad_permitir(0) && !ialegenda_consentimento());
  }
  falhar = 0;
  puts("PASS: 503 de servico desligado conserva a original e impede novas tentativas");
}

static void conferirEmbutida(const char *codec) {
  episodioCache++;
  VideoFaixa faixa = {.numero = 1, .idioma = "eng"};
  snprintf(faixa.codec, sizeof faixa.codec, "%s", codec);
  // O mkvass publica UTF8 e WebVTT como SubRip. ASS conserva os eventos.
  int ass = !strcmp(codec, "S_TEXT/ASS");
  const char *lote = "1\n00:00:04,000 --> 00:00:06,000\nNorth.\n\n"
                     "2\n00:00:07,000 --> 00:00:09,000\nSouth.\n\n";
  const char *anterior = "0\n00:00:01,000 --> 00:00:03,000\nEast.\n\n";
  const char *cab = "";
  if (ass) {
    cab = "[Script Info]\nScriptType: v4.00+\n[Events]\n"
          "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text\n";
    lote = "Dialogue: 0,0:00:04.00,0:00:06.00,Default,,0,0,0,,North.\n"
           "Dialogue: 0,0:00:07.00,0:00:09.00,Default,,0,0,0,,South.\n";
    anterior = "Dialogue: 0,0:00:01.00,0:00:03.00,Default,,0,0,0,,East.\n";
  }
  char inicial[512], completo[512];
  snprintf(inicial, sizeof inicial, "%s%s", cab, lote);
  snprintf(completo, sizeof completo, "%s%s%s", cab, anterior, lote);
  int antes = pedidos, baixados = downloads;
  legenda_desligar();
  unsigned dono = legenda_geracao();
  ialegtrad_overlay(&faixa);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_SEM_FAIXA);
  unsigned g = legenda_definir_corpo_se(inicial, dono);
  assert(legenda_ass_ativa() == ass);
  assert(g && !legenda_ingles_ativa() && ialegtrad_disponibilidade() == IALEGTRAD_DISPONIVEL);
  ialegtrad_quadro(2);
  assert(pedidos == antes);
  iniciarLento();
  assert(legenda_atualizar_corpo_se(completo, g));
  ialegtrad_quadro(2);
  IaLegTradStats st;
  ialegtrad_stats(&st);
  assert(st.cuesTotal == 2);
  aguardar = 0;
  ESPERAR(leu(2, "Fala 0"));
  assert(leu(5, "Fala 0") && leu(8, "Fala 1"));
  LegendaCue c;
  assert(legenda_cues(5, 0, &c, 1) && !strcmp(c.texto, "North."));
  assert(downloads == baixados && pedidos == antes + 2);
  legenda2_reiniciar();
  legenda_desligar();
  dono = legenda_geracao();
  ialegtrad_overlay(&faixa);
  g = legenda_definir_corpo_se(inicial, dono);
  assert(g && ialegtrad_permitir(1));
  ESPERAR(leu(5, "Fala 0"));
  assert(legenda_atualizar_corpo_se(completo, g));
  ESPERAR(leu(2, "Fala 0"));
  assert(leu(8, "Fala 1") && pedidos == antes + 2);
  legenda2_reiniciar();
  limpa();
  assert(!ialegtrad_permitir(1));
  legenda_desligar();
  ialegtrad_overlay(&faixa);
  legenda_definir_corpo(inicial);
  assert(!ialegtrad_permitir(1));
  VideoFaixa excluidas[] = {
    {.idioma = "eng", .codec = "S_HDMV/PGS"},
    {.idioma = "por", .codec = "S_TEXT/UTF8"},
    {.idioma = "eng", .codec = "S_TEXT/ASS", .letreiro = 1}
  };
  for (int i = 0; i < 3; i++) {
    legenda_desligar();
    ialegtrad_overlay(&excluidas[i]);
    assert(legenda_definir_corpo_se(inicial, legenda_geracao()));
    assert(ialegtrad_disponibilidade() == IALEGTRAD_SEM_FAIXA && !ialegtrad_permitir(1));
  }
  assert(pedidos == antes + 2);
  printf("PASS: %s, lotes entre pedidos, indices deslocados, sessao e dono da selecao\n", codec);
}

int ajustes_traducao_fluxo(void) { return 0; }

static void conferirSerie(void) {
  ialegtrad_serie("series", "tt123:1:2");
  assert(!ialegtrad_serie_ligada());
  bloqueio = 1;
  assert(!ialegtrad_permitir(1) && !ialegtrad_serie_ligada());
  bloqueio = 0;
  assert(ialegtrad_permitir(1));
  ialegtrad_encerrar();
  ialegtrad_serie("movie", "tt123");
  assert(!ialegtrad_serie_ligada());
  ialegtrad_serie("series", "tt1234");
  assert(!ialegtrad_serie_ligada());
  ialegtrad_serie("series", "kitsu:41370:5");
  assert(ialegtrad_permitir(1));
  ialegtrad_encerrar();
  ialegtrad_serie("series", "kitsu:41371:5");
  assert(!ialegtrad_serie_ligada());
  ialegtrad_serie("series", "kitsu:41370");
  assert(ialegtrad_serie_ligada());
  perfil = 2;
  assert(!ialegtrad_serie_ligada());
  ialegtrad_serie("series", "kitsu:41370");
  assert(!ialegtrad_serie_ligada());
  perfil = 1;
  conta = 1;
  ialegtrad_serie("series", "tt123");
  assert(!ialegtrad_serie_ligada());
  conta = 0;
  ialegtrad_serie("series", "tt123:2:1");
  assert(ialegtrad_serie_ligada());
  ialegenda_definir_consentimento(0);
  ialegtrad_quadro(2);
  assert(!ialegenda_consentimento() && ialegtrad_disponibilidade() == IALEGTRAD_DISPONIVEL);
  ialegenda_definir_consentimento(1);
  ialegtrad_serie("series", "tt123:2:2");
  ialegtrad_quadro(NAN);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_DISPONIVEL);
  ialegtrad_quadro(2);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_ATIVA);
  assert(ialegtrad_permitir(0));
  ialegtrad_encerrar();
  ialegtrad_serie("series", "tt123");
  assert(!ialegtrad_serie_ligada());
  ialegtrad_serie("series", "kitsu:41370:6");
  assert(ialegtrad_serie_ligada() && ialegtrad_permitir(0));
  ialegtrad_encerrar();
  assert(!pedidos);

  // A troca de parte encerra a reproducao, mas nao pode apagar o contexto
  // antes de um desligamento manual: sem o arquivo certo, a preferencia volta.
  ialegtrad_serie("series", "tt555:1:1");
  assert(ialegtrad_permitir(1));
  ialegtrad_encerrar();
  assert(ialegtrad_permitir(0));
  ialegtrad_serie("series", "tt555");
  assert(!ialegtrad_serie_ligada());

  // Persistir e a preferencia da PROXIMA abertura. Falha de gravacao nao
  // derruba a traducao ja autorizada nesta reproducao.
  falharSerie = 1;
  ialegtrad_serie("series", "tt777");
  assert(ialegtrad_permitir(1));
  assert(ialegtrad_disponibilidade() == IALEGTRAD_ATIVA);
  falharSerie = 0;
  assert(ialegtrad_permitir(0));
  ialegtrad_encerrar();
  ialegtrad_serie("series", "tt777");
  assert(!ialegtrad_serie_ligada());

  // Id nao-IMDb com tres segmentos pode ser o id inteiro da serie. Nunca
  // reduzir "g5:xtream:100" e "g5:xtream:101" ao mesmo "g5:xtream".
  ialegtrad_serie("series", "g5:xtream:100");
  assert(ialegtrad_permitir(1));
  ialegtrad_encerrar();
  ialegtrad_serie("series", "g5:xtream:101");
  assert(!ialegtrad_serie_ligada());
  ialegtrad_serie("series", "g5:xtream:100");
  assert(ialegtrad_serie_ligada() && ialegtrad_permitir(0));
  ialegtrad_encerrar();

  // Esquecer a conta/perfil apaga as escolhas por serie junto com o cache.
  ialegtrad_serie("series", "tt556");
  assert(ialegtrad_permitir(1));
  ialegtrad_encerrar();
  ialegtrad_serie("series", "tt556");
  assert(ialegtrad_serie_ligada());
  episodioCache = 1; // no ensaio dados_dir so existe quando o cache esta ligado
  ialegtrad_cache_esquecer();
  episodioCache = 0;
  ialegtrad_serie("series", "tt556");
  assert(!ialegtrad_serie_ligada());
  puts("PASS: preferencia por serie, conta e perfil, retomada com consentimento e desligamento");
}

int main(int argc, char **argv) {
  assert(argc == 2 && (captura = fopen(argv[1], "w")));
  legenda2_definir_baixador(manual);
  farolconsent_trocar_perfil(1);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_SEM_FAIXA);
  carregar("local://original.srt", "en-US");
  assert(ialegtrad_disponibilidade() == IALEGTRAD_DISPONIVEL);
  assert(!ialegtrad_permitir(1));
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  for (int i = 0; i < 10; i++) ialegtrad_quadro(i);
  assert(!pedidos && !ialegenda_consentimento());
  limpa();
  ligado = 0;
  assert(ialegtrad_disponibilidade() == IALEGTRAD_INDISPONIVEL && !ialegtrad_permitir(1));
  ligado = 1; recomendar = 0;
  assert(ialegtrad_disponibilidade() == IALEGTRAD_INDISPONIVEL && !ialegtrad_permitir(1));
  recomendar = 1; capacidades = 0;
  assert(ialegtrad_disponibilidade() == IALEGTRAD_INDISPONIVEL && !ialegtrad_permitir(1));
  capacidades = REDE_CAP_CORPO;
  bloqueio = 1;
  assert(ialegtrad_disponibilidade() == IALEGTRAD_BLOQUEADA && !ialegtrad_permitir(1));
  bloqueio = 0;
  assert(!pedidos && downloads == 1);
  puts("PASS: duas permissoes, bloqueios e plataforma sem transporte");

  conferirSerie();
  unsigned original = legenda_ingles_ativa();
  legenda2_definir_offset_manual(20000);
  legenda2_definir_tempo(mapaManual);
  ativar();
  assert(original && original == legenda_ingles_ativa() && downloads == 1);
  LegendaCue a, b;
  assert(!legenda2_cues(12, &b, 1) && leu(22, "Fala 2") && leu(52, "Fala 5"));
  assert(legenda_cues(12, 0, &a, 1) && !strcmp(a.texto, "www.privado.invalid"));
  assert(ialegtrad_cobre(12) && !ialegtrad_cobre(1802));
  conferirRelogio();
  assert(legenda_cues(2, 0, &a, 1) == 1 && !strcmp(a.texto, "Look north."));
  assert(legenda2_cues(2, &b, 1) == 1 && a.inicio == b.inicio && a.fim == b.fim && a.italico == b.italico);
  for (int i = 0; i < 500; i++) ialegtrad_quadro(52);
  assert(pedidos == 1 && !legenda2_cues(1802, &b, 1));
  assert(legenda_cues(1802, 0, &a, 1) && !strcmp(a.texto, "At the end."));
  ialegtrad_invalidar();
  ESPERAR(leu(1802, "Fala 6"));
  assert(pedidos == 2 && ialegtrad_cobre(1802));
  conferirRelogio();
  puts("PASS: tempo da principal com +/-2500 ms, escala e novo lote sem herdar atraso manual");
  puts("PASS: autorizacao apos carregar sem novo download, lacunas, estilo, tempos, pausa e salto");

  assert(farolconsent_definir_perfil(2, FAROL_CONSENT_SIM));
  assert(legenda2_traduzida() && ialegenda_consentimento());
  assert(farolconsent_definir(FAROL_CONSENT_SO_TV));
  limpa();
  assert(!ialegenda_consentimento() && legenda2_estado() == LEG2_NENHUMA);
  assert(farolconsent_definir(FAROL_CONSENT_SIM) && !ialegenda_consentimento());
  int antes = cancelados;
  iniciarLento();
  assert(ialegtrad_permitir(0));
  cancelou(antes++);
  iniciarLento();
  assert(farolconsent_definir(FAROL_CONSENT_SO_TV));
  cancelou(antes++);
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  iniciarLento();
  legenda2_desligar();
  cancelou(antes++);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_DISPONIVEL);
  puts("PASS: revogacao imediata pelo player, Farol ou seletor enquanto a rede espera");

  iniciarLento();
  legenda2_escolher("iatrad-manual", "local://manual", "por", "arquivo");
  cancelou(antes++);
  assert(!ialegtrad_cobre(2) && legenda2_offset_manual() == 20000);
  legenda2_definir_offset_manual(2500);
  legenda2_definir_offset_auto(500);
  ESPERAR(leu(2, "Faixa manual"));
  LegendaDocumento *docManual = legenda2_documento_manual();
  assert(docManual && usosDoMapa && !legenda2_cues(.5, &b, 1));
  legenda_documento_liberar(docManual);
  legenda2_definir_tempo(NULL);
  legenda2_definir_offset_manual(0);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_OCUPADA && !ialegtrad_permitir(1));
  assert(farolconsent_definir(FAROL_CONSENT_SO_TV));
  assert(leu(2, "Faixa manual") && !legenda2_traduzida());
  legenda2_desligar();
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  int envios = pedidos;
  for (int i = 0; i < 100; i++) ialegtrad_quadro(i);
  assert(envios == pedidos && legenda2_estado() == LEG2_NENHUMA);
  puts("PASS: a faixa manual vence mesmo com prefixo igual e a traducao nao reaparece");

  iniciarLento();
  carregar("local://outra.srt", "por");
  cancelou(antes++);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_SEM_FAIXA);
  carregar("local://outra.ass", "eng");
  assert(!ialegtrad_permitir(1));
  carregar("local://curta.vtt", "eng");
  ativar();
  legenda_desligar();
  limpa();
  carregar("local://original.srt", "en");
  iniciarLento();
  legenda2_reiniciar();
  cancelou(antes++);
  puts("PASS: troca de idioma, ASS excluido, VTT curto, desligar a original e nova sessao");

  envios = pedidos;
  carregar("local://links.srt", "en");
  assert(!ialegtrad_permitir(1) && ialegtrad_disponibilidade() == IALEGTRAD_FALHA);
  assert(pedidos == envios);
  carregar("local://longa.srt", "en");
  assert(ialegtrad_permitir(1));
  ESPERAR(leu(1601.5, "Fala 1601"));
  IaLegTradStats st;
  ialegtrad_stats(&st);
  // O denominador novo cobre so o traduzivel (valido e nao passado): no fim
  // da reproducao o que falta traduzir ja passou e sai da conta. O fechamento
  // em 100% com salto para a frente esta coberto em tests/ialegtrad.c.
  assert(st.cuesTotal >= st.cuesTraduzidos && st.cuesTraduzidos > 0);
  assert(st.cuesTotal <= 1602 && st.cuesTraduzidos <= IALEG_MAX_FALAS);
  assert(!legenda2_cues(2.5, &b, 1) && !ialegtrad_cobre(2.5));
  assert(legenda_cues(2.5, 0, &a, 1) && !strcmp(a.texto, "Line 2"));
  farolconsent_invalidar();
  limpa();
  assert(!ialegenda_consentimento());
  carregar("local://original.srt", "en");
  puts("PASS: arquivo sem falas, ultimo trecho depois de 1500 blocos e invalidacao de perfil");

  ativar();
  perfil = 2; identidade++;
  farolconsent_trocar_perfil(2);
  ialegtrad_quadro(2);
  assert(farolconsent_llm_ativo() && !ialegenda_consentimento());
  limpa();
  ativar();
  identidade++;
  ialegtrad_quadro(2);
  assert(!ialegenda_consentimento());
  limpa();
  perfil = 3; identidade++;
  farolconsent_trocar_perfil(3);
  assert(ialegtrad_disponibilidade() == IALEGTRAD_BLOQUEADA && !ialegtrad_permitir(1));
  perfil = 1; identidade++;
  farolconsent_trocar_perfil(1);
  segurarAuth = 1;
  assert(ialegtrad_permitir(1));
  ialegtrad_quadro(2);
  ESPERAR(autenticando);
  envios = pedidos;
  identidade++;
  segurarAuth = 0;
  ESPERAR(!autenticando);
  ialegtrad_quadro(2);
  limpa();
  assert(!ialegenda_consentimento() && pedidos == envios);
  puts("PASS: perfil adulto, infantil, troca de conta no mesmo indice e troca durante autenticacao");

  for (falhar = 1; falhar <= 2; falhar++) {
    assert(ialegtrad_permitir(1));
    fracassou();
  }
  falhar = 0; semVinculo = 1;
  assert(ialegtrad_permitir(1));
  fracassou();
  semVinculo = 0;
  filmeInteiro();
  conferirRetomada();
  conferirConta();
  conferirTrakt();
  conferirPrevia();
  conferirDesligada();
  ativar();
  farolconsent_esquecer();
  limpa();
  assert(!ialegenda_consentimento() && !farolconsent_llm_ativo());
  puts("PASS: falha de rede, resposta parcial, vinculo ausente, repeticao explicita e esquecer");

  IaLegCandidata c[2] = {
    {.id = "l0", .idioma = "por", .rotulo = "https://privado.invalid/arquivo.WEB-DL.1080p"},
    {.id = "l1", .idioma = "eng", .rotulo = "privado@mail.invalid"}
  };
  assert(!ialegenda_desempate_pedir("ensaio", "pt-BR", c, 2));
  assert(farolconsent_definir(FAROL_CONSENT_SIM));
  conferirEmbutida("S_TEXT/UTF8");
  conferirEmbutida("S_TEXT/WEBVTT");
  conferirEmbutida("S_TEXT/ASS");
  assert(!ialegenda_desempate_pedir_midia("ensaio", "pt-BR", c, 2, -1, 2));
  assert(ialegenda_desempate_pedir_midia("ensaio", "pt-BR", c, 2, 1, 7));
  ESPERAR(ialegenda_desempate_estado(NULL) == IALEG_PRONTO);
  assert(ialegenda_desempate_pedir("ensaio", "por", c, 2));
  ESPERAR(ialegenda_desempate_estado(NULL) == IALEG_PRONTO);
  assert(farolconsent_definir(FAROL_CONSENT_SO_TV));
  assert(ialegenda_desempate_estado(NULL) == IALEG_DESOCUPADO);
  assert(ialegenda_fala_valida("One.\nTwo."));
  assert(!ialegenda_fala_valida("WWW.privado.invalid") && !ialegenda_fala_valida("a@b.c"));
  assert(!ialegenda_fala_valida("http://privado.invalid") && !ialegenda_fala_valida("a\tb"));
  char longa[502];
  memset(longa, 'A', 501); longa[501] = 0;
  assert(!ialegenda_fala_valida(longa));
  longa[500] = 0;
  assert(ialegenda_fala_valida(longa));
  puts("PASS: desempate de filme e episodio, privacidade de metadados e limites de fala");

  ialegtrad_permitir(0);
  legenda2_encerrar();
  legenda_desligar();
  legenda_pre_reiniciar();
  fclose(captura);
  return 0;
}
