// Regressao offline de watch_state em montarContinuar (pontos 3, 4 e 5).
#include "../src/homeestado.h"
#include "watchstate.h"

unsigned homeestado_geracao(void) { return 1; }
unsigned recomenda_geracao(void) { return 1; }
int homeestado_contexto_valido(void) { return 0; }
int homeestado_tem_fileira(const char *chave) { (void)chave; return 0; }
int homeestado_ordem_fileira(const char *chave) { (void)chave; return -1; }
int homeestado_salvar_se_geracao(const CatFileira *fils, int n, unsigned g) {
  (void)fils; (void)n; (void)g; return 1;
}
int homeestado_identidade_geracao(unsigned g, char *dono, unsigned tamDono, int *perfil) {
  (void)g; if (dono && tamDono) dono[0] = 0; if (perfil) *perfil = 0; return 0;
}
int arte_reserva_episodios(const char *imdb, const char *corpo) { (void)imdb; (void)corpo; return 0; }

int ajustes_social(void) { return 1; }
int ajustes_hist_conta(void) { return 1; }
int ajustes_busca_cinemeta(void) { return 1; }
int ajustes_busca_nuvio(void) { return 0; }
int ajustes_ocultar_filmes_vistos(void) { return 0; }
#include "../src/descoberta.c"

Uint32 SDL_GetTicks(void) { return 0; }
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#include "jellyfin_stub.inc"

void ws_cw_stub_reset(void);
void ws_cw_stub_set(const WsPullItem *items, int count);
int ws_cw_stub_calls(void);

static int idiomaInglesTeste;
static int metaExternoTeste;
static int fonteTeste;
static int traktLigado = 1;
static int simklLigado = 1;
static int enfeiteCalls;

int ajustes_idioma_ingles(void) { return idiomaInglesTeste; }
int ajustes_idioma(void) { return idiomaInglesTeste ? 1 : 0; }
int ajustes_cw_ordem(void) { return 0; }
int ajustes_cw_concluido(void) { return 90; }
int ajustes_cw_minimo(void) { return 1; }
int ajustes_cw_mostrar_nao_exibidos(void) { return 1; }
int ajustes_cw_proximo(void) { return 1; }
int ajustes_cw_fonte(void) { return fonteTeste; }
int ajustes_tmdb_ligado(void) { return 0; }
int ajustes_tmdb_basico(void) { return 0; }
int ajustes_meta_externo(void) { return metaExternoTeste; }
int ajustes_meta_so_cinemeta(void) { return 0; }
int ajustes_fundo_addon(void) { return 0; }
int ajustes_logo_addon(void) { return 0; }
int ajustes_tmdb_arte(void) { return 0; }
int ajustes_tmdb_elenco(void) { return 0; }
int ajustes_tmdb_cw(void) { return 0; }
const char *ajustes_tmdb_idioma(void) { return "pt-BR"; }
const char *ajustes_tmdb_chave(void) { return ""; }

const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
int perfis_ativo(void) { return 1; }
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *c) { (void)nome; (void)c; return 1; }
int dados_apagar(const char *nome) { (void)nome; return 1; }
void SDL_Delay(Uint32 ms) { usleep(ms * 1000u); }

