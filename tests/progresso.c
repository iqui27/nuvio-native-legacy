// Testes do registro local de progresso. Sem rede, sem SDL, sem disco: dados_*
// e perfis_ativo sao substituidos aqui por versoes em memoria.
#include "progresso.h"
#include "idcanal.h"
#include <assert.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ---- dublês ----------------------------------------------------------------
static char *arquivo;          // conteudo de progresso.txt, ou NULL
static int   perfil = 1;
static long long agora = 1757000000000LL;

char *dados_ler(const char *nome) { (void)nome; return arquivo ? strdup(arquivo) : NULL; }
int   dados_gravar(const char *nome, const char *c) { (void)nome; free(arquivo); arquivo = strdup(c); return 1; }
int   dados_apagar(const char *nome) { (void)nome; free(arquivo); arquivo = NULL; return 1; }
int   perfis_ativo(void) { return perfil; }
static long long relogio(void) { return agora; }
// No teste ha um fio so: um ponteiro para uma copia estatica basta.
static const ProgRegistro *porChave(const char *chave) {
  static ProgRegistro c;
  return prog_por_chave(chave, &c) ? &c : NULL;
}

static void zerar(const char *conteudo) {
  free(arquivo);
  arquivo = conteudo ? strdup(conteudo) : NULL;
  prog_invalidar();
}

static int contaLinhas(const char *s, const char *trecho) {
  int n = 0;
  for (; s && (s = strstr(s, trecho)); s++) n++;
  return n;
}

// ---- casos -----------------------------------------------------------------

static void chaveIgualAoWeb(void) {
  char k[48];
  prog_chave(k, sizeof k, "tt1234567", 4, 9);   assert(!strcmp(k, "tt1234567_s4e9"));
  prog_chave(k, sizeof k, "tt1234567", 0, 0);   assert(!strcmp(k, "tt1234567"));
  prog_chave(k, sizeof k, "tt1234567", 0, 3);   assert(!strcmp(k, "tt1234567_s0e3"));  // especiais: season 0
  prog_chave(k, sizeof k, "tt1234567:4:9", 0, 0); assert(!strcmp(k, "tt1234567"));   // id composto e cortado
  { int t = -1, e = -1; char id[24];
    prog_content_id(id, sizeof id, "tt1234567:4:9", &t, &e);
    assert(!strcmp(id, "tt1234567") && t == 4 && e == 9); }
  puts("ok  chave igual ao toProgressKey do web");
}

static void migraFormatoAntigo(void) {
  ProgRegistro r[8];
  int n;
  zerar("tt1234567\t1432\t2640\t4\t9\n"      // serie de catalogo, 5 colunas
        "tt7654321\t5400\t7200\t0\t0\n"      // filme, 5 colunas
        "tt5550000:2:3\t100\t1000\n"         // item do Trakt, id composto, 3 colunas
        "tt9990000\t10\t1\n");               // dur <= 1: ruido, fora
  n = prog_ler(r, 8);
  assert(n == 3);
  { const ProgRegistro *s = porChave("tt1234567_s4e9");
    assert(s && !strcmp(s->tipo, "series") && s->temporada == 4 && s->episodio == 9);
    assert(s->pendente == 1 && s->lastWatchedMs == 0 && s->posSeg == 1432 && s->durSeg == 2640); }
  { const ProgRegistro *m = porChave("tt7654321");
    assert(m && !strcmp(m->tipo, "movie") && m->episodio == 0 && m->pendente); }
  { const ProgRegistro *t = porChave("tt5550000_s2e3");
    assert(t && !strcmp(t->contentId, "tt5550000") && t->temporada == 2 && t->episodio == 3); }
  assert(!porChave("tt9990000"));
  // Tudo antigo e pendente: vai subir de novo com a chave certa.
  assert(prog_pendentes(r, 8) == 3);
  // Primeira gravacao converte o arquivo.
  agora += 1000;
  assert(prog_gravar_local("tt0000001", 0, 0, 30, 3600, -1));
  assert(!strncmp(arquivo, "#nvprog3\n", 9));
  assert(contaLinhas(arquivo, "\n") == 5);   // cabecalho + 4
  prog_invalidar();
  assert(prog_ler(r, 8) == 4);
  puts("ok  formato antigo migrado como pendente");
}

