// TRAVA JUNTOS: o episodio do player vira marca nos outros membros, com o
// Diario de verdade; conta, ilha, rede e idioma sao dubles.
#include "travajuntos.h"
#include "trava.h"
#include "diario.h"
#include "perfis.h"
#include "catalogo.h"
int cat_indice_titulo(const char *id, int preferido) { (void)id; (void)preferido; return -1; }
int cat_n_episodios(int ix) { (void)ix; return 0; }
const CatEp *cat_episodio(int ix, int i) { (void)ix; (void)i; return 0; }
#include "contapend.h"
#include "ilhaacao.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

static char pasta[256];
int perfis_ativo(void) { return 1; }
char *dados_ler(const char *nome) {
  char c[512]; FILE *f; long n; char *b;
  snprintf(c, sizeof c, "%s/%s", pasta, nome);
  f = fopen(c, "rb"); if (!f) return NULL;
  fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
  b = malloc((size_t)n + 1);
  if (b) { if (fread(b, 1, (size_t)n, f) != (size_t)n) {} b[n] = 0; }
  fclose(f);
  return b;
}
int dados_gravar(const char *nome, const char *c) {
  char p[512]; FILE *f;
  snprintf(p, sizeof p, "%s/%s", pasta, nome);
  f = fopen(p, "wb"); if (!f) return 0; fputs(c, f); fclose(f); return 1;
}
int dados_apagar(const char *nome) { char p[512]; snprintf(p, sizeof p, "%s/%s", pasta, nome); return remove(p) == 0; }

const char *i18n(const char *s) { return s; }
static ContaPerfil pf[3];
int perfis_n(void) { return 3; }
const ContaPerfil *perfis_item(int i) { return (i >= 0 && i < 3) ? &pf[i] : NULL; }

static int nPush, nRevert, ultPerfil, ultVisto, nChute;
int contapend_episodios_perfil(int perfil, const char *imdb, const char *tipo, const VistoPar *pares, int n, int visto) {
  if (visto) nPush++;
  else nRevert++;
  ultPerfil = perfil; ultVisto = visto; (void)imdb; (void)tipo; (void)pares; return n;
}
void contapend_chutar(void) { nChute++; }

static IlhaAcao ult; static char frase[200], tituloCopia[128], ctxCopia[2048]; static int nIlha;
void ilhaacao_feita(const IlhaAcao *a) {
  nIlha++; ult = *a;
  snprintf(frase, sizeof frase, "%s", a->frase ? a->frase : ""); ult.frase = frase;
  snprintf(tituloCopia, sizeof tituloCopia, "%s", a->titulo ? a->titulo : ""); ult.titulo = tituloCopia;
  assert(a->ctxN <= sizeof ctxCopia); memcpy(ctxCopia, a->ctx, a->ctxN); ult.ctx = ctxCopia;
}

extern long long diario_relogio_teste;

static void processarDiario(void) {
  diario_passo();
  // O próximo passo usa trylock e pode pular a entrega se o flush ainda estiver ativo.
  diario_gravar_agora();
}

static void viu(int perfil, int t, int e, char origem, unsigned flags) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "tt1"); d.tipo = DIARIO_SERIE; d.origem = origem; d.flags = (unsigned short)flags;
  d.temporada = (short)t; d.episodio = (short)e; d.hora = -1; d.quando = diario_relogio_teste + e * 100LL;
  assert(diario_adicionar(perfil, &d) >= 0);
  processarDiario();
}

#ifdef TESTE_TRAVAREDE
#include "travarede.h"
#include "visto.h"
#include "vistoep.h"
#include "sessao.h"
#include "rede.h"
#include "traktauth.h"
#include "trakt.h"
#include "perfilinfantil.h"
#include "ilha.h"
#include "player.h"

SDL_mutex *SDL_CreateMutex(void) { return (SDL_mutex *)(uintptr_t)1; }
int SDL_LockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_UnlockMutex(SDL_mutex *m) { (void)m; return 0; }
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *name, void *data) { (void)fn; (void)name; (void)data; return NULL; }
void SDL_DetachThread(SDL_Thread *th) { (void)th; }

