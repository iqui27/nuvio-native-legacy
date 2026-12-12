// Prova de arranque normal: a intencao aceita chega ao destino elegivel SEM
// abrir a tela do Diario. Modulos reais (trakt.c, simkl.c, simklauth.c,
// provnota.c — a cola registrada no arranque pelo main.c) com transporte
// ficticio; restart de processo real.
//  Fase 1: arranque com conta ligada, semeadura da ocorrencia, edicao de
//          nota aceita pelo caminho do Diario — o POST trava no transporte
//          e o processo morre com o envio em voo (janela do crash).
//  Fase 2: arranque normal — provnota_registrar() antes de qualquer passo
//          do Diario, credenciais restauradas, replay — os POSTs saem.
//  Fase 3: arranque com conta Trakt trocada (ativacao nova): o Trakt foi
//          revogado na ativacao — so o Simkl (mesma conta) sai.
// Nenhuma linha de UI neste binario: diarioui nao e nem linkado.
#include "diario.h"
#include "trakt.h"
#include "traktauth.h"
#include "simkl.h"
#include "simklauth.h"
#include "provnota.h"
#include "dados.h"
#include "rede.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <stdatomic.h>

static char dirDados[512];
static atomic_int refreshChamadas, refreshLiberar;
static atomic_int postsNota;
static atomic_int leiturasNota, leituraLiberada;

static const char *remotoNota(const char *url) {
  return strstr(url, "api.trakt.tv") ? "trakt-remota" : "simkl-remota";
}
void dados_uuid(char *dst, unsigned n) {
  snprintf(dst, n, "00000000-0000-4000-8000-0000000000%02d",
           getenv("PROVBOOT_NOVA_EPOCA") ? 98 : 99);
}
static void caminho(const char *n, char *dst, size_t tam) { snprintf(dst, tam, "%s/%s", dirDados, n); }
static int arquivoContem(const char *nome, const char *fragmento) {
  char *texto = dados_ler(nome);
  int achou = texto && strstr(texto, fragmento);
  free(texto);
  return achou;
}
char *dados_caminho(char *dst, unsigned tam, const char *n) { caminho(n, dst, tam); return dst; }
char *dados_ler(const char *n) {
  char cam[600]; FILE *f; long sz; char *buf;
  caminho(n, cam, sizeof cam);
  f = fopen(cam, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END); sz = ftell(f); fseek(f, 0, SEEK_SET);
  buf = malloc((size_t)sz + 1);
  if (buf && fread(buf, 1, (size_t)sz, f) != (size_t)sz) { free(buf); buf = NULL; }
  else if (buf) buf[sz] = 0;
  fclose(f);
  return buf;
}
int dados_gravar(const char *n, const char *c) {
  char cam[600], tmp[620]; FILE *f; int ok;
  if (getenv("PROVBOOT_FALHAR_OPTOUT") && !strcmp(n, "trakt-p1.txt") && !strcmp(c, "!"))
    return 0;
  if (!strncmp(n, "diario-revog-", 13) && getenv("PROVBOOT_FALHAR_MARCA")) return 0;
  caminho(n, cam, sizeof cam);
  snprintf(tmp, sizeof tmp, "%s.tmp", cam);
  f = fopen(tmp, "wb");
  if (!f) return 0;
  ok = fputs(c ? c : "", f) >= 0;
  if (fclose(f) != 0) ok = 0;
  if (ok) ok = rename(tmp, cam) == 0;
  if (!ok) unlink(tmp);
  return ok;
}
int dados_apagar(const char *n) { char cam[600]; caminho(n, cam, sizeof cam); unlink(cam); return 1; }

int perfis_ativo(void) { const char *e = getenv("PROVBOOT_PERFIL"); return e ? atoi(e) : 1; }