static void leCabecalhosCRLF(void) {
  ProgRegistro r[8];
  zerar("#nvprog2\r\n"
        "1\ttt1234567_s4e9\ttt1234567\tseries\t4\t9\t1432\t2640\t1757000100000\t0\t-1\r\n");
  assert(prog_ler(r, 8) == 1 && !r[0].pendente && r[0].videoIdPendente);
  assert(!strncmp(arquivo, "#nvprog3\n", 9));
  assert(!strchr(arquivo, '\r'));
  prog_invalidar();
  assert(prog_ler(r, 8) == 1 && r[0].videoIdPendente);

  zerar("#nvprog3\r\n"
        "1\ttt1234567_s4e9\ttt1234567\tseries\t4\t9\t1432\t2640\t1757000100000\t0\t-1\tkitsu:41370:5\r\n");
  assert(prog_ler(r, 8) == 1 && !r[0].pendente && !r[0].videoIdPendente);
  assert(!strcmp(r[0].videoId, "kitsu:41370:5"));
  puts("ok  arquivos de progresso V2/V3 com CRLF preservam as linhas");
}

static void idVideoComEspacosSobreviveAoDisco(void) {
  ProgRegistro r[8];
  zerar(NULL);
  agora = 1757000100000LL;
  assert(prog_gravar_local_video("kitsu:41370", 0, 5, 1432, 2640, -1,
                                 "addon:episode id 5"));
  assert(strstr(arquivo, "addon:episode id 5"));
  prog_invalidar();
  assert(prog_ler(r, 8) == 1);
  assert(!strcmp(r[0].videoId, "addon:episode id 5") && !r[0].videoIdPendente);
  puts("ok  ID publicado com espacos sobrevive ao disco");
}

static void apelidoInternoNaoViraVideoIdDaConta(void) {
  ProgRegistro r[8];
  const ProgRegistro *s;
  zerar(NULL);
  assert(prog_gravar_local_video("cnc:serie", 0, 1, 1432, 2640, -1,
                                 IDCANAL_PREFIXO "0123456789abcdef"));
  s = porChave("cnc:serie_s0e1");
  assert(s && !s->videoId[0]);
  assert(!strstr(arquivo, IDCANAL_PREFIXO));
  prog_invalidar();
  assert(prog_ler(r, 8) == 1 && !r[0].videoId[0]);
  puts("ok  apelido interno de ID longo nao vira videoId da conta");
}

static void linhaV2SemTocouSobreviveAoDisco(void) {
  ProgRegistro r[8];
  zerar("#nvprog2\n1\ttt1234567_s4e9\ttt1234567\tseries\t4\t9\t1432\t2640\t1757000100000\t0\n");
  assert(prog_ler(r, 8) == 1 && r[0].tocou == -1 && r[0].videoIdPendente);
  puts("ok  linha V2 sem tocou sobrevive ao disco");
}

