// "TIRAR DE CONTINUAR ASSISTINDO" SAI NA HORA E NAO VOLTA COM O REMOTO VELHO.
//
// Pedido do dono (22/09): "na samsung o remove watching nao ta atualizando a
// fila na hora". Duas metades, uma por binario (ver tests/cwremover.sh):
//
//   ESTE ARQUIVO — a fileira PUBLICADA e a refacao. descoberta.c inteiro entra
//   por #include (como tests/cateps.c), com catalogo.c e progresso.c DE
//   VERDADE; so a rede e duble: um "Trakt" falso cujo /sync/playback o teste
//   controla, com o paused_at que quiser.
//     1. remover -> a janela "continue_watching" publicada nao tem mais o
//        item, as outras fileiras nao mudam de conteudo e cat_revisao sobe
//        (sem ela a home do guarda curto nao remonta; tests/cwremover_home.c);
//     2. uma refacao que recebe do Trakt o item com paused_at MAIS VELHO que a
//        remocao (o DELETE ainda nao chegou la) nao o traz de volta;
//     3. idem para a refacao que montou ANTES da remocao e publica DEPOIS
//        (fio em voo) e para o ciclo completo (cat_definir_tudo);
//     4. o retrato da ultima montagem (desc_remontar_fileiras, a cada sync)
//        nao devolve a janela velha;
//     5. com paused_at MAIS NOVO (assistiu de novo em outro aparelho) ele
//        volta — e tambem quando o registro novo e LOCAL.
//
//   bash tests/cwremover.sh
// Duples do estado da home (merge do Codex): sem snapshot valido aqui, que e
// o caso de um primeiro arranque — a remocao e o que este teste cobra.
#include "../src/homeestado.h"
unsigned homeestado_geracao(void) { return 1; }
unsigned recomenda_geracao(void) { return 1; }
int homeestado_contexto_valido(void) { return 0; }
int homeestado_tem_fileira(const char *chave) { (void)chave; return 0; }
int homeestado_ordem_fileira(const char *chave) { (void)chave; return -1; }
int homeestado_salvar_se_geracao(const CatFileira *fils, int n, unsigned g) { (void)fils; (void)n; (void)g; return 1; }
int homeestado_identidade_geracao(unsigned g, char *dono, unsigned tamDono, int *perfil) {
  (void)g; if (dono && tamDono) dono[0] = 0; if (perfil) *perfil = 0; return 0; }
int arte_reserva_episodios(const char *imdb, const char *corpo) { (void)imdb; (void)corpo; return 0; }

int ajustes_social(void) { return 1; }
int ajustes_hist_conta(void) { return 1; }
int ajustes_busca_cinemeta(void) { return 1; }
int ajustes_busca_nuvio(void) { return 0; }   // #311: Primeiro (padrao)
int ajustes_ocultar_filmes_vistos(void) { return 0; }    // #366: descoberta.c le o ajuste
#include "../src/descoberta.c"
Uint32 SDL_GetTicks(void) { return 0; }
#include <assert.h>
#include <stdio.h>
#include <unistd.h>
#define NV_TEST_SERVIDORES_APENAS
#include "jellyfin_stub.inc"