// transporte ficticio: registra todo POST; na fase 1 trava ate a morte
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) {
  (void)s;
  char cam[600]; FILE *f;
  if (getenv("PROVBOOT_TRAVAR")) {
    for (;;) usleep(50000);
  }
  if (getenv("PROVBOOT_RECUPERACAO") && strstr(u, "/sync/ratings")) {
    assert(strstr(b, "\"rating\":7") && strstr(b, "tt6601") && !strstr(b, "tt6602"));
    assert(strstr(c[0], strstr(u, "api.trakt.tv") ? "tok-ficticio" : "tok-simkl-ficticio"));
    if (!getenv("PROVBOOT_SIMKL_RESPOSTA"))
      assert(dados_gravar(remotoNota(u), "7"));
  }
  snprintf(cam, sizeof cam, "%s/captura.txt", dirDados);
  f = fopen(cam, "a");
  if (f) {
    fprintf(f, "POST url=%s\n", u ? u : "?");
    if (c) for (int i = 0; c[i]; i++) fprintf(f, "  cab=%s\n", c[i]);
    fprintf(f, "  corpo=%s\n", b ? b : "");
    if (!fclose(f) && u && strstr(u, "/sync/ratings")) atomic_fetch_add(&postsNota, 1);
  }
  *st = getenv("PROVBOOT_PERDER_RESPOSTA") ? 0 : 200;
  return strdup("{}");
}
int prov_rede_status_teste(const char *u, int padrao) {
  const char *st = getenv("PROVBOOT_SIMKL_STATUS");
  if (st && u && strstr(u, "api.simkl.com") && strstr(u, "/sync/ratings"))
    return atoi(st);
  return padrao;
}

char *rede_baixar_com(const char *u, int s, const char *const *c) {
  (void)s; (void)c;
  if (!getenv("PROVBOOT_RECUPERACAO")) return NULL;
  int trakt = strstr(u, "api.trakt.tv") != NULL;
  if (strstr(u, "/users/settings")) {
    assert(strstr(c[0], trakt ? "tok-ficticio" : "tok-simkl-ficticio"));
    return strdup(trakt ? "{\"user\":{\"username\":\"trakt-ficticio\"}}"
                        : "{\"user\":{\"name\":\"simkl-ficticio\"},\"account\":{\"id\":42}}");
  }
  if (!strstr(u, "/sync/ratings")) return NULL;
  assert(strstr(c[0], trakt ? "tok-ficticio" : "tok-simkl-ficticio"));
  atomic_fetch_add(&leiturasNota, 1);
  if (getenv("PROVBOOT_PAUSAR_LEITURA"))
    while (!atomic_load(&leituraLiberada)) usleep(1000);
  if (!trakt) {
    const char *simklResp = getenv("PROVBOOT_SIMKL_RESPOSTA");
    if (simklResp) return !strcmp(simklResp, "__NULL__") ? NULL : strdup(simklResp);
  }
  if (getenv("PROVBOOT_LEITURA_INVALIDA")) return strdup("{\"error\":\"fixture\"}");
  if (getenv("PROVBOOT_EPISODIO")) {
    assert(trakt && strstr(u, "/sync/ratings/episodes"));
    return strdup("[{\"rating\":5,\"episode\":{\"season\":2,\"number\":7},"
                  "\"show\":{\"ids\":{\"imdb\":\"tt6601\"}}},"
                  "{\"rating\":7,\"episode\":{\"season\":2,\"number\":8},"
                  "\"show\":{\"ids\":{\"imdb\":\"tt6601\"}}}]");
  }
  int valor = arquivoContem(remotoNota(u), "7") ? 7 : arquivoContem(remotoNota(u), "5") ? 5 : 0;
  if (!valor) return strdup(trakt ? "[]" : "{\"movies\":[],\"shows\":[],\"anime\":[]}");
  char corpo[192];
  snprintf(corpo, sizeof corpo, trakt ? "[{\"rating\":%d,\"movie\":{\"ids\":{\"imdb\":\"tt6601\"}}}]"
    : "{\"movies\":[{\"user_rating\":%d,\"movie\":{\"ids\":{\"imdb\":\"tt6601\"}}}],\"shows\":[],\"anime\":[]}", valor);
  return strdup(corpo);
}