static void gravarLocalEhPendenteComHora(void) {
  const ProgRegistro *s;
  zerar(NULL);
  agora = 1757000100000LL;
  // serie: id puro + temporada/episodio explicitos (caso do catalogo)
  assert(prog_gravar_local("tt1234567", 4, 9, 1432, 2640, -1));
  s = porChave("tt1234567_s4e9");
  assert(s && s->pendente && s->lastWatchedMs == agora && !strcmp(s->tipo, "series"));
  // serie: id composto sem explicitos (caso do Trakt)
  assert(prog_gravar_local("tt1234567:4:10", 0, 0, 5, 2640, -1));
  s = porChave("tt1234567_s4e10");
  assert(s && s->temporada == 4 && s->episodio == 10 && !strcmp(s->contentId, "tt1234567"));
  // regravar a mesma chave substitui, nao duplica
  agora += 60000;
  assert(prog_gravar_local("tt1234567", 4, 9, 1500, 2640, -1));
  s = porChave("tt1234567_s4e9");
  assert(s && s->posSeg == 1500 && s->lastWatchedMs == agora);
  { ProgRegistro r[8]; assert(prog_ler(r, 8) == 2); }
  // ruido do player nao grava
  assert(!prog_gravar_local("tt1234567", 4, 9, 0, 0, -1));
  assert(!prog_gravar_local("tt1234567", 4, 9, 1, 1, -1));
  puts("ok  escrita local: pendente, com hora, sem duplicata");
}

static void pendenteVenceServidor(void) {
  ProgRegistro rem;
  const ProgRegistro *s;
  ProgRegistro enviado;
  zerar(NULL);
  agora = 1757000200000LL;
  assert(prog_gravar_local("tt1234567", 4, 9, 1500, 2640, -1));
  assert(prog_por_chave("tt1234567_s4e9", &enviado));

  // Cenario 1.3 do plano: pull traz o servidor ANTIGO depois de assistir aqui.
  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt1234567");
  rem.temporada = 4; rem.episodio = 9; rem.posSeg = 900; rem.durSeg = 2640;
  rem.lastWatchedMs = agora - 300000;                  // 5 min mais velho
  assert(prog_aplicar_remoto(&rem) == 0);
  s = porChave("tt1234567_s4e9"); assert(s->posSeg == 1500);

  // Mesmo um remoto MAIS NOVO nao passa enquanto o local nao subiu.
  rem.lastWatchedMs = agora + 60000; rem.posSeg = 2000;
  assert(prog_aplicar_remoto(&rem) == 0);
  s = porChave("tt1234567_s4e9"); assert(s->posSeg == 1500 && s->pendente);

  // Depois do push, remoto mais novo vence; mais velho nao.
  prog_confirmar_empurrados(&enviado, 1);
  s = porChave("tt1234567_s4e9"); assert(!s->pendente);
  assert(prog_aplicar_remoto(&rem) == 1);
  s = porChave("tt1234567_s4e9"); assert(s->posSeg == 2000 && !s->pendente);
  rem.lastWatchedMs = agora - 1; rem.posSeg = 100;
  assert(prog_aplicar_remoto(&rem) == 0);
  s = porChave("tt1234567_s4e9"); assert(s->posSeg == 2000);
  // Empate mantem o local.
  rem.lastWatchedMs = agora + 60000; rem.posSeg = 1;
  assert(prog_aplicar_remoto(&rem) == 0);

  // Titulo que nao existe aqui e RETIDO (item 1.4), com a chave do web.
  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt4444444");
  rem.posSeg = 10; rem.durSeg = 5000; rem.lastWatchedMs = agora;
  assert(prog_aplicar_remoto(&rem) == 1);
  s = porChave("tt4444444"); assert(s && !s->pendente && !strcmp(s->tipo, "movie"));
  { ProgRegistro r[8]; assert(prog_pendentes(r, 8) == 0); }
  puts("ok  conflito: pendente vence, depois o mais novo vence");
}