// --- DUBLES: so fazem descoberta.c linkar (o conjunto de tests/cateps.c) -----
int         ajustes_idioma_ingles(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int   ajustes_cw_ordem(void)               { return 0; }   // Padrao (issue #127)
int   ajustes_cw_concluido(void)           { return 90; }  // Percentual assistido de fabrica
int   ajustes_cw_minimo(void)             { return 1; }
int   ajustes_cw_mostrar_nao_exibidos(void) { return 1; }
int   ajustes_cw_proximo(void) { return 1; }
const char *i18n(const char *s)         { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void)             { return ""; }
const char *sessao_usuario(void)        { return ""; }
int         perfis_ativo(void)          { return 1; }
// A conta nao esta ligada nesta fixture: sessao fixa 0 (tests/stub_perfisessao.h).
#include "stub_perfisessao.h"
// Fronteiras opcionais de descoberta.c: sem retrato da lista a poda e adiada,
// nunca fabricada; a poda de catalogos nao existe nesta fixture.
int addons_copiar_identidades(AddonIdentidade *saida, int max, unsigned versao, int perfil) {
  (void)saida; (void)max; (void)versao; (void)perfil; return -1;
}
int addons_travar_lista(unsigned versao, int perfil) { (void)versao; (void)perfil; return 0; }
void addons_destravar_lista(void) {}
int fil_podar_catalogos_de(const char *const *ids, const char *const *bases, int n,
                           int perfil, unsigned versao) {
  (void)ids; (void)bases; (void)n; (void)perfil; (void)versao; return 0;
}
char *dados_ler(const char *nome)                 { (void)nome; return NULL; }
int   dados_gravar(const char *nome, const char *c) { (void)nome; (void)c; return 1; }
int   dados_apagar(const char *nome)              { (void)nome; return 1; }
void  SDL_Delay(Uint32 ms)                 { usleep(ms * 1000); }
int   ajustes_cw_fonte(void)               { return 0; }   // AJ_CWF_AMBAS
int   ajustes_tmdb_ligado(void)            { return 0; }
int   ajustes_tmdb_basico(void)            { return 0; }
int   ajustes_meta_externo(void)           { return 0; }
int   ajustes_meta_so_cinemeta(void)        { return 0; }
int   ajustes_fundo_addon(void)            { return 0; }
int   ajustes_logo_addon(void)             { return 0; }
int   addons_aceita_id(int i, const char *t, const char *id) { (void)i; (void)t; (void)id; return -1; }
int   ajustes_tmdb_arte(void)              { return 0; }
int   ajustes_tmdb_elenco(void)            { return 0; }
int   ajustes_tmdb_cw(void)                { return 0; }
const char *ajustes_tmdb_idioma(void)      { return "pt-BR"; }
const char *ajustes_tmdb_chave(void)       { return ""; }
void  fil_gravar_registro(void)            { }
int   fil_lista_e_deste_perfil(int p)       { (void)p; return 1; }
unsigned fil_perfil_geracao(void)          { return 0; }
FilPassada fil_passada_ler(void)          { FilPassada p = {0, 0}; return p; }
int   fil_passada_valida(const FilPassada *p) { (void)p; return 1; }
void  fil_registrar_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k, int n) { (void)p; (void)c; (void)t; (void)a; (void)k; (void)n; }
void  fil_registrar_se_couber_de(const FilPassada *p, const char *c, const char *t, const char *a, const char *k) { (void)p; (void)c; (void)t; (void)a; (void)k; }
int   fil_podar_catalogos(const char *const *ids, const char *const *bases, int n,
                          int perfilDaLista) {
  (void)ids; (void)bases; (void)n; (void)perfilDaLista; return 0; }
int fil_marcar_declaradas(const char *const *chaves, int n, int perfilDaLista) { (void)chaves; (void)n; (void)perfilDaLista; return 0; }
int fil_marcar_sem_addon(const char *const *ids, const char *const *bases, const int *ativos, int n, int perfilDaLista) {
  (void)ids; (void)bases; (void)ativos; (void)n; (void)perfilDaLista; return 0;
}
int   fil_addon_novo(const char *id, const char *base) { (void)id; (void)base; return 0; }
int   addons_perfil_da_lista(void)         { return 0; }
int addons_base_desligada(const char *b) { (void)b; return 0; }   // 203-desligados
int   addons_ativo(int i)                  { (void)i; return 1; }
int   fil_limite(void)                     { return 16; }
int   fil_oculta(const char *c)            { (void)c; return 0; }
int   fil_adicionada_na_tv(const char *c) { (void)c; return 0; }
int   fil_estado_chave(const char *c) { (void)c; return -1; }
const char *fil_hero_fonte(void) { return ""; }
// Dubles da escolha da cota (#126): nada escolhido na TV, e o registro dos
// catalogos fora da cota nao interessa a este teste.
int fil_escolhida(const char *c) { (void)c; return -1; }
int fil_migrar_197(const char *const *c, int n) { (void)c; (void)n; return 0; }
void fil_registrar_se_couber(const char *c, const char *t, const char *a,
                             const char *tp) { (void)c; (void)t; (void)a; (void)tp; }