#include <stdint.h>
uint32_t SDL_GetTicks(void) { return 0; }
int ajustes_tmdb_cw(void) { return 0; }
int ajustes_tmdb_idioma(void) { return 0; }
int cat_historico_definir_se_geracao(const char *imdb, const char *tipo, int visto, unsigned long long geracao) { (void)imdb; (void)tipo; (void)visto; (void)geracao; return 0; }
unsigned long long cat_historico_geracao(void) { return 1; }
const char *cat_tipo_por_imdb(const char *id) { (void)id; return "movie"; }
int cwo_conta_a_seguir(void) { return 0; }
void cwo_conta_trocar(void) {}
void cwo_marcar_estreia(const char *id) { (void)id; }
int cwo_virada_aceita(void) { return 0; }
const char *desc_chave_tmdb(void) { return ""; }
int desc_tmdb_idioma(void) { return 0; }
const char *i18n(const char *s) { return s; }
void marco(int m) { (void)m; }
const char *nuvem_trakt_cliente(void) { return "client-ficticio"; }
const char *nuvem_trakt_segredo(void) { return "segredo-ficticio"; }
void desc_repetir(void) {}
int sessao_logada(void) { return 0; }
int sync_estado(void) { return 0; }
char *rede_apagar(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c; *st = 0; return NULL;
}
void rede_avisar_401(void (*f)(const char *)) { (void)f; }
char *rede_baixar(const char *u, int s) { (void)u; (void)s; return NULL; }
#include "traktscrobble.h"
void scrobble_corpo_alvo(char *dst, size_t n, const TraktScrobbleAlvo *alvo, double pct) { (void)n; (void)alvo; (void)pct; if (dst) dst[0] = 0; }
int scrobble_decidir(ScrobbleEstado *s, int evento, const char *id, double pct) { (void)s; (void)evento; (void)id; (void)pct; return 0; }
const char *scrobble_nome(int acao) { (void)acao; return ""; }
const char *nuvem_simkl_cliente(void) { return "simkl-client-ficticio"; }
const char *nuvem_simkl_app(void) { return "nuvio"; }
void nuvem_url_escapar(const char *valor, char *dst, unsigned tam) {
  if (dst && tam) snprintf(dst, tam, "%s", valor ? valor : "");
}
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)s; (void)c;
  if (strstr(u, "/oauth/pin?")) {
    *st = 200;
    return strdup("{\"user_code\":\"PIN-FICTICIO\",\"interval\":1}");
  }
  if (strstr(u, "/oauth/pin/PIN-FICTICIO?")) {
    *st = 200;
    return strdup("{\"result\":\"OK\",\"access_token\":\"tok-simkl-ficticio\"}");
  }
  *st = 0;
  return NULL;
}
char *rede_postar_st_retry(const char *u, int s, const char *const *c, const char *corpo,
                           int *st, int *retry) {
  (void)s; (void)c; (void)corpo;
  *retry = 0;
  if (strstr(u, "/oauth/device/code")) {
    *st = 200;
    return strdup("{\"device_code\":\"DISPOSITIVO-FICTICIO\",\"user_code\":\"CODIGO-FICTICIO\",\"interval\":1}");
  }
  if (strstr(u, "/oauth/device/token")) {
    *st = 200;
    return strdup("{\"access_token\":\"tok-ficticio\",\"refresh_token\":\"rf-ficticio\"}");
  }
  if (strstr(u, "/oauth/token")) {
    assert(strstr(corpo, "\"grant_type\":\"refresh_token\""));
    assert(strstr(corpo, "\"refresh_token\":\"rf-ficticio\"") ||
           strstr(corpo, "\"refresh_token\":\"rf-outra\""));
    atomic_fetch_add(&refreshChamadas, 1);
    if (getenv("PROVBOOT_SEGURAR_REFRESH"))
      while (!atomic_load(&refreshLiberar)) usleep(1000);
    *st = 200;
    return strdup(strstr(corpo, "\"rf-outra\"")
      ? "{\"access_token\":\"tok-outra-renovado\",\"refresh_token\":\"rf-outra-2\",\"expires_in\":86400}"
      : "{\"access_token\":\"tok-ficticio-renovado\",\"refresh_token\":\"rf-ficticio-2\",\"expires_in\":86400}");
  }
  *st = 0;
  return NULL;
}
int credfio_iniciar(const char *provider, const char *credJson) { (void)provider; (void)credJson; return 1; }
int credfio_resultado(const char *provider, int *res) { (void)provider; (void)res; return 0; }
void scrobble_corpo(char *dst, size_t n, const char *id, double pct) {
  (void)id; (void)pct; if (dst && n) dst[0] = 0;
}
#include "simklbib.h"
unsigned long long simklbib_conta(const char *token) { (void)token; return 0; }
int simklbib_ler(int perfil, unsigned long long conta, SimklBib *b) { (void)perfil; (void)conta; (void)b; return 0; }
int simklbib_gravar(int perfil, unsigned long long conta, const SimklBib *b) { (void)perfil; (void)conta; (void)b; return 1; }