static void migracaoIdNaoBloqueiaPullMaisNovo(void) {
  ProgRegistro rem, r[8], local;
  zerar("#nvprog2\n"
        "1\ttt1234567_s4e9\ttt1234567\tseries\t4\t9\t1432\t2640\t1757000100000\t0\t-1\n");
  assert(prog_pendentes(r, 8) == 1 && !r[0].pendente && r[0].videoIdPendente);
  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt1234567");
  snprintf(rem.videoId, sizeof rem.videoId, "tt1234567:4:9");
  snprintf(rem.tipo, sizeof rem.tipo, "series");
  rem.temporada = 4; rem.episodio = 9; rem.posSeg = 1800; rem.durSeg = 2640;
  rem.lastWatchedMs = 1757000100001LL;
  assert(prog_aplicar_remoto(&rem) == 1);
  assert(prog_por_chave("tt1234567_s4e9", &local));
  assert(local.posSeg == 1800 && !local.pendente && local.videoIdPendente);
  assert(!local.videoId[0]);  // the old cloud video ID must not replace the migration target
  assert(prog_pendentes(r, 8) == 1 && r[0].posSeg == 1800 && r[0].videoIdPendente);
  puts("ok  migração do ID não bloqueia progresso cloud mais novo");
}

// #205: coluna 11 = como a posicao foi alcancada (1 tocando, 0 seek, -1 nao
// se sabe). Linha de 10 colunas e registro remoto valem -1; o eco do proprio
// push (mesma posicao e duracao) mantem o bit local.
static void bitTocouSobreviveAoSync(void) {
  ProgRegistro rem, enviado;
  zerar("#nvprog2\n1\ttt7654321\ttt7654321\tmovie\t0\t0\t2295\t2700\t1757000000000\t0\n");
  assert(prog_tocou("tt7654321") == -1);
  agora = 1757000300000LL;
  assert(prog_gravar_local("tt7654321", 0, 0, 2824, 2843, 0));
  prog_invalidar();
  assert(prog_tocou("tt7654321") == 0);
  assert(prog_por_chave("tt7654321", &enviado));
  prog_confirmar_empurrados(&enviado, 1);

  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt7654321");
  rem.posSeg = 2826; rem.durSeg = 2843; rem.lastWatchedMs = agora + 1000;
  assert(prog_aplicar_remoto(&rem) == 1);
  assert(prog_tocou("tt7654321") == 0);
  rem.posSeg = 2700; rem.lastWatchedMs = agora + 2000;
  assert(prog_aplicar_remoto(&rem) == 1);
  assert(prog_tocou("tt7654321") == -1);

  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt4444445");
  rem.posSeg = 10; rem.durSeg = 5000; rem.lastWatchedMs = agora;
  assert(prog_aplicar_remoto(&rem) == 1);
  assert(prog_tocou("tt4444445") == -1);
  assert(prog_tocou("tt0000404") == -1);
  puts("ok  bit tocou: legado e remoto -1, eco do sync mantem o local");
}

static void perfisNaoSeMisturam(void) {
  ProgRegistro r[8], rem;
  zerar(NULL);
  perfil = 1; agora = 1757000300000LL;
  assert(prog_gravar_local("tt1111111", 0, 0, 100, 6000, -1));
  perfil = 2; prog_invalidar();
  assert(prog_ler(r, 8) == 0);
  assert(!porChave("tt1111111"));
  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt1111111");
  rem.posSeg = 5000; rem.durSeg = 6000; rem.lastWatchedMs = agora + 10;
  assert(prog_aplicar_remoto(&rem) == 1);        // perfil 2 recebe o seu
  perfil = 1; prog_invalidar();
  assert(porChave("tt1111111")->posSeg == 100);   // perfil 1 intacto
  assert(prog_pendentes(r, 8) == 1);
  perfil = 2; prog_invalidar();
  assert(prog_pendentes(r, 8) == 0);
  perfil = 1;
  puts("ok  perfil 2 nao escreve por cima do perfil 1");
}