static VistoOuvinte vistoOuvinte;
static int stubInfantil[16];
void visto_ao_marcar(VistoOuvinte fn) { vistoOuvinte = fn; }
int vistoep_estado(const char *imdb, int t, int e) { (void)imdb; (void)t; (void)e; return -1; }
int vistoep_ate_aqui(const char *imdb, int t, int e, VistoPar *out, int max) { (void)imdb; (void)t; (void)e; (void)out; (void)max; return 0; }
int sessao_logada(void) { return 1; }
const char *sessao_usuario(void) { return "conta-a"; }
int sessao_token_copiar(char *dst, size_t n) { if (dst && n) dst[0] = 0; return 0; }
char *sessao_rpc(const char *f, const char *c, int *st) { (void)f; (void)c; if (st) *st = 0; return NULL; }
char *rede_baixar_etag(const char *u, int s, const char *const *c, int *st, char *e, unsigned te) { (void)u; (void)s; (void)c; (void)e; (void)te; if (st) *st = 0; return NULL; }
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) { (void)u; (void)s; (void)c; (void)b; if (st) *st = 0; return NULL; }
int traktauth_token_de(int p, char *tok, size_t tam) { (void)p; if (tok && tam) tok[0] = 0; return 0; }
int trakt_episodios_marcar_token(const char *tok, const char *imdb, const VistoPar *p, int q, int v) { (void)tok; (void)imdb; (void)p; (void)q; (void)v; return 0; }
int perfil_infantil(int i) { return (i >= 0 && i < 16) ? stubInfantil[i] : 0; }
void ilha_avisar_ex(const IlhaAvisoEx *a) { (void)a; }
const char *ilha_forte(char *dst, size_t tam, const char *s) { snprintf(dst, tam, "%s", s ? s : ""); return dst; }
int player_aberto(void) { return 0; }