extern void diario_dono(const char *);
extern int simklauth_carregar(void);

static void arranqueNormal(int restauracao) {
  // a ordem do main.c real: registro dos provedores ANTES de qualquer
  // passo do Diario — o replay ja encontra os destinos no arranque
  provnota_registrar();
  assert(simklauth_carregar());
  if (restauracao) assert(traktauth_carregar() && trakt_ativo());
  assert(simkl_ativo());
  if (!restauracao) assert(trakt_definir("tok-OUTRA-conta", "client-ficticio"));
}

static void parear(void) {
  provnota_registrar();
  traktauth_comecar();
  simklauth_comecar();
  for (unsigned i = 1; i <= 40; i++) {
    traktauth_passo(i * 1100);
    simklauth_passo(i * 1100);
    usleep(10000);
  }
  assert(traktauth_estado() == TRA_LIGADO && trakt_ativo());
  assert(simklauth_estado() == SMK_LIGADO && simkl_ativo());
}

static void semearOcorrencia(void) {
  DiarioEntrada e;
  memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "tt6601");
  e.tipo = DIARIO_FILME; e.origem = DIARIO_ORIG_PLAYER;
  e.quando = 1790400000LL; e.seg = 100; e.hora = 50;
  assert(diario_adicionar(0, &e) >= 0);
  diario_gravar_agora();
}

static DiarioEntrada notaLocal(const char *id) {
  DiarioEntrada e;
  for (int i = 0; diario_entrada(1, i, &e); i++)
    if (!strcmp(id, e.id)) return e;
  assert(0 && "nota local ausente");
  return e;
}