static void ordemMaisNovoPrimeiro(void) {
  ProgRegistro r[8];
  zerar(NULL);
  agora = 1757000400000LL; assert(prog_gravar_local("tt0000002", 0, 0, 10, 600, -1));
  agora += 5000;           assert(prog_gravar_local("tt0000003", 0, 0, 10, 600, -1));
  agora += 5000;           assert(prog_gravar_local("tt0000001", 0, 0, 10, 600, -1));
  assert(prog_ler(r, 8) == 3);
  assert(!strcmp(r[0].chave, "tt0000001") && !strcmp(r[1].chave, "tt0000003") && !strcmp(r[2].chave, "tt0000002"));
  prog_remover("tt0000003");
  assert(prog_ler(r, 8) == 2 && !porChave("tt0000003"));
  prog_esquecer_tudo();
  assert(arquivo == NULL && prog_ler(r, 8) == 0);
  puts("ok  ordem, remover, esquecer");
}

static void sobreviveAoDisco(void) {
  ProgRegistro r[8];
  zerar(NULL);
  agora = 1757000500000LL;
  assert(prog_gravar_local("tt1234567", 4, 9, 1432, 2640, -1));
  prog_invalidar();                                  // forca reler o texto gravado
  assert(prog_ler(r, 8) == 1);
  assert(!strcmp(r[0].chave, "tt1234567_s4e9") && !strcmp(r[0].contentId, "tt1234567"));
  assert(!strcmp(r[0].tipo, "series") && r[0].temporada == 4 && r[0].episodio == 9);
  assert(r[0].posSeg == 1432 && r[0].durSeg == 2640 && r[0].lastWatchedMs == agora && r[0].pendente == 1);
  puts("ok  gravado e relido sem perda");
}

static void temposInvalidosNaoEntram(void) {
  ProgRegistro rem, r[8];
  zerar(NULL);
  assert(!prog_gravar_local("tt1", 0, 0, NAN, 600, -1));
  assert(!prog_gravar_local("tt1", 0, 0, 10, NAN, -1));
  assert(!prog_gravar_local("tt1", 0, 0, INFINITY, 600, -1));
  assert(!prog_gravar_local("tt1", 0, 0, 10, DBL_MAX, -1));
  assert(!prog_gravar_local("tt1", 0, 0, 10, (double)LLONG_MAX / 1000.0, -1));
  assert(prog_ler(r, 8) == 0 && !arquivo);
  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt1");
  rem.posSeg = 10; rem.durSeg = INFINITY;
  assert(!prog_aplicar_remoto(&rem));
  rem.durSeg = 600; memset(rem.chave, 'x', sizeof rem.chave);
  assert(!prog_aplicar_remoto(&rem));
  zerar("tt1 nan 600\ntt2 10 inf\ntt3 10 1e308\ntt4 -5 600\n");
  assert(prog_ler(r, 8) == 1 && !strcmp(r[0].contentId, "tt4") && r[0].posSeg == 0);
  zerar("#nvprog2\n1\ttt1\ttt1\tmovie\t0\t0\tnan\t600\t1\t1\n"
        "1\ttt2\ttt2\tmovie\t0\t0\t10\tinf\t1\t1\n"
        "1\ttt3\ttt3\tmovie\t0\t0\t10\t0\t1\t1\n");
  assert(prog_ler(r, 8) == 0);
  assert(prog_ler(NULL, 8) == 0 && prog_pendentes(NULL, 8) == 0);
  assert(prog_ler(r, -1) == 0 && prog_pendentes(r, -1) == 0);
  puts("ok  tempos invalidos do player, servidor e disco sao recusados");
}

static void limiteEscolheOsMaisNovos(void) {
  ProgRegistro r[2];
  zerar(NULL);
  agora = 1000; assert(prog_gravar_local("tt1", 0, 0, 10, 600, -1));
  agora = 2000; assert(prog_gravar_local("tt2", 0, 0, 10, 600, -1));
  agora = 3000; assert(prog_gravar_local("tt3", 0, 0, 10, 600, -1));
  assert(prog_ler(r, 2) == 2);
  assert(!strcmp(r[0].contentId, "tt3") && !strcmp(r[1].contentId, "tt2"));
  agora = 4000; assert(prog_gravar_local("tt1", 0, 0, 10, 600, -1));
  assert(prog_ler(r, 1) == 1 && !strcmp(r[0].contentId, "tt1"));
  prog_invalidar();
  assert(prog_ler(r, 2) == 2);
  assert(!strcmp(r[0].contentId, "tt1") && !strcmp(r[1].contentId, "tt3"));
  puts("ok  leitura limitada inclui os mais novos antes de truncar");
}

