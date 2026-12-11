// O DIARIO (diario.c) sozinho: fusao das fontes na janela de 6 h, rever,
// nota/flags/tags, consultas por titulo/periodo/lista, ouvintes, arquivo por
// perfil e o CSV do Letterboxd. Disco e perfil sao trocados por dubles.
#include "diario.h"
#include "sha256.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <pthread.h>
#include <stdatomic.h>

// Teto de desempenho do lote grande: sem instrumento ele prova O(n log n);
// sob sanitizador o custo instrumentado e ~15x, entao o teto vira trava de
// regressao grosseira (um O(n^2) estouraria mesmo assim, por ordens de grandeza).
#ifndef __has_feature
#define __has_feature(x) 0
#endif
#if defined(__SANITIZE_ADDRESS__) || defined(__SANITIZE_THREAD__) || \
    __has_feature(address_sanitizer) || \
    __has_feature(undefined_behavior_sanitizer) || \
    __has_feature(thread_sanitizer)
#define DIARIO_TETO_LOTE_S 20.0
#else
#define DIARIO_TETO_LOTE_S 1.0
#endif
static pthread_t renderThread;
static _Atomic int slowWrites, workerWrite;


static void nomeDiarioDonoArq(const char *conta, int perfil, char *out, size_t tam) {
  Sha sh;
  unsigned char resumo[32], hx[65];
  sha_ini(&sh);
  sha_add(&sh, (const unsigned char *)conta, (unsigned long)strlen(conta));
  sha_fim(&sh, resumo);
  hex(resumo, 32, (char *)hx);
  snprintf(out, tam, "diario-u%s-p%d.txt", hx, perfil);
}
// ---- dubles de dados.c e perfis.c
static char pasta[256];
static int perfilAtivo = 1;
int perfis_ativo(void) { return perfilAtivo; }
char *dados_ler(const char *nome) {
  char c[512]; FILE *f; long n; char *b;
  snprintf(c, sizeof c, "%s/%s", pasta, nome);
  f = fopen(c, "rb"); if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  b = malloc((size_t)n + 1); fread(b, 1, (size_t)n, f); b[n] = 0; fclose(f);
  return b;
}
static int falharDel, falharPendDepoisDaPrimeira, pendGravacoes;
int dados_gravar(const char *nome, const char *conteudo) {
  char c[512]; FILE *f;
  if (falharDel && !strncmp(nome, "diario-del", 10)) return 0;
  if (!strncmp(nome, "diario-pend", 11) && falharPendDepoisDaPrimeira && pendGravacoes++ > 0) return 0;
  if (atomic_load(&slowWrites)) {
    assert(!pthread_equal(pthread_self(), renderThread));
    atomic_store(&workerWrite, 1);
    usleep(200000);
  }
  snprintf(c, sizeof c, "%s/%s", pasta, nome);
  f = fopen(c, "wb"); if (!f) return 0;
  fputs(conteudo, f); fclose(f); return 1;
}
int dados_apagar(const char *nome) {
  char c[512];
  snprintf(c, sizeof c, "%s/%s", pasta, nome);
  remove(c);
  return 1;
}
extern long long diario_relogio_teste;
int diario_nuvem_lote(int perfil, DiarioEntrada *v, int max);
void diario_nuvem_confirmar(int perfil, const DiarioEntrada *v, int n);

static DiarioEntrada ent(const char *id, char orig, long long q) {
  DiarioEntrada e; memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "%s", id); e.origem = orig; e.quando = q; e.hora = -1;
  return e;
}

static int evs[8], evN;
static void ouvinte(int perfil, int ev, const DiarioEntrada *e, void *ctx) {
  (void)perfil; (void)e; (*(int *)ctx)++;
  if (ev >= 1 && ev <= 4) evs[ev]++;
  evN++;
}

static int conta(const DiarioEntrada *e, void *c) { (void)e; (*(int *)c)++; return 1; }