int main(int argc, char **argv) {
  const char *d = getenv("PROVBOOT_DIR");
  assert(d && argc >= 2);
  snprintf(dirDados, sizeof dirDados, "%s/dados", d);
  mkdir(dirDados, 0755);
  diario_dono("provboot-owner");

  if (!strcmp(argv[1], "recuperacao-local")) {
    DiarioEntrada outra = { .id = "tt6602", .tipo = DIARIO_FILME,
                            .origem = DIARIO_ORIG_MANUAL, .quando = 1790400300LL,
                            .nota10 = 6 };
    arranqueNormal(1);
    if (getenv("PROVBOOT_EPISODIO")) {
      DiarioEntrada ep = { .id = "tt6601", .tipo = DIARIO_SERIE, .temporada = 2,
                           .episodio = 8, .origem = DIARIO_ORIG_PLAYER, .quando = 1790400000LL };
      assert(diario_adicionar(1, &ep) == 1);
      assert(diario_definir_nota(1, ep.id, ep.temporada, ep.episodio, ep.quando, 7));
    } else if (getenv("PROVBOOT_SERIE_TITULO")) {
      DiarioEntrada sr = { .id = "tt6601", .tipo = DIARIO_SERIE, .temporada = 0,
                           .episodio = 0, .origem = DIARIO_ORIG_MANUAL, .quando = 1790400000LL };
      assert(diario_adicionar(1, &sr) == 1);
      assert(diario_definir_nota(1, sr.id, 0, 0, sr.quando, 7));
    } else {
      semearOcorrencia();
      assert(diario_definir_nota(1, "tt6601", 0, 0, 1790400000LL, 7));
    }
    assert(diario_adicionar(1, &outra) == 1);
    diario_gravar_agora();
    assert(!atomic_load(&postsNota));
    return 0;
  }
  if (!strcmp(argv[1], "recuperacao-confirmar")) {
    char vinculo[2][DIARIO_PROV_VINCULO_TAM], conta[2][96];
    int sair = getenv("PROVBOOT_PAUSAR_LEITURA") != NULL;
    arranqueNormal(1);
    if (getenv("PROVBOOT_RECONECTAR")) {
      assert(!trakt_nota_vinculo(1, vinculo[0]) && !simkl_nota_vinculo(1, vinculo[1]));
      traktauth_desconectar();
      simklauth_desconectar();
      simkl_esquecer();
      parear();
    }
    DiarioEntrada e = notaLocal("tt6601");
    assert(e.nota10 == 7 && notaLocal("tt6602").nota10 == 6);
    unsigned dono = diario_dono_geracao();
    assert(trakt_nota_vinculo(1, vinculo[0]) && simkl_nota_vinculo(1, vinculo[1]));
    assert(trakt_nota_conta(1, vinculo[0], conta[0], sizeof conta[0]));
    assert(simkl_nota_conta(1, vinculo[1], conta[1], sizeof conta[1]));
    assert(!strcmp(conta[0], "trakt-ficticio") && !strcmp(conta[1], "simkl-ficticio · #42"));
    diario_passo();
    assert(!atomic_load(&postsNota));   // reconectar nunca libera o historico
    assert(!diario_provedor_confirmar(0, 1, dono, &e, "vinculo-desconhecido"));
    assert(!diario_provedor_confirmar(0, 2, dono, &e, vinculo[0]));
    assert(!diario_provedor_confirmar(0, 1, dono - 1, &e, vinculo[0]));
    if (e.episodio) assert(!diario_provedor_confirmar(1, 1, dono, &e, vinculo[1]));
    int dIni = getenv("PROVBOOT_SO_SIMKL") ? 1 : 0;
    int dFim = (sair || e.episodio) ? 1 : 2;
    for (int dest = dIni; dest < dFim; dest++) {
      assert(diario_provedor_confirmar(dest, 1, dono, &e, vinculo[dest]));
      assert(diario_provedor_confirmar(dest, 1, dono, &e, vinculo[dest]) == 2);
    }
    if (sair) {
      for (int i = 0; i < 100 && !atomic_load(&leiturasNota); i++) usleep(10000);
      assert(atomic_load(&leiturasNota));
      if (getenv("PROVBOOT_REVOGAR_NA_LEITURA")) traktauth_desconectar();
      else if (getenv("PROVBOOT_TROCAR_NA_LEITURA"))
        assert(trakt_definir("tok-OUTRA-conta", "client-ficticio"));
      else diario_dono("outro-dono");
      atomic_store(&leituraLiberada, 1);
    }
    for (int i = 0; i < 25; i++) { diario_passo(); usleep(10000); }
    if (sair || getenv("PROVBOOT_LEITURA_INVALIDA") || getenv("PROVBOOT_ESPERAR_SEM_POST"))
      assert(!atomic_load(&postsNota));
    if (getenv("PROVBOOT_RECIBO")) assert(!atomic_load(&leiturasNota));
    if (getenv("PROVBOOT_PERDER_RESPOSTA")) {
      assert(atomic_load(&postsNota) == 1 && atomic_load(&leiturasNota) == 2);
      _exit(0);  // Perde o processo apos aplicar o POST remoto e antes de confirmar o journal.
    }
    if (!sair) assert(notaLocal("tt6601").nota10 == 7 && notaLocal("tt6602").nota10 == 6);
    diario_gravar_agora();
    return 0;
  }

  if (!strcmp(argv[1], "mpseed")) {
    // Dois perfis com filas independentes: perfil 1 recebe nota com a conta
    // dele; troca para o perfil 2 (arquivos proprios), recebe nota la, e
    // desconecta os DOIS provedores no perfil 2. A fila do perfil 1 nao pode
    // ser tocada — os vinculos sao por perfil.
    arranqueNormal(1);
    semearOcorrencia();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    diario_gravar_agora();
    usleep(300000);
    setenv("PROVBOOT_PERFIL", "2", 1);
    traktauth_trocar_perfil(2);
    simklauth_trocar_perfil(2);
    assert(trakt_ativo() && simkl_ativo());
    semearOcorrencia();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 9));
    diario_gravar_agora();
    usleep(300000);
    traktauth_desconectar();
    simklauth_desconectar();
    printf("MPSEED-OK\n");
    return 0;
  }
  if (!strcmp(argv[1], "mpverify")) {
    // arranque no perfil 1 depois da desconexao no perfil 2: as entregas do
    // perfil 1 (conta dele intacta) saem normalmente.
    arranqueNormal(1);
    (void)diario_nuvem_pendentes(0);
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(300000); }
    printf("MPVERIFY-OK\n");
    return 0;
  }
  if (!strcmp(argv[1], "incerta")) {
    // Falha na escrita da marca na desconexao: o destino fica incerto NESTE
    // perfil. Um novo pareamento bem-sucedido resolve a marca e destrava —
    // nota nova aceita depois disso tem de sair.
    arranqueNormal(1);
    semearOcorrencia();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 7));
    diario_gravar_agora();
    usleep(300000);
    setenv("PROVBOOT_FALHAR_MARCA", "1", 1);
    traktauth_desconectar();
    simklauth_desconectar();
    unsetenv("PROVBOOT_FALHAR_MARCA");
    parear();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    for (int i = 0; i < 25; i++) { diario_passo(); usleep(10000); }
    printf("INCERTA-OK\n");
    return 0;
  }
  if (!strcmp(argv[1], "1")) {
    // arranque com conta ligada + edicao aceita; o envio trava e morre
    arranqueNormal(1);
    semearOcorrencia();
    if (!diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8)) {
      fprintf(stderr, "FASE1: edicao recusada\n");
      return 1;
    }
    usleep(300000);   // os fios entram no POST travado
    fflush(NULL);
    _exit(0);         // crash com os envios em voo — janela fechada
  }
  if (!strcmp(argv[1], "2")) {
    // arranque normal, mesma conta — sem abrir diario algum
    arranqueNormal(1);
    (void)diario_nuvem_pendentes(0);   // perfil carregado, como no uso real
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(300000); }
    DiarioEntrada e;
    assert(diario_entrada(1, 0, &e) && e.nota10 == 8);
    printf("FASE2-OK\n");
    return 0;
  }
  if (!strcmp(argv[1], "3")) {
    // arranque com a conta Trakt TROCADA por ativacao nova — revogacao na
    // ativacao tira o reenvio do trakt; o simkl (mesma conta) sai
    arranqueNormal(0);
    (void)diario_nuvem_pendentes(0);
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(300000); }
    printf("FASE3-OK\n");
    return 0;
  }
  if (!strcmp(argv[1], "4")) {
    // journal corrompido ANTES do arranque: o pareamento novo NAO e refem do
    // journal — ativa normalmente para as demais funcoes; so o reenvio incerto
    // fica isolado (sem POST algum), o arquivo corrompido permanece intacto e
    // a marca d'agua duravel fica esperando a purga
    provnota_registrar();
    assert(simklauth_carregar());
    if (!trakt_definir("tok-conta-nova", "client-ficticio")) {
      fprintf(stderr, "FASE4: pareamento recusado por journal ilegivel — contrato quebrado\n");
      return 1;
    }
    if (!trakt_ativo()) { fprintf(stderr, "FASE4: trakt inativo apos parear\n"); return 1; }
    (void)diario_nuvem_pendentes(0);
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(300000); }
    printf("FASE4-OK\n");
    return 0;
  }
  if (!strcmp(argv[1], "5")) {
    // Fluxos reais de PIN/codigo. A bancada devolve os mesmos bearers de
    // antes para provar que consentimento de uma epoca nao passa a outra.
    parear();
    char prova[DIARIO_PROV_VINCULO_TAM];
    int vinculou = !getenv("PROVBOOT_FALHAR_MARCA");
    assert(trakt_nota_vinculo(1, prova) == vinculou);
    assert(simkl_nota_vinculo(1, prova) == vinculou);
    (void)diario_nuvem_pendentes(0);
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(100000); }
    printf("FASE5-OK (credenciais ativas, prova de notas=%d)\n", vinculou);
    return 0;
  }
  if (!strcmp(argv[1], "6")) {
    // Pareia pelos fluxos reais, depois aceita uma nota e cai antes do POST.
    parear();
    semearOcorrencia();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    usleep(100000);
    fflush(NULL);
    _exit(0);
  }
  if (!strcmp(argv[1], "7")) {
    // A linha expirada aciona o refresh proativo no arranque. O Diário
    // permanece fechado neste processo para só retomar no próximo arranque.
    provnota_registrar();
    assert(traktauth_carregar() && !trakt_ativo());
    traktauth_passo(1000);
    for (int i = 0; i < 2000 && !atomic_load(&refreshChamadas); i++) usleep(1000);
    assert(atomic_load(&refreshChamadas) == 1);
    const char *corrida = getenv("PROVBOOT_SEGURAR_REFRESH");
    if (corrida) {
      assert(traktauth_trocar_perfil(2) && trakt_ativo());
      if (!strcmp(corrida, "volta")) assert(traktauth_trocar_perfil(1) && !trakt_ativo());
      atomic_store(&refreshLiberar, 1);
    }
    for (unsigned i = 0; i < 2000 && !arquivoContem("trakt-p1.txt", "-renovado\t"); i++) {
      traktauth_passo(1001 + i);
      usleep(1000);
    }
    assert(arquivoContem("trakt-p1.txt", "-renovado\t"));
    if (corrida) {
      assert(arquivoContem("trakt-p2.txt", "tok-perfil-2\t"));
      for (unsigned i = 0; i < 100 && !trakt_ativo(); i++) {
        traktauth_passo(3001 + i);
        usleep(1000);
      }
      const char *cab[4];
      char aut[200], chave[140];
      int voltou = !strcmp(corrida, "volta");
      assert(traktauth_perfil() == (voltou ? 1 : 2));
      assert(trakt_cabecalhos(cab, aut, sizeof aut, chave, sizeof chave));
      assert(!strcmp(aut, voltou ? "Authorization: Bearer tok-ficticio-renovado"
                                 : "Authorization: Bearer tok-perfil-2"));
    }
    assert(atomic_load(&refreshChamadas) == 1);
    puts("FASE7-OK");
    return 0;
  }
  if (!strcmp(argv[1], "8")) {
    // A desconexão termina antes de o transporte devolver o refresh.
    assert(getenv("PROVBOOT_SEGURAR_REFRESH"));
    assert(traktauth_carregar());
    traktauth_passo(1000);
    for (int i = 0; i < 2000 && !atomic_load(&refreshChamadas); i++) usleep(1000);
    assert(atomic_load(&refreshChamadas) == 1);
    traktauth_desconectar();
    atomic_store(&refreshLiberar, 1);
    for (unsigned i = 0; i < 100; i++) { traktauth_passo(1001 + i); usleep(1000); }
    assert(traktauth_desconectado() && !trakt_ativo());
    if (getenv("PROVBOOT_FALHAR_OPTOUT"))
      assert(arquivoContem("trakt-p1.txt", "tok-ficticio\t"));
    else
      assert(arquivoContem("trakt-p1.txt", "!"));
    puts("FASE8-OK");
    return 0;
  }
  if (!strcmp(argv[1], "9")) {
    provnota_registrar();
    assert(!traktauth_carregar() && traktauth_desconectado());
    assert(simklauth_carregar());
    (void)diario_nuvem_pendentes(0);
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(300000); }
    DiarioEntrada e;
    assert(diario_entrada(1, 0, &e) && e.nota10 == 8 && !trakt_ativo());
    puts("FASE9-OK");
    return 0;
  }
  if (!strcmp(argv[1], "nota-legada")) {
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    arranqueNormal(1);
    assert(!trakt_nota_vinculo(1, vinculo) && !simkl_nota_vinculo(1, vinculo));
    semearOcorrencia();
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 7));
    diario_gravar_agora();
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(100000); }
    puts("Nota 7 aceita com credenciais antigas");
    return 0;
  }
  if (!strcmp(argv[1], "nota-reautorizada")) {
    char vinculo[DIARIO_PROV_VINCULO_TAM];
    DiarioEntrada e;
    arranqueNormal(1);
    assert(diario_entrada(1, 0, &e) && e.nota10 == 7);
    traktauth_desconectar();
    simklauth_desconectar();
    simkl_esquecer();
    parear();
    assert(trakt_nota_vinculo(1, vinculo) && simkl_nota_vinculo(1, vinculo));
    for (int i = 0; i < 4; i++) { diario_passo(); usleep(100000); }
    assert(atomic_load(&postsNota) == 0);
    assert(diario_definir_nota(0, "tt6601", 0, 0, 1790400000LL, 8));
    for (int i = 0; i < 100 && atomic_load(&postsNota) < 2; i++) usleep(10000);
    assert(atomic_load(&postsNota) == 2);
    assert(diario_entrada(1, 0, &e) && e.nota10 == 8);
    puts("Nota 8 aceita depois da reautorização local");
    return 0;
  }
  return 9;
}