// Marked as not watched: only what was finished goes back to the start, and
// an old copy of the account does not bring it back.
static void desmarcarVoltaAoComeco(void) {
  ProgRegistro r, rem;
  VistoPar p[] = { {1, 1}, {1, 2}, {1, 3}, {1, 9} };
  zerar(NULL);
  agora = 1000; assert(prog_gravar_local("tt5", 1, 1, 600, 600, 1));
  agora = 2000; assert(prog_gravar_local("tt5", 1, 2, 240, 600, 1));
  agora = 3000; assert(prog_gravar_local("tt5", 1, 3, 590, 600, 1));
  agora = 9000;
  assert(prog_gesto("tt5", p, 4, 0, 1, 90) == 2);
  assert(prog_por_chave("tt5_s1e1", &r) && r.posSeg == 0 && r.durSeg == 600 && r.lastWatchedMs == 3002 && r.pendente);
  assert(prog_por_chave("tt5_s1e2", &r) && r.posSeg == 240 && r.tocou == 1);
  assert(prog_por_chave("tt5_s1e3", &r) && r.posSeg == 0 && r.lastWatchedMs == 3001);
  assert(!prog_por_chave("tt5_s1e9", &r));
  assert(!prog_gesto("tt5", p, 4, 0, 1, 90) && !prog_gesto("tt5", NULL, 0, 0, 1, 90) && !prog_gesto("", p, 4, 0, 1, 90));
  // Here E3 was the latest and finished, and E1 is the first not watched.
  memset(&rem, 0, sizeof rem);
  snprintf(rem.contentId, sizeof rem.contentId, "tt5");
  rem.temporada = 1; rem.episodio = 3; rem.posSeg = rem.durSeg = 600; rem.lastWatchedMs = 5000;
  assert(!prog_aplicar_remoto(&rem));
  prog_invalidar();
  assert(prog_por_chave("tt5_s1e3", &r) && r.posSeg == 0 && r.lastWatchedMs == 3001);
  // One in the middle of finished ones, then an earlier and a later one.
  VistoPar e2 = {1, 2}, e1 = {1, 1}, e3 = {1, 3};
  zerar(NULL);
  for (int e = 1; e <= 4; e++) { agora = e * 1000; assert(prog_gravar_local("tt6", 1, e, 600, 600, 1)); }
  agora = 2500; assert(prog_gravar_local("tt7", 1, 2, 600, 600, 1));   // another show, and a film
  agora = 2600; assert(prog_gravar_local("tt6", 0, 0, 600, 600, 1));
  assert(prog_gesto("tt6", &e2, 1, 0, 1, 90) == 1 && prog_por_chave("tt6_s1e2", &r) && r.lastWatchedMs == 4001);
  assert(prog_gesto("tt6", &e3, 1, 0, 1, 90) == 1 && prog_por_chave("tt6_s1e3", &r) && r.lastWatchedMs == 3001);
  assert(prog_gesto("tt6", &e1, 1, 0, 1, 90) == 1 && prog_por_chave("tt6_s1e1", &r) && r.lastWatchedMs == 4002);
  // The episode the person is in the middle of stays the latest.
  agora = 5000; assert(prog_gravar_local("tt7", 1, 5, 200, 600, 1));
  assert(prog_gesto("tt7:1:2", &e2, 1, 0, 1, 90) == 1 && prog_por_chave("tt7_s1e2", &r) && !r.posSeg && r.lastWatchedMs == 2501);
  // Another TV that knows the finished one at its old time takes the new position.
  agora = 2500; assert(prog_gravar_local("tt8", 1, 1, 600, 600, 1));
  prog_marcar_empurrados((const char *const[]){ "tt8_s1e1" }, 1);
  ProgRegistro noOutro; assert(prog_por_chave("tt8_s1e1", &noOutro));
  assert(prog_gesto("tt8", &e1, 1, 0, 1, 90) == 1 && prog_por_chave("tt8_s1e1", &rem));
  prog_remover("tt8_s1e1");
  assert(prog_aplicar_remoto(&noOutro) == 1 && prog_aplicar_remoto(&rem) == 1);
  assert(prog_por_chave("tt8_s1e1", &r) && !r.posSeg);
  // Marked again: finished, and newer than it was. One in the middle, or never touched, stays.
  assert(prog_gesto("tt6", &e2, 1, 1, 1, 90) == 1 && prog_por_chave("tt6_s1e2", &r) && r.posSeg == 600 && r.lastWatchedMs == 4002 && r.pendente);
  assert(!prog_gesto("tt6", &e2, 1, 1, 1, 90) && !prog_gesto("tt7", &(VistoPar){1, 5}, 1, 1, 1, 90));
  assert(prog_gesto("tt6", NULL, 0, 1, 1, 90) == 2 && prog_por_chave("tt6_s1e3", &r) && r.posSeg == 600 && r.lastWatchedMs == 3002);
  // An earlier one paused meanwhile gives way to it, unless a later one is paused too.
  VistoPar e4 = {1, 4};
  agora = 9000; assert(prog_gravar_local("tt6", 1, 2, 240, 600, 1));
  assert(prog_gesto("tt6", &e4, 1, 0, 1, 90) == 1 && prog_gesto("tt6", &e4, 1, 1, 1, 90) == 1);
  assert(prog_por_chave("tt6_s1e4", &r) && r.posSeg == 600 && r.lastWatchedMs == 9001);
  agora = 9500; assert(prog_gravar_local("tt6", 1, 4, 240, 600, 1));
  assert(prog_gesto("tt6", &e3, 1, 0, 1, 90) == 1 && prog_gesto("tt6", &e3, 1, 1, 1, 90) == 1);
  assert(prog_por_chave("tt6_s1e3", &r) && r.posSeg == 600 && r.lastWatchedMs == 3004);
  agora = 9600; assert(prog_gravar_local("tt6", 1, 2, 600, 600, 1) && prog_gravar_local("tt6", 1, 4, 600, 600, 1));
  // The whole show, and nothing else.
  assert(prog_gesto("tt6", NULL, 0, 0, 1, 90) == 4 && prog_por_chave("tt6_s1e4", &r) && !r.posSeg);
  assert(prog_por_chave("tt6", &r) && r.posSeg == 600);
  assert(prog_por_chave("tt7_s1e5", &r) && r.posSeg == 200);
  puts("ok  desmarcar leva o episodio terminado de volta ao comeco, e marcar ao fim");
}

int main(void) {
  prog_definir_relogio(relogio);
  desmarcarVoltaAoComeco();
  chaveIgualAoWeb();
  migraFormatoAntigo();
  leCabecalhosCRLF();
  idVideoComEspacosSobreviveAoDisco();
  apelidoInternoNaoViraVideoIdDaConta();
  linhaV2SemTocouSobreviveAoDisco();
  gravarLocalEhPendenteComHora();
  pendenteVenceServidor();
  migracaoIdNaoBloqueiaPullMaisNovo();
  bitTocouSobreviveAoSync();
  perfisNaoSeMisturam();
  ordemMaisNovoPrimeiro();
  sobreviveAoDisco();
  temposInvalidosNaoEntram();
  limiteEscolheOsMaisNovos();
  puts("progresso: tudo ok");
  return 0;
}