int addons_aceita_id(int i, const char *t, const char *id) { (void)i; (void)t; (void)id; return -1; }
void fil_gravar_registro(void) {}
int fil_lista_e_deste_perfil(int p) { (void)p; return 1; }
unsigned fil_perfil_geracao(void) { return 0; }
FilPassada fil_passada_ler(void) { FilPassada p = {0, 0}; return p; }
int fil_passada_valida(const FilPassada *p) { (void)p; return 1; }
void fil_registrar_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k, int n) {
  (void)p; (void)c; (void)t; (void)a; (void)k; (void)n;
}
void fil_registrar_se_couber_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k) {
  (void)p; (void)c; (void)t; (void)a; (void)k;
}
int fil_podar_catalogos(const char *const *ids, const char *const *bases, int n, int perfilDaLista) {
  (void)ids; (void)bases; (void)n; (void)perfilDaLista; return 0;
}
int fil_marcar_declaradas(const char *const *chaves, int n, int perfilDaLista) {
  (void)chaves; (void)n; (void)perfilDaLista; return 0;
}
int fil_marcar_sem_addon(const char *const *ids, const char *const *bases, const int *ativos, int n, int perfilDaLista) {
  (void)ids; (void)bases; (void)ativos; (void)n; (void)perfilDaLista; return 0;
}
int fil_addon_novo(const char *id, const char *base) { (void)id; (void)base; return 0; }
int addons_perfil_da_lista(void) { return 0; }
int addons_base_desligada(const char *b) { (void)b; return 0; }
int addons_ativo(int i) { (void)i; return 1; }
int fil_limite(void) { return 16; }
int fil_oculta(const char *c) { (void)c; return 0; }
int fil_adicionada_na_tv(const char *c) { (void)c; return 0; }
int fil_estado_chave(const char *c) { (void)c; return -1; }
const char *fil_hero_fonte(void) { return ""; }
int fil_escolhida(const char *c) { (void)c; return -1; }
int fil_migrar_197(const char *const *c, int n) { (void)c; (void)n; return 0; }
void fil_registrar_se_couber(const char *c, const char *t, const char *a, const char *tp) {
  (void)c; (void)t; (void)a; (void)tp;
}
void fil_registrar(const char *c, const char *t, const char *a, const char *tp, int itens) {
  (void)c; (void)t; (void)a; (void)tp; (void)itens;
}
void homeestado_contexto(HomeContexto *c) { *c = (HomeContexto){0}; c->perfil = 1; }
int homeestado_mudancas(const HomeContexto *a, const HomeContexto *b) { (void)a; (void)b; return 0; }
const char *homeestado_mudancas_texto(int m, char *b, unsigned t) { (void)m; if (b && t) b[0] = 0; return b; }
int fil_tem_ordem(void) { return 0; }
int fil_unir(const char *const *c, int n, int *s, int m) {
  int i; (void)c; for (i = 0; i < n && i < m; i++) s[i] = i; return i;
}
void marco(const char *n) { (void)n; }

static void mkItem(CatItem *c, const char *imdb, const char *tit, const char *tipo,
                   int t, int e, int prog, long long ms) {
  memset(c, 0, sizeof *c);
  snprintf(c->imdb, sizeof c->imdb, "%s", imdb);
  snprintf(c->titulo, sizeof c->titulo, "%s", tit);
  snprintf(c->tipo, sizeof c->tipo, "%s", tipo);
  c->temporada = t; c->episodio = e; c->progresso = prog; c->retomadoMs = ms;
}

int simkl_ativo(void) { return simklLigado; }
int simkl_continuar(CatItem *s, int m) {
  if (m < 1 || !simklLigado) return 0;
  mkItem(&s[0], "tt600", "Simkl Show", "series", 1, 2, 25, 1780000010000LL);
  return 1;
}
int simkl_e_a_seguir(const char *id) { (void)id; return 0; }
int simkl_plantowatch(CatItem *s, int m) { (void)s; (void)m; return 0; }
int ajustes_salvos_no_simkl(void) { return 0; }