int main(void) {
  const long long T0 = 1790000000LL;   // out/2026
  char linha[512];
  DiarioEntrada e, v[16];
  DiarioTitulo t;
  int n, t2, e2, ctx = 0;
  long long q;

  snprintf(pasta, sizeof pasta, "%s/nuvio-diario-teste-%d",
           getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp", (int)getpid());
  snprintf(linha, sizeof linha, "rm -rf '%s' && mkdir -p '%s'", pasta, pasta);
  assert(system(linha) == 0);
  diario_relogio_teste = T0 + 100000;
  diario_iniciar();
  assert(diario_ouvir(ouvinte, &ctx));

  // separar id
  { char id[32]; diario_separar_id("tt123:2:5", id, sizeof id, &t2, &e2);
    assert(!strcmp(id, "tt123") && t2 == 2 && e2 == 5);
    diario_separar_id("kitsu:44:1:3", id, sizeof id, &t2, &e2);
    assert(!strcmp(id, "kitsu:44") && t2 == 1 && e2 == 3);
    diario_separar_id("tmdb:99", id, sizeof id, &t2, &e2);
    assert(!strcmp(id, "tmdb:99") && t2 == 0 && e2 == 0); }

  // regras puras
  assert(diario_nota_da_reacao(1) == 8 && diario_nota_da_reacao(0) == 5 && diario_nota_da_reacao(-1) == 2);
  assert(diario_regra_confianca('p') > diario_regra_confianca('t'));
  assert(diario_regra_confianca('t') > diario_regra_confianca('c'));
  assert(diario_regra_confianca('c') > diario_regra_confianca('l'));

  // 1. FUSAO: conta (c) e player (p) do mesmo filme em 2 h = uma vez; o player manda.
  e = ent("tt0001", 'c', T0); e.flags = DIARIO_F_DATA_APROX; e.nota10 = 7;
  assert(diario_adicionar(0, &e) == 1);
  e = ent("tt0001", 'p', T0 + 7200); e.seg = 5400; e.hora = 5 * 24 + 22; e.cor = 0x112233;
  assert(diario_adicionar(0, &e) == 0);
  assert(diario_n(0) == 1);
  assert(diario_entrada(0, 0, &e));
  assert(e.origem == 'p' && e.quando == T0 + 7200 && e.seg == 5400 && e.nota10 == 7);
  assert(!(e.flags & DIARIO_F_DATA_APROX) && e.cor == 0x112233 && e.hora == 5 * 24 + 22);
  // Trakt depois (menos confiavel) nao tira a data do player.
  e = ent("tt0001", 't', T0 + 3600);
  assert(diario_adicionar(0, &e) == 0);
  assert(diario_entrada(0, 0, &e) && e.origem == 'p' && e.quando == T0 + 7200);

  // 2. REVER: 7 h depois e outra vez.
  e = ent("tt0001", 'p', T0 + 7200 + DIARIO_JANELA_S + 1);
  assert(diario_adicionar(0, &e) == 1);
  assert(diario_n(0) == 2);
  assert(diario_entrada(0, 1, &e) && (e.flags & DIARIO_F_REVER));
  assert(diario_entrada(0, 0, &e) && !(e.flags & DIARIO_F_REVER));
  // Uma vez ANTERIOR chegando depois (import) vira a primeira; a outra vira rever.
  e = ent("tt0001", 'l', T0 - 86400 * 30);
  assert(diario_adicionar(0, &e) == 1);
  assert(diario_entrada(0, 0, &e) && e.quando == T0 - 86400 * 30 && !(e.flags & DIARIO_F_REVER));
  assert(diario_entrada(0, 1, &e) && (e.flags & DIARIO_F_REVER));
  assert(diario_titulo(0, "tt0001", &t) && t.vezes == 3 && t.nota10 == 7 && t.tipo == 'm');
  assert(t.primeiro == T0 - 86400 * 30);

  // 3. Episodios: id com :T:E e tipo serie.
  e = ent("tt0900:1:1", 'p', T0 + 1000); assert(diario_adicionar(0, &e) == 1);
  e = ent("tt0900:1:2", 'p', T0 + 4000); assert(diario_adicionar(0, &e) == 1);
  e = ent("tt0900", 'c', T0 + 5000); e.temporada = 2; e.episodio = 1; assert(diario_adicionar(0, &e) == 1);
  assert(diario_titulo(0, "tt0900", &t) && t.tipo == 's' && t.episodios == 3);
  assert(diario_episodio(0, "tt0900", 1, 2, &q) == 1 && q == T0 + 4000);
  assert(diario_episodio(0, "tt0900", 1, 3, &q) == 0);
  assert(diario_ultimo_episodio(0, "tt0900:9:9", &t2, &e2, &q) && t2 == 2 && e2 == 1);
  assert(diario_por_titulo(0, "tt0900", NULL, 0) == 3);
  assert(diario_por_titulo(0, "tt0900", v, 2) == 3 && v[0].episodio == 1 && v[1].episodio == 2);

  // 4. Periodo e lista ("por pessoa").
  n = diario_por_periodo(0, T0, T0 + 6000, v, 16);
  assert(n == 3);   // tt0900 x3; o tt0001 foi para T0+7200 na fusao
  { const char *ids[] = { "tt0001", "tt7777", "tt0900" }; DiarioTitulo s[3];
    assert(diario_por_lista(0, ids, 3, s) == 2 && s[0].vezes == 3 && s[1].vezes == 0 && s[2].vezes == 3); }
  { DiarioFiltro f; memset(&f, 0, sizeof f); f.tipo = 's'; int c = 0;
    assert(diario_percorrer(0, &f, conta, &c) == 3 && c == 3);
    memset(&f, 0, sizeof f); f.comFlags = DIARIO_F_REVER; c = 0;
    assert(diario_percorrer(0, &f, conta, &c) == 2); }
  assert(diario_n_titulos(0) == 2);

  // 5. Nota, flags, tags, data, apagar.
  assert(diario_avaliar(0, "tt0001", 'm', 9));
  assert(diario_titulo(0, "tt0001", &t) && t.nota10 == 9);
  assert(!diario_avaliar(0, "tt5555", 'm', 6)); // nota sem reproducao nao cria visita
  assert(!diario_titulo(0, "tt5555", &t) && t.vezes == 0);
  assert(diario_n_titulos(0) == 2);
  assert(!diario_avaliar(0, "tt5555", 'm', 0));
  assert(!diario_titulo(0, "tt5555", &t) && t.vezes == 0);
  assert(diario_definir_flags(0, "tt0001", 0, 0, 0, DIARIO_F_CORACAO | DIARIO_F_REVER, 0));
  assert(diario_por_titulo(0, "tt0001", v, 16) == 3 && (v[2].flags & DIARIO_F_CORACAO));
  assert(v[2].flags & DIARIO_F_REVER);   // REVER nao e mexido por fora
  assert(diario_definir_tags(0, "tt0001", 0, 0, 0, (1u << DIARIO_TAG_CHOREI) | (1u << DIARIO_TAG_FINAL)));
  assert(!diario_definir_nota(0, "tt0001", 0, 0, 0, 11));
  assert(diario_definir_data(0, "tt0900", 2, 1, T0 + 5000, T0 + 9000));
  assert(diario_episodio(0, "tt0900", 2, 1, &q) == 1 && q == T0 + 9000);
  assert(!diario_apagar(0, "tt5555", 0, 0, 0));
  e = ent("tt5555", 'p', T0 + 30000);
  assert(diario_adicionar(0, &e) == 1);
  assert(diario_avaliar(0, "tt5555", 'm', 6));
  assert(diario_titulo(0, "tt5555", &t) && t.vezes == 1 && t.nota10 == 6);
  assert(diario_apagar(0, "tt5555", 0, 0, 0));

  // 5b. Achado 0005 — mudanca de data recusada NAO pode reaparecer no replay.
  // Ocorrencia com tombstone na data original: voltar para ela com a gravacao
  // do arquivo de deletados falhando faz a aplicacao falhar DEPOIS do journal
  // gravado. O contrato: recusa real (0) e o replay nao ressuscita a edicao.
  { long long relogioSalvo = diario_relogio_teste;
    long long A2 = T0 + 70000, B2 = T0 + 80000;
    DiarioEntrada x5 = ent("tt0005", 'p', A2); x5.temporada = 1; x5.episodio = 1;
    assert(diario_adicionar(0, &x5) == 1);
    assert(diario_apagar(0, "tt0005", 1, 1, A2) == 1);
    DiarioEntrada y5 = ent("tt0005", 'p', B2); y5.temporada = 1; y5.episodio = 1;
    assert(diario_adicionar(0, &y5) == 1);
    falharDel = 1;
    int r5 = diario_definir_data(0, "tt0005", 1, 1, B2, A2);
    falharDel = 0;
    assert(r5 == 0);   // cancelamento conseguiu: recusa limpa e real
    long long q5 = -1;
    assert(diario_episodio(0, "tt0005", 1, 1, &q5) == 1 && q5 == B2);   // visivel: ainda B
    for (int rp = 0; rp < 20; rp++) { diario_relogio_teste += 3600; diario_passo(); }
    q5 = -1;
    assert(diario_episodio(0, "tt0005", 1, 1, &q5) == 1 && q5 == B2);   // depois do replay: continua B

    // 5c. Falha tambem no cancelamento (journal nao regrava): a edicao e
    // duravel mas nao aplicada — nem recusa (0) nem fato consumado (1);
    // o contrato visivel e 2 (pendente), data antiga antes do replay,
    // data nova depois que o replay aplica.
    long long A3 = T0 + 90000, B3 = T0 + 99999;
    DiarioEntrada x6 = ent("tt0006", 'p', A3); x6.temporada = 1; x6.episodio = 1;
    assert(diario_adicionar(0, &x6) == 1);
    assert(diario_apagar(0, "tt0006", 1, 1, A3) == 1);
    DiarioEntrada y6 = ent("tt0006", 'p', B3); y6.temporada = 1; y6.episodio = 1;
    assert(diario_adicionar(0, &y6) == 1);
    falharDel = 1; falharPendDepoisDaPrimeira = 1; pendGravacoes = 0;
    int r6 = diario_definir_data(0, "tt0006", 1, 1, B3, A3);
    falharDel = 0; falharPendDepoisDaPrimeira = 0;
    assert(r6 == 2);   // pendente duravel — nem recusa nem alteracao consumada
    long long q6 = -1;
    assert(diario_episodio(0, "tt0006", 1, 1, &q6) == 1 && q6 == B3);   // visivel: ainda a antiga
    for (int rp = 0; rp < 20; rp++) { diario_relogio_teste += 3600; diario_passo(); }
    q6 = -1;
    assert(diario_episodio(0, "tt0006", 1, 1, &q6) == 1 && q6 == A3);   // replay aplica o que era duravel
    diario_relogio_teste = relogioSalvo;   // os avancos do replay sao locais ao cenario: sem deslocar a janela dos testes seguintes
  }

  // 5d. Pendencia anterior valida do MESMO episodio nao e apagada pelo
  // cancelamento exato: uma nota pendente em data distinta sobrevive a uma
  // mudanca de data recusada do mesmo episodio.
  { long long A4 = T0 + 110000, B4 = T0 + 120000;
    DiarioEntrada x7 = ent("tt0007", 'p', A4); x7.temporada = 1; x7.episodio = 1;
    assert(diario_adicionar(0, &x7) == 1);
    assert(diario_apagar(0, "tt0007", 1, 1, A4) == 1);
    DiarioEntrada y7 = ent("tt0007", 'p', B4); y7.temporada = 1; y7.episodio = 1;
    assert(diario_adicionar(0, &y7) == 1);
    assert(diario_definir_nota(0, "tt0007", 1, 1, B4, 8) == 1);   // pendencia valida (nota)
    falharDel = 1;
    int r7 = diario_definir_data(0, "tt0007", 1, 1, B4, A4);
    falharDel = 0;
    assert(r7 == 0);
    long long q7 = -1;
    assert(diario_episodio(0, "tt0007", 1, 1, &q7) == 1 && q7 == B4);
    DiarioEntrada v7[4];
    assert(diario_por_titulo(0, "tt0007", v7, 4) >= 1);
    assert(v7[0].nota10 == 8);   // a nota anterior sobreviveu ao cancelamento
    // remanescente 0005: a movida com pendencia anterior na chave de origem e
    // recusada ANTES do journal — a fusao irreversivel (que faria o cancelamento
    // apagar a edicao incorporada) nem chega a acontecer.
  }

  // 6. Sono PARCIAL nao conta como vez nem como episodio.
  e = ent("tt0900:3:1", 'p', T0 + 20000); e.flags = DIARIO_F_PARCIAL | DIARIO_F_DORMIU_SUS; e.dormiuSeg = 1500;
  assert(diario_adicionar(0, &e) == 1);
  assert(diario_episodio(0, "tt0900", 3, 1, NULL) == 0);
  assert(diario_ultimo_episodio(0, "tt0900", &t2, &e2, NULL) && t2 == 2);
  // ...ate a pessoa assistir de verdade dentro de 6 h: a vez completa ganha.
  e = ent("tt0900:3:1", 'p', T0 + 22000);
  assert(diario_adicionar(0, &e) == 0);
  assert(diario_episodio(0, "tt0900", 3, 1, NULL) == 1);
  assert(diario_por_titulo(0, "tt0900:3:1", NULL, 0) == 4);

  // 7. Ouvintes: so no diario_passo.
  ctx = 0; evN = 0; memset(evs, 0, sizeof evs);
  // O passo usa trylock: com o fio de flush no ar (lento sob sanitizador) ele
  // retorna sem despachar. gravar_agora faz join do flush — sincronizacao real.
  diario_gravar_agora();
  diario_passo();
  assert(ctx > 0 && evs[DIARIO_EV_NOVA] > 0 && evs[DIARIO_EV_APAGADA] == 1);
  ctx = 0; diario_passo(); assert(ctx == 0);

  // 8. Lote = um RECARREGADO.
  { DiarioEntrada lote[3]; unsigned g = diario_geracao(0);
    lote[0] = ent("tt2001", 'l', T0 - 1000); lote[0].flags = DIARIO_F_IMPORTADO; lote[0].nota10 = 10;
    lote[1] = ent("tt2002", 'l', T0 - 2000);
    lote[2] = ent("tt2001", 'l', T0 - 900);   // mesma vez do [0]
    assert(diario_adicionar_lote(0, lote, 3) == 2);
    assert(diario_geracao(0) != g);
    ctx = 0; memset(evs, 0, sizeof evs);
    diario_gravar_agora();   // join do flush: o passo nao pode ser engolido pelo trylock
    diario_passo();
    assert(evs[DIARIO_EV_RECARREGADO] == 1 && evs[DIARIO_EV_NOVA] == 0); }

  // 9. Perfis separados.
  perfilAtivo = 2;
  assert(diario_n(0) == 0 && diario_n(1) > 0);
  e = ent("tt0001", 'p', T0); e.comPerfis = 1; e.flags = DIARIO_F_JUNTOS;
  assert(diario_adicionar(0, &e) == 1);
  assert(diario_n(2) == 1);
  perfilAtivo = 1;

  // 10. Arquivo: grava, esquece, rele igual.
  { int n1 = diario_n(1), n2 = diario_n(2); DiarioEntrada a, b;
    assert(diario_entrada(1, 3, &a));
    diario_gravar_agora();
    diario_esquecer();
    assert(diario_n(1) == n1 && diario_n(2) == n2);
    assert(diario_entrada(1, 3, &b) && !memcmp(&a, &b, sizeof a)); }

  // 11. Linha e CSV.
  e = ent("tt0111161", 'p', T0); e.nota10 = 9; e.tmdb = 278; e.flags = DIARIO_F_REVER;
  e.tags = (1u << DIARIO_TAG_FINAL); e.tipo = 'm';
  assert(diario_linha(&e, linha, sizeof linha) > 0);
  { DiarioEntrada b; assert(diario_ler_linha(linha, &b) && !memcmp(&e, &b, sizeof e)); }
  assert(!diario_ler_linha("lixo", &e) && !diario_ler_linha("# x", &e));
  { char ruim[256]; size_t n = strlen(linha);
    memcpy(ruim, linha, n + 1);
    ruim[n - 1] = 0;                 // tira o LF e adiciona lixo depois dos 16 campos
    strcat(ruim, " lixo");
    assert(!diario_ler_linha(ruim, &e));
    memcpy(ruim, linha, n + 1);
    ruim[n - 1] = ' ';
    assert(!diario_ler_linha(ruim, &e)); }
  { DiarioEntrada ruimId = e;
    snprintf(ruimId.id, sizeof ruimId.id, "tt011\tcontrol");
    assert(diario_linha(&ruimId, linha, sizeof linha) == 0);
    assert(diario_adicionar(1, &ruimId) == -1); }
  e = ent("tt0111161", 'p', T0); e.nota10 = 9; e.tmdb = 278; e.flags = DIARIO_F_REVER;
  e.tags = (1u << DIARIO_TAG_FINAL);
  assert(diario_csv_letterboxd(&e, "Um \"Sonho\", de Liberdade", 1994, 1, linha, sizeof linha) > 0);
  assert(!strncmp(linha, "Title,Year,imdbID,tmdbID,WatchedDate,Rating10,Rewatch,Tags\n", 59));
  assert(strstr(linha, "\"Um \"\"Sonho\"\", de Liberdade\",1994,tt0111161,278,2026-"));
  assert(strstr(linha, ",9,true,ending\n"));

  // 12. Cofre: ligar marca tudo; confirmar limpa e grava em disco; editar marca de novo.
  diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
  assert(diario_nuvem_estado(1) == DIARIO_NUVEM_SIM);
  n = diario_nuvem_pendentes(1);
  // Remocoes locais agora deixam tombstone duravel (write-ahead) e entram
  // na conta de pendencias do cofre junto com as entradas.
  { DiarioEntrada ap[32]; int na = diario_nuvem_apagados(1, ap, 32);
    assert(n == diario_n(1) + na); }
  { DiarioEntrada lote[200]; int k = diario_nuvem_lote(1, lote, 200);
    diario_nuvem_confirmar(1, lote, k);
    DiarioEntrada ap[32]; int na = diario_nuvem_apagados(1, ap, 32);
    diario_nuvem_confirmar_apagados(1, ap, na); }
  assert(diario_nuvem_pendentes(1) == 0);
  // Sem editar mais nada: confirmar deve ter sujado a loja para gravar F_NUVEM limpa.
  diario_esquecer();
  assert(diario_nuvem_estado(1) == DIARIO_NUVEM_SIM && diario_nuvem_pendentes(1) == 0);
  assert(diario_definir_nota(1, "tt0001", 0, 0, 0, 4));
  assert(diario_nuvem_pendentes(1) == 1);
  diario_esquecer();
  assert(diario_nuvem_estado(1) == DIARIO_NUVEM_SIM && diario_nuvem_pendentes(1) == 1);
  { DiarioEntrada lote[200]; int k = diario_nuvem_lote(1, lote, 200);
    assert(k == 1);
    diario_nuvem_confirmar(1, lote, k); }
  assert(diario_nuvem_pendentes(1) == 0);

  // Restore da nuvem nao liga F_NUVEM (nem em entradas de rever recalculadas).
  { DiarioEntrada rest[2];
    rest[0] = ent("tt8001", 'p', T0 - 50000);
    rest[1] = ent("tt8001", 'p', T0 - 10000);
    assert(diario_adicionar_lote_nuvem(1, rest, 2, diario_dono_geracao()) == 2);
    assert(diario_nuvem_pendentes(1) == 0);
    assert(diario_por_titulo(1, "tt8001", v, 16) == 2 && (v[1].flags & DIARIO_F_REVER));
    diario_esquecer();
    assert(diario_nuvem_pendentes(1) == 0); }

  // 13. Teto.
  perfilAtivo = 3;
  { static DiarioEntrada muitos[DIARIO_MAX + 50]; int i;
    for (i = 0; i < DIARIO_MAX + 50; i++) { muitos[i] = ent("tt3000", 'p', T0 + (long long)i * DIARIO_JANELA_S * 2); }
    assert(diario_adicionar_lote(0, muitos, DIARIO_MAX + 50) == -1);
    assert(diario_n(0) == DIARIO_MAX);
    // Sem descarte silencioso: o excesso novo e recusado e a primeira entrada
    // continua visivel ate a pessoa apagar algo explicitamente.
    assert(diario_entrada(0, 0, &e) && e.quando == T0);
    assert(!(e.flags & DIARIO_F_REVER)); }

  // 14. Importacao grande do Trakt (mais nova primeiro, titulos distintos):
  // tem de ser O(n log n), nao O(n^2). 20 mil entradas em menos de 1 s.
  perfilAtivo = 4;
  { static DiarioEntrada muitos[DIARIO_MAX]; int i; clock_t c0 = clock();
    for (i = 0; i < DIARIO_MAX; i++) {
      char id[32]; snprintf(id, sizeof id, "tt%07d:%d:%d", i / 10, 1 + i % 3, 1 + i % 10);
      muitos[i] = ent(id, 't', T0 - (long long)i * 600);
    }
    diario_adicionar_lote(0, muitos, DIARIO_MAX);
    assert(diario_n(0) == DIARIO_MAX);
    assert(diario_n_titulos(0) == DIARIO_MAX / 10);
    assert((double)(clock() - c0) / CLOCKS_PER_SEC < DIARIO_TETO_LOTE_S); }
  perfilAtivo = 1;

  // Slow flash must not run serialization/writes on the render thread.
  renderThread = pthread_self();
  diario_relogio_teste += 10;
  atomic_store(&slowWrites, 1);
  diario_passo();
  for (int wait = 0; wait < 1000 && !atomic_load(&workerWrite); wait++) usleep(1000);
  assert(atomic_load(&workerWrite));
  diario_passo();
  atomic_store(&slowWrites, 0);
  diario_gravar_agora();

  // 16. Dono: o arquivo de outra conta nao e lido; a volta da conta reencontra.
  perfilAtivo = 1;
  { int n1;
    diario_dono("conta-a");
    e = ent("tt9001", 'p', T0); assert(diario_adicionar(0, &e) == 1);
    n1 = diario_n(0); assert(n1 == 1);
    diario_gravar_agora();
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    assert(diario_trakt_cursor(1, 123456, diario_dono_geracao()));
    { char cn[64], *cb;
      snprintf(cn, sizeof cn, "diario-trakt-%08x-p1.txt", diario_dono_hash());
      cb = dados_ler(cn);
      assert(cb && atoll(cb) == 123456);
      free(cb); }
    diario_dono("conta-b");
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO_PERGUNTADO);
    // Recusa local nao arma consentPendente.
    diario_nuvem_definir_local(1, DIARIO_NUVEM_NAO);
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO && !diario_nuvem_consent_pendente(1));
    diario_esquecer();
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO && !diario_nuvem_consent_pendente(1));
    // Definicao explicita arma consentPendente.
    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_definir(1, DIARIO_NUVEM_NAO);
    diario_esquecer();
    assert(diario_nuvem_estado(1) == DIARIO_NUVEM_NAO);
    assert(diario_nuvem_consent_pendente(1));
    assert(diario_n(0) == 0);
    // Mesmo sem ler o arquivo da conta A, a conta B pode gravar no mesmo
    // numero de perfil. Essa gravacao nao pode destruir o diario da conta A.
    e = ent("tt9002", 'p', T0 + 100);
    assert(diario_adicionar(0, &e) == 1);
    assert(diario_n(0) == 1);
    diario_gravar_agora();
    diario_dono("conta-a");
    assert(diario_n(0) == n1);
    assert(diario_por_titulo(1, "tt9001", v, 16) == 1);
    assert(diario_por_titulo(1, "tt9002", v, 16) == 0);
    diario_dono("conta-b");
    assert(diario_por_titulo(1, "tt9002", v, 16) == 1);
    assert(diario_por_titulo(1, "tt9001", v, 16) == 0);
    diario_dono(""); }

  // 16b. Arquivo unico anterior: decisao de produto e preservar sem importar
  // automaticamente, porque o formato antigo nao prova o dono. Mesmo um
  // cabecalho forte colado nesse nome nao e confiavel (colide com o formato).
  { char nome[96], *atual;
    diario_dono("mig-a");
    nomeDiarioDonoArq("mig-a", 7, nome, sizeof nome);
    e = ent("tt9107", 'p', T0 + 200);
    assert(diario_adicionar(7, &e) == 1);
    diario_gravar_agora();
    atual = dados_ler(nome);
    assert(atual != NULL);
    assert(dados_gravar("diario-p7.txt", atual));
    assert(dados_apagar(nome));
    diario_dono("mig-b");
    diario_dono("mig-a");
    assert(diario_por_titulo(7, "tt9107", v, 16) == 0);
    e = ent("tt9108", 'p', T0 + 201);
    assert(diario_adicionar(7, &e) == 1);
    diario_gravar_agora();
    { char *rele = dados_ler(nome);
      assert(rele != NULL);
      assert(strstr(rele, "tt9108") != NULL);
      assert(strstr(rele, "tt9107") == NULL);
      free(rele); }
    { FILE *f; char caminho[512];
      snprintf(caminho, sizeof caminho, "%s/diario-p7.txt", pasta);
      f = fopen(caminho, "rb");
      assert(f != NULL);
      fclose(f); }

    { const char *semCabecalho = strchr(atual, '\n');
      assert(semCabecalho != NULL);
      assert(dados_gravar("diario-p8.txt", semCabecalho + 1)); }
    diario_dono("mig-b");
    diario_dono("mig-a");
    assert(diario_n(8) == 0);
    { FILE *f; char caminho[512];
      snprintf(caminho, sizeof caminho, "%s/diario-p8.txt", pasta);
      f = fopen(caminho, "rb");
      assert(f != NULL);
      fclose(f); }
    free(atual);
    diario_dono(""); }

  // 17. Origem Simkl, cursor Simkl, tombstones (diario-del-*), apagar_nuvem e merge por campo.
  assert(diario_regra_confianca(DIARIO_ORIG_SIMKL) == 4);
  { DiarioEntrada del[8], lot[4];
    char dn[64], *db;
    diario_dono("sync-core");
    unsigned gen = diario_dono_geracao();
    assert(diario_simkl_cursor(1, 987654, gen));
    assert(!diario_simkl_cursor(1, 111111, gen - 1));
    snprintf(dn, sizeof dn, "diario-simkl-%08x-p1.txt", diario_dono_hash());
    db = dados_ler(dn);
    assert(db && atoll(db) == 987654);
    free(db);

    diario_nuvem_definir(1, DIARIO_NUVEM_SIM);
    diario_nuvem_consent_confirmar(1, DIARIO_NUVEM_SIM);
    DiarioEntrada e1 = ent("tt5010", 'p', T0 - 2000);
    e1.nota10 = 8; e1.tags = 3; e1.cor = 0x112233; e1.seg = 120; e1.durSeg = 6000; e1.dormiuSeg = 900; e1.tmdb = 555;
    assert(diario_adicionar(1, &e1) == 1);
    DiarioEntrada e2 = ent("tt5011", 's', T0 - 1000);
    assert(diario_adicionar(1, &e2) == 1);
    assert(diario_nuvem_lote(1, lot, 4) == 2);
    diario_nuvem_confirmar(1, lot, 2);
    assert(diario_nuvem_pendentes(1) == 0);

    // Apagar localmente com cofre ligado cria tombstone persistido em diario-del-* e conta como pendente.
    assert(diario_apagar(1, "tt5011", 0, 0, T0 - 1000) == 1);
    assert(diario_nuvem_pendentes(1) == 1);
    assert(diario_nuvem_apagados(1, del, 8) == 1 && !strcmp(del[0].id, "tt5011"));
    snprintf(dn, sizeof dn, "diario-del-%08x-p1.txt", diario_dono_hash());
    diario_esquecer();
    assert(diario_nuvem_apagados(1, del, 8) == 1 && !strcmp(del[0].id, "tt5011"));
    diario_nuvem_confirmar_apagados(1, del, 1);
    assert(diario_nuvem_apagados(1, del, 8) == 0 && diario_nuvem_pendentes(1) == 0);
    // Verificar arquivo vazio apos confirmar.
    db = dados_ler(dn); assert(!db || !db[0]); free(db);

    // Re-adicionar anula tombstone pendente; apagar_nuvem remove sem enfileirar tombstone nem aceitar gen velha.
    assert(diario_adicionar(1, &e2) == 1);
    assert(diario_nuvem_lote(1, lot, 4) == 1);
    diario_nuvem_confirmar(1, lot, 1);
    assert(diario_apagar_nuvem(1, "tt5011", 0, 0, T0 - 1000, gen - 1) == 0);
    assert(diario_apagar_nuvem(1, "tt5011", 0, 0, T0 - 1000, gen) == 1);
    assert(diario_nuvem_pendentes(1) == 0 && diario_nuvem_apagados(1, del, 8) == 0);

    // Merge por campo via nuvem: zeros nao apagam campos preenchidos nem marcam F_NUVEM.
    DiarioEntrada rem = ent("tt5010", 's', T0 - 2000);
    rem.nota10 = 0; rem.tags = 0; rem.cor = 0; rem.seg = 0; rem.durSeg = 0; rem.dormiuSeg = 0; rem.tmdb = 0;
    assert(diario_adicionar_lote_nuvem(1, &rem, 1, gen) == 0);
    assert(diario_por_titulo(1, "tt5010", v, 16) == 1);
    assert(v[0].nota10 == 8 && v[0].tags == 3 && v[0].cor == 0x112233 && v[0].seg == 120 && v[0].tmdb == 555);
    assert(diario_nuvem_pendentes(1) == 0);
    // Campo nao-zero da nuvem atualiza sem marcar F_NUVEM.
    rem.origem = 'p'; rem.nota10 = 9;
    assert(diario_adicionar_lote_nuvem(1, &rem, 1, gen) == 0);
    assert(diario_por_titulo(1, "tt5010", v, 16) == 1 && v[0].nota10 == 9 && v[0].origem == 'p');
    assert(diario_nuvem_pendentes(1) == 0);
    diario_dono(""); }

  // 15. Nomes: compartilhados, sobrevivem ao arquivo, TAB nao quebra a linha.
  { char tit[160], pos[512]; int ano;
    diario_nome_definir("tt0111161:1:2", "Um\tSonho", 1994, "https://img/x.jpg");
    assert(diario_nome("tt0111161", tit, sizeof tit, &ano, pos, sizeof pos));
    assert(!strcmp(tit, "Um Sonho") && ano == 1994 && !strcmp(pos, "https://img/x.jpg"));
    diario_nome_definir("tt0111161", NULL, 0, NULL);   // nao apaga
    assert(diario_nome("tt0111161", tit, sizeof tit, NULL, NULL, 0) && !strcmp(tit, "Um Sonho"));
    assert(!diario_nome("tt404", tit, sizeof tit, &ano, NULL, 0) && !tit[0] && !ano);
    diario_gravar_agora();
    { char c[512]; snprintf(c, sizeof c, "%s/diario-nomes.txt", pasta);
      FILE *f = fopen(c, "r"); assert(f); fclose(f); } }

  snprintf(linha, sizeof linha, "rm -rf '%s'", pasta);
  system(linha);
  printf("diario: ok\n");
  return 0;
}