int main(void) {
  int p3[3] = {1, 2, 3}, id;
  long long q;
  char cmd[600];
  VistoPar vp;

  snprintf(pf[0].nome, 64, "Ana"); pf[0].indice = 1;
  snprintf(pf[1].nome, 64, "Beto"); pf[1].indice = 2;
  snprintf(pf[2].nome, 64, "Caio"); pf[2].indice = 3;
  stubInfantil[3] = 1;
  snprintf(pasta, sizeof pasta, "%s/nuvio-travarede-teste-%d", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp", (int)getpid());
  snprintf(cmd, sizeof cmd, "rm -rf '%s' && mkdir -p '%s'", pasta, pasta); assert(system(cmd) == 0);
  diario_relogio_teste = (long long)time(NULL) - 1000LL;
  diario_dono("conta-a"); trava_definir_conta("conta-a");
  diario_iniciar();
  travajuntos_iniciar();
  travarede_iniciar();

  // acompanharPerfis preenche TravaPerfil.infantil via perfil_infantil().
  assert(vistoOuvinte != NULL);
  assert(trava_perfil_indice(1) && !trava_perfil_indice(1)->infantil);
  assert(trava_perfil_indice(3) && trava_perfil_indice(3)->infantil == 1);

  // Sem perfil infantil para testar propagacao entre 3 membros.
  { TravaPerfil perfis[3] = {0};
    stubInfantil[3] = 0;
    for (int i = 0; i < 3; i++) {
      perfis[i].indice = pf[i].indice;
      snprintf(perfis[i].nome, sizeof perfis[i].nome, "%s", pf[i].nome);
    }
    trava_definir_perfis(perfis, 3, 1); }

  id = trava_criar("tt1", "Severance", "", TRAVA_JUNTOS, 0, p3, 3);
  assert(id >= 0);

  // ORDEM A: Diario dispara primeiro (delegado para travarede_visto), depois visto_ao_marcar.
  // Deve executar APENAS UMA VEZ (sem duplicar push, toast ou entrada no Diario).
  nPush = 0; nRevert = 0; nIlha = 0; nChute = 0;
  vp = (VistoPar){ .temporada = 1, .episodio = 4 };
  viu(1, 1, 4, DIARIO_ORIG_PLAYER, 0);
  vistoOuvinte("tt1", "series", &vp, 1, 1);
  assert(nPush == 2 && nRevert == 0 && nIlha == 1 && nChute >= 1);
  assert(diario_episodio(2, "tt1", 1, 4, &q) == 1 && diario_episodio(3, "tt1", 1, 4, &q) == 1);
  assert(diario_por_titulo(2, "tt1", NULL, 0) == 1 && diario_por_titulo(3, "tt1", NULL, 0) == 1);
  { DiarioEntrada d1, d2;
    assert(diario_por_titulo(1, "tt1", &d1, 1) == 1 && (d1.flags & DIARIO_F_JUNTOS));
    assert(diario_por_titulo(2, "tt1", &d2, 1) == 1 && (d2.flags & DIARIO_F_JUNTOS) && d2.comPerfis == 7); }

  // ORDEM B: visto_ao_marcar dispara primeiro, depois Diario -> tambem APENAS UMA VEZ.
  nPush = 0; nRevert = 0; nIlha = 0;
  vp = (VistoPar){ .temporada = 1, .episodio = 5 };
  vistoOuvinte("tt1", "series", &vp, 1, 1);
  viu(1, 1, 5, DIARIO_ORIG_PLAYER, 0);
  assert(nPush == 2 && nIlha == 1);
  assert(diario_episodio(2, "tt1", 1, 5, &q) == 1 && diario_episodio(3, "tt1", 1, 5, &q) == 1);
  assert(diario_por_titulo(2, "tt1", NULL, 0) == 2 && diario_por_titulo(3, "tt1", NULL, 0) == 2);

  // UNDO ATOMICO COM DIARIO:
  // Beto (2) ja viu E6 antes; perfil 1 termina E6 -> so Caio (3) recebe.
  viu(2, 1, 6, DIARIO_ORIG_CONTA, 0);
  nPush = 0; nRevert = 0; nIlha = 0;
  vp = (VistoPar){ .temporada = 1, .episodio = 6 };
  viu(1, 1, 6, DIARIO_ORIG_PLAYER, 0);
  vistoOuvinte("tt1", "series", &vp, 1, 1);
  assert(nPush == 1 && nIlha == 1 && ult.desfazer);
  assert(diario_episodio(3, "tt1", 1, 6, &q) == 1);
  assert(trava_i(id)->m[2].e == 6);
  { DiarioEntrada de[4];
    int n = diario_por_titulo(1, "tt1", de, 4);
    assert(n == 3 && (de[2].flags & DIARIO_F_JUNTOS)); }

  ult.desfazer(ult.ctx);
  assert(nRevert == 1 && ultVisto == 0);
  assert(diario_episodio(3, "tt1", 1, 6, &q) == 0);   // apagou do Diario de Caio!
  assert(diario_episodio(2, "tt1", 1, 6, &q) == 1);   // preservou E6 pre-existente de Beto!
  assert(trava_i(id)->m[2].e == 5);                   // reverteu posicao da trava de Caio!
  { DiarioEntrada de[4];
    int n = diario_por_titulo(1, "tt1", de, 4);
    assert(n == 3 && !(de[2].flags & DIARIO_F_JUNTOS)); }

  // Apos desfazer, o dedup e limpo e remarcar E6 volta a propagar uma vez.
  nPush = 0; nIlha = 0;
  vistoOuvinte("tt1", "series", &vp, 1, 1);
  assert(nPush == 1 && nIlha == 1 && diario_episodio(3, "tt1", 1, 6, &q) == 1);

  // Desmarcar (visto = 0) limpa o dedup: se Caio apagar E7 do Diario e o
  // episodio voltar a ser marcado, propaga novamente apenas para ele.
  nPush = 0; nIlha = 0;
  vp = (VistoPar){ .temporada = 1, .episodio = 7 };
  vistoOuvinte("tt1", "series", &vp, 1, 1);
  assert(nPush == 2 && nIlha == 1 && diario_episodio(3, "tt1", 1, 7, &q) == 1);
  assert(diario_apagar(3, "tt1", 1, 7, q) == 1);
  vistoOuvinte("tt1", "series", &vp, 1, 0);
  vistoOuvinte("tt1", "series", &vp, 1, 1);
  assert(nPush == 3 && nIlha == 2 && diario_episodio(3, "tt1", 1, 7, &q) == 1);

  snprintf(cmd, sizeof cmd, "rm -rf '%s'", pasta); (void)!system(cmd);
  puts("travarede sem duplo disparo e undo atomico: ok");
  return 0;
}

#else

static int execCalls, execVisto;
static char execSerie[24];
static VistoPar execPar;
static void meuExecutor(const char *imdb, const VistoPar *pares, int n, int visto) {
  execCalls++;
  snprintf(execSerie, sizeof execSerie, "%s", imdb ? imdb : "");
  if (n > 0 && pares) execPar = pares[0];
  execVisto = visto;
}

int main(void) {
  int p3[3] = {1, 2, 3}, id;
  char idTrava[TRAVA_ID_MAX];
  TravaPerfil perfis[3] = {0};
  long long q;
  char cmd[600];

  snprintf(pf[0].nome, 64, "Ana"); pf[0].indice = 1;
  snprintf(pf[1].nome, 64, "Beto"); pf[1].indice = 2;
  snprintf(pf[2].nome, 64, "Caio"); pf[2].indice = 3;
  snprintf(pasta, sizeof pasta, "%s/nuvio-travajuntos-teste-%d", getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp", (int)getpid());
  snprintf(cmd, sizeof cmd, "rm -rf '%s' && mkdir -p '%s'", pasta, pasta); assert(system(cmd) == 0);
  diario_relogio_teste = 1790000000LL;
  diario_dono("conta-a"); trava_definir_conta("conta-a");
  for (int i = 0; i < 3; i++) {
    perfis[i].indice = pf[i].indice;
    snprintf(perfis[i].nome, sizeof perfis[i].nome, "%s", pf[i].nome);
  }
  trava_definir_perfis(perfis, 3, 1);
  diario_iniciar(); travajuntos_iniciar();

  // sem trava: nada
  viu(1, 1, 1, DIARIO_ORIG_PLAYER, 0);
  assert(nIlha == 0 && nPush == 0 && !diario_episodio(2, "tt1", 1, 1, &q));

  id = trava_criar("tt1", "Severance", "", TRAVA_JUNTOS, 0, p3, 3);
  assert(id >= 0);
  snprintf(idTrava, sizeof idTrava, "%s", trava_i(id)->id);
  // parcial, conta e especial nao propagam
  viu(1, 1, 2, DIARIO_ORIG_PLAYER, DIARIO_F_PARCIAL);
  viu(1, 1, 3, DIARIO_ORIG_CONTA, 0);
  viu(1, 0, 1, DIARIO_ORIG_PLAYER, 0);
  assert(nIlha == 0 && !diario_episodio(2, "tt1", 1, 2, &q));

  // player termina o E4: os dois outros ganham
  viu(1, 1, 4, DIARIO_ORIG_PLAYER, 0);
  assert(diario_episodio(2, "tt1", 1, 4, &q) && diario_episodio(3, "tt1", 1, 4, &q));
  assert(nPush == 2 && ultVisto == 1 && nIlha == 1 && nChute >= 1);
  assert(!strcmp(frase, "Marcado para Beto e Caio") && !strcmp(ult.titulo, "Severance") && ult.desfazer);
  {
    DiarioEntrada d;
    assert(diario_por_titulo(2, "tt1", &d, 1) == 1 && d.origem == DIARIO_ORIG_MANUAL && (d.flags & DIARIO_F_JUNTOS) && d.comPerfis == 7);
    assert(diario_por_titulo(1, "tt1", NULL, 0) >= 1);
  }
  // sem eco: o evento das entradas novas nao dispara de novo
  processarDiario();
  assert(nIlha == 1 && nPush == 2);

  // o Beto ja tinha visto o E5: so o Caio ganha
  viu(2, 1, 5, DIARIO_ORIG_CONTA, 0);
  nPush = 0; nIlha = 0;
  viu(1, 1, 5, DIARIO_ORIG_PLAYER, 0);
  assert(nPush == 1 && ultPerfil == 3 && !strcmp(frase, "Marcado para Caio"));

  // Desfazer: tira dos alvos, nao do que o Beto viu por conta propria
  ult.desfazer(ult.ctx);
  assert(!diario_episodio(3, "tt1", 1, 5, &q) && diario_episodio(2, "tt1", 1, 5, &q) && ultVisto == 0);

  // Guarda contra shift UB quando perfil esta fora de [1..8]
  trava_definir_perfis(perfis, 3, 9);
  viu(9, 1, 8, DIARIO_ORIG_PLAYER, 0);
  trava_definir_perfis(perfis, 3, 0);
  viu(0, 1, 8, DIARIO_ORIG_PLAYER, 0);
  trava_definir_perfis(perfis, 3, 1);

  // Delegacao idempotente via travajuntos_executar_com atualiza trava_passo e delega ao executor
  nPush = 0; nIlha = 0;
  travajuntos_executar_com(meuExecutor);
  viu(1, 1, 9, DIARIO_ORIG_PLAYER, 0);
  assert(execCalls == 1 && !strcmp(execSerie, "tt1") && execPar.temporada == 1 && execPar.episodio == 9 && execVisto == 1);
  assert(trava_i(id)->m[0].e == 9 && nPush == 0 && nIlha == 0 && !diario_episodio(2, "tt1", 1, 9, &q));
  travajuntos_executar_com(NULL);

  // trava pausada nao propaga
  trava_definir_pausada(idTrava, 1); nIlha = 0;
  viu(1, 1, 6, DIARIO_ORIG_PLAYER, 0);
  assert(nIlha == 0 && !diario_episodio(2, "tt1", 1, 6, &q));
  // Separados nao propaga
  trava_definir_pausada(idTrava, 0); trava_definir_modo(idTrava, TRAVA_SEPARADOS);
  viu(1, 1, 7, DIARIO_ORIG_PLAYER, 0);
  assert(nIlha == 0 && !diario_episodio(2, "tt1", 1, 7, &q));
  assert(trava_por_id(idTrava));

  snprintf(cmd, sizeof cmd, "rm -rf '%s'", pasta); (void)!system(cmd);
  puts("travajuntos: ok");
  return 0;
}
#endif