int trakt_enfeitar_lote(CatItem *s, int n) {
  int w = 0;
  enfeiteCalls++;
  for (int i = 0; i < n; i++) {
    if (!strncmp(s[i].imdb, "tt800", 5)) {
      snprintf(s[i].titulo, sizeof s[i].titulo, "Oppenheimer");
      snprintf(s[i].poster, sizeof s[i].poster, "https://art.invalid/800.jpg");
      if (w != i) s[w] = s[i];
      w++;
    } else if (!strncmp(s[i].imdb, "tt801", 5)) {
      /* Simula falha offline de /meta para tt801: item nao deve sumir nem perder fallback */
      continue;
    } else {
      if (w != i) s[w] = s[i];
      w++;
    }
  }
  return w;
}
int trakt_lista(const char *q, CatItem *s, int m) { (void)q; (void)s; (void)m; return 0; }
int trakt_lista_cresc(const char *q, CatItem **s, int m) { (void)q; (void)s; (void)m; return 0; }
int recomenda_social_mesclar(CatItem *i, int nTrakt, int max) { (void)i; (void)max; return nTrakt; }
int trakt_social(CatItem *s, int m) { (void)s; (void)m; return 0; }
int trakt_e_a_seguir(const char *id) { (void)id; return 0; }
int trakt_progresso_ocultar(const char *i, int o) { (void)i; (void)o; return 0; }
int trakt_ativo(void) { return traktLigado; }
int ajustes_cw_do_episodio_mais_alto(void) { return 1; }
int contalib_sementes_a_seguir(ContaSemente *s, int m, int a) { (void)s; (void)m; (void)a; return 0; }
const char *nuvem_trakt_cliente(void) { return ""; }
void addons_lista_travar(void) {}
void addons_lista_destravar(void) {}
int addons_n(void) { return 0; }
const char *addons_base(int i) { (void)i; return ""; }
const char *addons_id_manifesto(int i) { (void)i; return ""; }
const char *addons_nome(int i) { (void)i; return "addon"; }
unsigned addons_versao(void) { return 1; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
void addons_manifesto_lido(int i, const char *corpo) { (void)i; (void)corpo; }
int addons_sondado(int i) { (void)i; return 1; }
int addons_fornece(int i, int oque) { (void)i; (void)oque; return 0; }
int ajustes_itens_fileira(void) { return 0; }
int addons_identidade_recebida(const char *b, unsigned v, uint64_t s, const char *c) {
  (void)b; (void)v; (void)s; (void)c; return 0;
}
int addons_manifesto_recebido(const char *b, unsigned v, uint64_t s, const char *c) {
  (void)b; (void)v; (void)s; (void)c; return 0;
}
void addons_catalogo_chave(const char *id, const char *base, const char *tipo,
                           const char *catalogo, char *dst, unsigned tam) {
  (void)id; (void)base; (void)tipo; (void)catalogo;
  if (dst && tam) dst[0] = 0;
}
char *rede_baixar(const char *u, int t) { (void)u; (void)t; return NULL; }
char *rede_baixar_com(const char *u, int t, const char *const *c) { (void)c; return rede_baixar(u, t); }
int arte_registrar_url(const char *url, const char *imdb, int poster) { (void)url; (void)imdb; (void)poster; return 1; }
int arte_reserva_registrar(const char *url, const char *imdb, int poster) { (void)url; (void)imdb; (void)poster; return 1; }

int trakt_continuar(CatItem *s, int m) {
  if (m < 1 || !traktLigado) return 0;
  mkItem(&s[0], "tt500", "Trakt Movie", "movie", 0, 0, 35, 1780000010000LL);
  return 1;
}
int trakt_cw_concluiu(const char *id, long long ms) { (void)id; (void)ms; return 0; }
int trakt_continuar_falhou(void) { return 0; }

static long long agoraMs = 1780000000000LL;
static long long relogioTeste(void) { return agoraMs; }

static const CatItem *acharImdb(const CatItem *lote, int n, const char *prefixo) {
  size_t L = strlen(prefixo);
  for (int i = 0; i < n; i++) {
    if (!strncmp(lote[i].imdb, prefixo, L) &&
        (lote[i].imdb[L] == 0 || lote[i].imdb[L] == ':'))
      return &lote[i];
  }
  return NULL;
}

int main(void) {
  CatItem lote[CONT_MAX];
  int n;
  prog_definir_relogio(relogioTeste);

  /* ---- Ponto 3 & 5: Fonte exclusiva exclui watch_state; Todas as fontes e ingles enrich ---- */
  {
    WsPullItem ws[2] = {0};
    snprintf(ws[0].tipo, sizeof ws[0].tipo, "movie");
    snprintf(ws[0].metaId, sizeof ws[0].metaId, "tt800");
    snprintf(ws[0].videoId, sizeof ws[0].videoId, "tt800");
    ws[0].temPct = 1; ws[0].progressPercent = 45.0; ws[0].atS = 1780000020LL;

    snprintf(ws[1].tipo, sizeof ws[1].tipo, "series");
    snprintf(ws[1].metaId, sizeof ws[1].metaId, "tt801");
    snprintf(ws[1].videoId, sizeof ws[1].videoId, "tt801:2:4");
    ws[1].temSeason = 1; ws[1].season = 2; ws[1].episode = 4;
    ws[1].temPct = 1; ws[1].progressPercent = 55.0; ws[1].atS = 1780000015LL;

    ws_cw_stub_reset();
    ws_cw_stub_set(ws, 2);

    idiomaInglesTeste = 1;
    metaExternoTeste = 0;
    traktLigado = 1;
    simklLigado = 1;

    fonteTeste = AJ_CWF_CONTA;
    n = montarContinuar(lote, CONT_MAX);
    assert(ws_cw_stub_calls() == 0 && !acharImdb(lote, n, "tt800") && !acharImdb(lote, n, "tt801"));

    fonteTeste = AJ_CWF_TRAKT;
    n = montarContinuar(lote, CONT_MAX);
    assert(ws_cw_stub_calls() == 0 && !acharImdb(lote, n, "tt800") && acharImdb(lote, n, "tt500"));

    fonteTeste = AJ_CWF_SIMKL;
    n = montarContinuar(lote, CONT_MAX);
    assert(ws_cw_stub_calls() == 0 && !acharImdb(lote, n, "tt800") && acharImdb(lote, n, "tt600"));

    /* Fallback AJ_CWF_TRAKT sem Trakt -> Todas inclui watch_state */
    fonteTeste = AJ_CWF_TRAKT;
    traktLigado = 0;
    n = montarContinuar(lote, CONT_MAX);
    assert(ws_cw_stub_calls() == 1 && acharImdb(lote, n, "tt800") && acharImdb(lote, n, "tt801"));

    /* Todas as fontes (AJ_CWF_AMBAS): resolve tt800 mesmo em ingles e preserva tt801 fallback */
    traktLigado = 1;
    fonteTeste = AJ_CWF_AMBAS;
    enfeiteCalls = 0;
    n = montarContinuar(lote, CONT_MAX);
    assert(enfeiteCalls >= 1);
    const CatItem *c800 = acharImdb(lote, n, "tt800");
    const CatItem *c801 = acharImdb(lote, n, "tt801");
    assert(c800 && !strcmp(c800->titulo, "Oppenheimer") &&
           !strcmp(c800->poster, "https://art.invalid/800.jpg") && c800->progresso == 45);
    assert(c801 && !strcmp(c801->imdb, "tt801:2:4") &&
           !strcmp(c801->titulo, "Programa de TV") && c801->progresso == 55);
  }

  /* ---- Ponto 4: Conclusao local vence pausa remota antiga ou sem timestamp ---- */
  {
    WsPullItem ws[5] = {0};
    agoraMs = 1780000100000LL;
    /* tt901: filme concluido localmente em 1780000100s; remoto traz pausa velha 40% em 1780000000s */
    assert(prog_gravar_local("tt901", 0, 0, 7200.0, 7200.0, 1));
    snprintf(ws[0].tipo, sizeof ws[0].tipo, "movie");
    snprintf(ws[0].metaId, sizeof ws[0].metaId, "tt901");
    snprintf(ws[0].videoId, sizeof ws[0].videoId, "tt901");
    ws[0].temPct = 1; ws[0].progressPercent = 40.0; ws[0].atS = 1780000000LL;

    /* tt902: filme concluido localmente; remoto sem timestamp (atS == 0) */
    assert(prog_gravar_local("tt902", 0, 0, 7200.0, 7200.0, 1));
    snprintf(ws[1].tipo, sizeof ws[1].tipo, "movie");
    snprintf(ws[1].metaId, sizeof ws[1].metaId, "tt902");
    snprintf(ws[1].videoId, sizeof ws[1].videoId, "tt902");
    ws[1].temPct = 1; ws[1].progressPercent = 40.0; ws[1].atS = 0;

    /* tt903: filme concluido localmente em 1780000100s, mas pausa remota MAIS NOVA em 1780000200s */
    assert(prog_gravar_local("tt903", 0, 0, 7200.0, 7200.0, 1));
    snprintf(ws[2].tipo, sizeof ws[2].tipo, "movie");
    snprintf(ws[2].metaId, sizeof ws[2].metaId, "tt903");
    snprintf(ws[2].videoId, sizeof ws[2].videoId, "tt903");
    ws[2].temPct = 1; ws[2].progressPercent = 45.0; ws[2].atS = 1780000200LL;

    /* tt904: serie S1E3 concluida localmente; remoto traz S1E3 pausa antiga */
    assert(prog_gravar_local("tt904", 1, 3, 2400.0, 2400.0, 1));
    snprintf(ws[3].tipo, sizeof ws[3].tipo, "series");
    snprintf(ws[3].metaId, sizeof ws[3].metaId, "tt904");
    snprintf(ws[3].videoId, sizeof ws[3].videoId, "tt904:1:3");
    ws[3].temSeason = 1; ws[3].season = 1; ws[3].episode = 3;
    ws[3].temPct = 1; ws[3].progressPercent = 35.0; ws[3].atS = 1780000000LL;

    /* tt905: serie S1E5 concluida localmente; remoto traz S1E3 mais antigo */
    assert(prog_gravar_local("tt905", 1, 5, 2400.0, 2400.0, 1));
    snprintf(ws[4].tipo, sizeof ws[4].tipo, "series");
    snprintf(ws[4].metaId, sizeof ws[4].metaId, "tt905");
    snprintf(ws[4].videoId, sizeof ws[4].videoId, "tt905:1:3");
    ws[4].temSeason = 1; ws[4].season = 1; ws[4].episode = 3;
    ws[4].temPct = 1; ws[4].progressPercent = 35.0; ws[4].atS = 1780000000LL;

    ws_cw_stub_reset();
    ws_cw_stub_set(ws, 5);
    fonteTeste = AJ_CWF_AMBAS;
    n = montarContinuar(lote, CONT_MAX);
    assert(!acharImdb(lote, n, "tt901"));
    assert(!acharImdb(lote, n, "tt902"));
    const CatItem *c903 = acharImdb(lote, n, "tt903");
    assert(c903 && c903->progresso == 45);
    assert(!acharImdb(lote, n, "tt904"));
    assert(!acharImdb(lote, n, "tt905"));
  }

  /* ---- Corte por lote: episodios duplicados da mesma obra nao podem esconder a vaga 40 ---- */
  {
    WsPullItem ws[41] = {0};
    int i;
    for (i = 0; i < 2; i++) {
      snprintf(ws[i].tipo, sizeof ws[i].tipo, "series");
      snprintf(ws[i].metaId, sizeof ws[i].metaId, "tt9100");
      snprintf(ws[i].videoId, sizeof ws[i].videoId, "tt9100:1:%d", 2 - i);
      ws[i].temSeason = 1; ws[i].season = 1; ws[i].episode = 2 - i;
      ws[i].temPct = 1; ws[i].progressPercent = 35.0 + i;
      ws[i].atS = 1780001000LL - i;
    }
    for (i = 2; i < 40; i++) {
      snprintf(ws[i].tipo, sizeof ws[i].tipo, "movie");
      snprintf(ws[i].metaId, sizeof ws[i].metaId, "tt92%02d", i);
      snprintf(ws[i].videoId, sizeof ws[i].videoId, "tt92%02d", i);
      ws[i].temPct = 1; ws[i].progressPercent = 20.0 + (i % 40);
      ws[i].atS = 1780001000LL - i;
    }
    snprintf(ws[40].tipo, sizeof ws[40].tipo, "movie");
    snprintf(ws[40].metaId, sizeof ws[40].metaId, "tt9400");
    snprintf(ws[40].videoId, sizeof ws[40].videoId, "tt9400");
    ws[40].temPct = 1; ws[40].progressPercent = 44.0;
    ws[40].atS = 1780001000LL - 40;

    ws_cw_stub_reset();
    ws_cw_stub_set(ws, 41);
    traktLigado = 0;
    simklLigado = 0;
    fonteTeste = AJ_CWF_AMBAS;
    n = montarContinuar(lote, CONT_MAX);
    assert(acharImdb(lote, n, "tt9400"));
  }

  puts("watchstate_cw: pontos 3, 4, 5 e corte ok");
  return 0;
}