void  fil_registrar(const char *c, const char *t, const char *a,
                    const char *tp, int itens) {
  (void)c; (void)t; (void)a; (void)tp; (void)itens;
}
// Contexto em partes (homeestado.h, 1.4.5): constante aqui, entao nada muda
// no meio da montagem e o fim dela segue o caminho de sempre.
void homeestado_contexto(HomeContexto *c) { *c = (HomeContexto){0}; c->perfil = 1; }
int homeestado_mudancas(const HomeContexto *a, const HomeContexto *b) { (void)a; (void)b; return 0; }
const char *homeestado_mudancas_texto(int m, char *b, unsigned t) { (void)m; if (b && t) b[0] = 0; return b; }
int   fil_tem_ordem(void)                  { return 0; }
int   fil_unir(const char *const *c, int n, int *s, int m) {
  int i; (void)c; for (i = 0; i < n && i < m; i++) s[i] = i; return i;
}
void  marco(const char *n)                 { (void)n; }
int   simkl_ativo(void)                    { return 0; }
int   simkl_continuar(CatItem *s, int m)   { (void)s; (void)m; return 0; }
int   simkl_e_a_seguir(const char *id)     { (void)id; return 0; }
int   simkl_plantowatch(CatItem *s, int m) { (void)s; (void)m; return 0; }
int   ajustes_salvos_no_simkl(void)        { return 0; }
int   trakt_enfeitar_lote(CatItem *s, int n) { (void)s; return n; }
int   trakt_lista(const char *q, CatItem *s, int m) { (void)q; (void)s; (void)m; return 0; }
int   trakt_lista_cresc(const char *q, CatItem **s, int m) { (void)q; (void)s; (void)m; return 0; }
// O servico social proprio (recomenda.c) fica fora deste teste: a uniao e so o que o Trakt trouxe.
int   recomenda_social_mesclar(CatItem *i, int nTrakt, int max) { (void)i; (void)max; return nTrakt; }
// As variantes de sessao validam a identidade e delegam ao duble acima.
int recomenda_social_mesclar_sessao(CatItem *i, int nTrakt, int max, uint64_t s) {
  return perfis_sessao_atual(s) ? recomenda_social_mesclar(i, nTrakt, max) : 0;
}
int trakt_enfeitar_lote_sessao(CatItem *s, int n, uint64_t sessao) {
  return perfis_sessao_atual(sessao) ? trakt_enfeitar_lote(s, n) : 0;
}
int   trakt_social(CatItem *s, int m)      { (void)s; (void)m; return 0; }
int   trakt_e_a_seguir(const char *id)     { (void)id; return 0; }
int   trakt_progresso_ocultar(const char *i, int o) { (void)i; (void)o; return 0; }
// "A seguir" da conta (#199): sem vistos aqui, e com o Trakt "no ar" o caminho
// nem roda. So para linkar.
int   trakt_ativo(void)                    { return 1; }
int   ajustes_cw_do_episodio_mais_alto(void) { return 1; }
int   contalib_sementes_a_seguir(ContaSemente *s, int m, int a) { (void)s; (void)m; (void)a; return 0; }
const char *nuvem_trakt_cliente(void)      { return ""; }
void addons_lista_travar(void) {}
void addons_lista_destravar(void) {}
int   addons_n(void)                       { return 0; }
const char *addons_base(int i)             { (void)i; return ""; }
const char *addons_id_manifesto(int i)     { (void)i; return ""; }
const char *addons_nome(int i)             { (void)i; return "addon"; }
unsigned addons_versao(void)               { return 1; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
void  addons_manifesto_lido(int i, const char *corpo) { (void)i; (void)corpo; }
char *rede_baixar(const char *u, int t)    { (void)u; (void)t; return NULL; }
char *rede_baixar_com(const char *u, int t, const char *const *c) {
  (void)c; return rede_baixar(u, t); }
int   arte_reserva_registrar(const char *url, const char *imdb, int poster) {
  (void)url; (void)imdb; (void)poster; return 1; }

// --- O "TRAKT" FALSO ---------------------------------------------------------
// /sync/playback: tres filmes pausados. O teste mexe no paused_at de tt2.
static long long pausadoTt2 = 900000;
static int nFalsos = 3;   // o 6. teste (#205) acrescenta tt4 no meio de uma montagem
int trakt_continuar(CatItem *s, int m) {
  static const char *ids[4] = { "tt1", "tt2", "tt3", "tt4" };
  int i;
  for (i = 0; i < nFalsos && i < m; i++) {
    memset(&s[i], 0, sizeof s[i]);
    snprintf(s[i].imdb, sizeof s[i].imdb, "%s", ids[i]);
    snprintf(s[i].titulo, sizeof s[i].titulo, "Filme %s", ids[i]);
    snprintf(s[i].tipo, sizeof s[i].tipo, "movie");
    s[i].progresso = 40;
    s[i].retomadoMs = i == 1 ? pausadoTt2 : 900000 - i;
  }
  return i;
}
int trakt_cw_concluiu(const char *id, long long ms) { (void)id; (void)ms; return 0; }
int   trakt_continuar_falhou(void)        { return 0; }

static long long agora = 1000000;
static long long relogioTeste(void) { return agora; }

// --- O QUE O TESTE OLHA ------------------------------------------------------
static const CatFileira *fileiraPorChave(const char *chave) {
  int r;
  for (r = 0; r < cat_n_fileiras(); r++)
    if (!strcmp(cat_fileira(r)->chave, chave)) return cat_fileira(r);
  return NULL;
}
static int naContinuar(const char *imdb) {
  const CatFileira *f = fileiraPorChave("continue_watching");
  int i;
  if (!f) return 0;
  for (i = 0; i < f->n; i++)
    if (!strcmp(cat_item(f->ini + i)->imdb, imdb)) return 1;
  return 0;
}
static int nContinuar(void) {
  const CatFileira *f = fileiraPorChave("continue_watching");
  return f ? f->n : 0;
}
// A fileira de baixo tem de continuar mostrando OS MESMOS titulos: e o titulo
// que a pessoa ve, nao o indice.
static void conferirLista(void) {
  const CatFileira *f = fileiraPorChave("lista");
  assert(f && f->n == 2);
  assert(!strcmp(cat_item(f->ini)->imdb, "tt90"));
  assert(!strcmp(cat_item(f->ini + 1)->imdb, "tt91"));
}

// Publica como montar() publica: a fileira de retomada em ini=0 e uma fileira
// de catalogo depois dela. Guarda o retrato em filsMontadas, como montar().
static void cicloCompleto(void) {
  CatItem lote[CONT_MAX + 2];
  int nc = montarContinuar(lote, CONT_MAX);
  memset(&lote[nc], 0, sizeof lote[0] * 2);
  snprintf(lote[nc].imdb, sizeof lote[nc].imdb, "tt90");
  snprintf(lote[nc + 1].imdb, sizeof lote[nc + 1].imdb, "tt91");
  memset(filsMontadas, 0, sizeof filsMontadas[0] * 2);
  snprintf(filsMontadas[0].chave, sizeof filsMontadas[0].chave, "continue_watching");
  filsMontadas[0].ini = 0; filsMontadas[0].n = nc;
  snprintf(filsMontadas[1].chave, sizeof filsMontadas[1].chave, "lista");
  snprintf(filsMontadas[1].base, sizeof filsMontadas[1].base, "https://addon.invalid");
  snprintf(filsMontadas[1].catId, sizeof filsMontadas[1].catId, "top");
  filsMontadas[1].ini = nc; filsMontadas[1].n = 2;
  nFileirasMontadas = 2;
  cat_definir_tudo(lote, nc + 2, filsMontadas, 2);
}

// Os tres passos de ctxmenu.c.
static int adiar(const char *imdb, CatItem *salvo, long long *volta) {
  int pos = desc_continuar_copiar(imdb, salvo);
  *volta = prog_adiar_continuar(imdb, pos >= 0 ? salvo->retomadoMs : 0);
  assert(*volta);
  cat_tirar_continuar(imdb);
  return pos;
}

int main(void) {
  unsigned rev;
  prog_definir_relogio(relogioTeste);

  cicloCompleto();
  assert(nContinuar() == 3 && naContinuar("tt2"));
  conferirLista();

  // 1. REMOVER: a fileira publicada ja nao tem o item, no mesmo passo.
  rev = cat_revisao();
  assert(desc_tirar_continuar("tt2", 0, 0) == 1);
  assert(!naContinuar("tt2"));
  assert(nContinuar() == 2 && naContinuar("tt1") && naContinuar("tt3"));
  conferirLista();
  assert(cat_revisao() != rev);
  puts("ok  remover tira o card da fileira publicada e sobe a revisao");

  // 2. REFACAO com o Trakt ainda devolvendo tt2, paused_at de ANTES da
  //    remocao (900000 < 1000000): nao volta.
  agora = 1000500;
  fioContinuar(NULL);
  assert(!naContinuar("tt2") && nContinuar() == 2);
  conferirLista();
  puts("ok  refacao com paused_at mais velho que a remocao nao traz de volta");

  // 3a. FIO EM VOO: montou antes da remocao (tt2 no lote), publica depois.
  { CatItem lote[CONT_MAX]; int k;
    memset(lote, 0, sizeof lote);
    for (k = 0; k < 3; k++) {
      snprintf(lote[k].imdb, sizeof lote[k].imdb, "tt%d", k + 1);
      lote[k].progresso = 40; lote[k].retomadoMs = 900000 - k;
    }
    cat_trocar_continuar(lote, 3);
    assert(!naContinuar("tt2") && nContinuar() == 2);
    conferirLista(); }
  // 3b. CICLO COMPLETO que montou a fileira antes e publica depois.
  { CatItem lote[5]; CatFileira fs[2]; int k;
    memset(lote, 0, sizeof lote); memset(fs, 0, sizeof fs);
    for (k = 0; k < 3; k++) {
      snprintf(lote[k].imdb, sizeof lote[k].imdb, "tt%d", k + 1);
      lote[k].progresso = 40; lote[k].retomadoMs = 900000 - k;
    }
    snprintf(lote[3].imdb, sizeof lote[3].imdb, "tt90");
    snprintf(lote[4].imdb, sizeof lote[4].imdb, "tt91");
    snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = 3;
    snprintf(fs[1].chave, sizeof fs[1].chave, "lista"); fs[1].ini = 3; fs[1].n = 2;
    cat_definir_tudo(lote, 5, fs, 2);
    assert(!naContinuar("tt2") && nContinuar() == 2);
    conferirLista(); }
  puts("ok  publicacao montada antes da remocao (refacao e ciclo) nao traz de volta");

  // 4. O RETRATO DA MONTAGEM (desc_remontar_fileiras roda a cada sync) e o
  //    de ANTES: continue_watching n=3 e "lista" em ini=3. cat_trocar_continuar
  //    e a remocao deslocaram as janelas publicadas sem tocar filsMontadas;
  //    republicar o retrato poria "lista" um titulo adiante e a retomada com
  //    o primeiro da lista dentro. A janela publicada vence.
  cicloCompleto();                 // retrato novo ja sem tt2 (n=2)
  filsMontadas[0].n = 3;           // o retrato velho de antes da remocao
  filsMontadas[1].ini = 3;
  desc_remontar_fileiras();
  assert(!naContinuar("tt2") && nContinuar() == 2);
  conferirLista();
  puts("ok  remontar sem rede nao devolve a janela velha");

  // 5a. ASSISTIU DE NOVO EM OUTRO APARELHO: paused_at depois da remocao.
  pausadoTt2 = 1000200;
  agora = 1000800;
  fioContinuar(NULL);
  assert(naContinuar("tt2") && nContinuar() == 3);
  conferirLista();
  puts("ok  paused_at mais novo que a remocao traz de volta");

  // 5b. ASSISTIU DE NOVO AQUI: o Trakt ainda com o paused_at velho, mas o
  //     player gravou local depois da remocao.
  assert(desc_tirar_continuar("tt3", 0, 0) == 1 && !naContinuar("tt3"));
  agora = 1001000;
  fioContinuar(NULL);
  assert(!naContinuar("tt3"));
  agora = 1002000;
  assert(prog_gravar_local("tt3", 0, 0, 600.0, 6000.0, -1));
  fioContinuar(NULL);
  assert(naContinuar("tt3"));
  conferirLista();
  puts("ok  registro local mais novo que a remocao traz de volta");

  // 6. A REFACAO DO MEIO DA MONTAGEM FICA (#205). montar() calcula a fileira
  //    no comeco e publica segundos depois; no meio, o sync trouxe tt4 e a
  //    refacao o publicou. A publicacao de montar() nao pode devolver a
  //    lista velha (na Q80A: 5 "a seguir" viravam 1 ate a refacao seguinte).
  { CatItem lote[CONT_MAX + 2]; CatFileira fs[2]; int nc;
    agora = 1003000;
    nc = montarContinuar(lote, CONT_MAX);   // como montar(): o lote velho
    cwGerMontar = cwGer;
    assert(nc == 3);
    memset(&lote[nc], 0, sizeof lote[0] * 2);
    snprintf(lote[nc].imdb, sizeof lote[nc].imdb, "tt90");
    snprintf(lote[nc + 1].imdb, sizeof lote[nc + 1].imdb, "tt91");
    memset(fs, 0, sizeof fs);
    snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = nc;
    snprintf(fs[1].chave, sizeof fs[1].chave, "lista"); fs[1].ini = nc; fs[1].n = 2;
    nFalsos = 4;
    fioContinuar(NULL);                     // a refacao do meio
    assert(nContinuar() == 4 && naContinuar("tt4"));
    publicarMontagem(lote, nc + 2, fs, 2);  // o fim de montar(), lote velho
    assert(nContinuar() == 4 && naContinuar("tt4"));
    conferirLista();
    // E SEM REFACAO NO MEIO a lista de montar() vale: o ciclo novo calculou
    // depois da ultima refacao, entao ele e o mais novo.
    nFalsos = 3;
    nc = montarContinuar(lote, CONT_MAX);
    cwGerMontar = cwGer;
    memset(&lote[nc], 0, sizeof lote[0] * 2);
    snprintf(lote[nc].imdb, sizeof lote[nc].imdb, "tt90");
    snprintf(lote[nc + 1].imdb, sizeof lote[nc + 1].imdb, "tt91");
    fs[0].n = nc; fs[1].ini = nc;
    publicarMontagem(lote, nc + 2, fs, 2);
    assert(nContinuar() == 3 && !naContinuar("tt4"));
    conferirLista(); }
  puts("ok  refacao feita no meio da montagem nao e coberta pela publicacao do fim");

  // 7. ADIAR POR 7 DIAS: o card sai sem apagar o ponto, refacao e publicacao
  //    velha nao o trazem, e o Desfazer o poe no MESMO lugar.
  { CatItem salvo, lote[CONT_MAX + 2]; CatFileira fs[2];
    long long volta; int pos, i, nc; char antes[3][64];
    agora = 1004000;
    fioContinuar(NULL);
    assert(nContinuar() == 3);
    for (i = 0; i < 3; i++)
      snprintf(antes[i], sizeof antes[i], "%s", cat_item(fileiraPorChave("continue_watching")->ini + i)->imdb);
    pos = adiar(antes[1], &salvo, &volta);
    assert(pos == 1 && volta == agora + PROG_ADIAR_MS && !strcmp(salvo.imdb, antes[1]));
    assert(!naContinuar(antes[1]) && nContinuar() == 2);
    conferirLista();
    fioContinuar(NULL);
    assert(!naContinuar(antes[1]) && nContinuar() == 2);
    // Publicacao que montou antes de adiar (ou o cache de arranque).
    nc = cat_copiar_fileira("continue_watching", lote, CONT_MAX, NULL);
    lote[nc] = salvo;
    memset(&lote[nc + 1], 0, sizeof lote[0] * 2);
    snprintf(lote[nc + 1].imdb, sizeof lote[0].imdb, "tt90");
    snprintf(lote[nc + 2].imdb, sizeof lote[0].imdb, "tt91");
    memset(fs, 0, sizeof fs);
    snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = nc + 1;
    snprintf(fs[1].chave, sizeof fs[1].chave, "lista"); fs[1].ini = nc + 1; fs[1].n = 2;
    cat_definir_tudo(lote, nc + 3, fs, 2);
    assert(!naContinuar(antes[1]) && nContinuar() == 2);
    conferirLista();
    prog_adiar_desfazer(salvo.imdb);
    desc_continuar_repor(&salvo, pos);
    assert(nContinuar() == 3);
    for (i = 0; i < 3; i++)
      assert(!strcmp(cat_item(fileiraPorChave("continue_watching")->ini + i)->imdb, antes[i]));
    assert(cat_item(fileiraPorChave("continue_watching")->ini + 1)->progresso == salvo.progresso);
    conferirLista();
    // O UNICO DA FILEIRA: ela some, e o Desfazer a recria.
    for (i = 0; i < 3; i++) pos = adiar(antes[i], &salvo, &volta);
    assert(!fileiraPorChave("continue_watching") && pos == 0);
    prog_adiar_desfazer(salvo.imdb);
    desc_continuar_repor(&salvo, pos);
    assert(nContinuar() == 1 && naContinuar(antes[2]));
    conferirLista(); }
  puts("ok  adiar por 7 dias tira o card, segura a refacao e o desfazer repoe no lugar");

  // 8. PONTO SO REMOTO: adiar nao apaga o "Retomar" da copia em outra fileira,
  //    nem depois de um lote novo (reabrir o app).
  { CatItem lote[2], salvo; CatFileira fs[2]; ProgAdiado p; long long volta; int volta2;
    memset(lote, 0, sizeof lote); memset(fs, 0, sizeof fs);
    for (volta2 = 0; volta2 < 2; volta2++) {
      snprintf(lote[volta2].imdb, sizeof lote[0].imdb, "tt7777");
      snprintf(lote[volta2].tipo, sizeof lote[0].tipo, "movie");
    }
    lote[0].progresso = 40; lote[0].restanteMin = 70; lote[0].retomadoMs = agora - 1000;
    snprintf(fs[0].chave, sizeof fs[0].chave, "continue_watching"); fs[0].n = 1;
    snprintf(fs[1].chave, sizeof fs[1].chave, "lista"); fs[1].ini = 1; fs[1].n = 1;
    cat_definir_tudo(lote, 2, fs, 2);
    assert(cat_item(fileiraPorChave("lista")->ini)->progresso == 40);
    adiar("tt7777", &salvo, &volta);
    memset(&p, 0, sizeof p);
    p.pct = salvo.progresso; p.restanteMin = salvo.restanteMin; p.pontoMs = salvo.retomadoMs;
    prog_adiar_guardar("tt7777", &p);   // a releitura do disco e do cwadiado.c
    lote[0] = lote[1];
    lote[0].progresso = 40; lote[0].restanteMin = 70; lote[0].retomadoMs = agora - 1000;
    // O lote do arranque: com o card remoto ainda na fileira, e sem ele.
    cat_definir_tudo(lote, 2, fs, 2);
    assert(!naContinuar("tt7777"));
    assert(cat_item(fileiraPorChave("lista")->ini)->progresso == 40);
    cat_definir_tudo(&lote[1], 1, (fs[1].ini = 0, &fs[1]), 1);
    assert(cat_item(fileiraPorChave("lista")->ini)->progresso == 40);
    assert(cat_item(fileiraPorChave("lista")->ini)->restanteMin == 70);
    // "Tirar" depois: o ponto guardado nao ressuscita.
    prog_marcar_removido("tt7777");
    cat_definir_tudo(&lote[1], 1, &fs[1], 1);
    assert(cat_item(fileiraPorChave("lista")->ini)->progresso == 0); }
  puts("ok  adiar ponto so remoto: a copia segue com o Retomar");

  puts("cwremover: tudo ok");
  return 0;
}
