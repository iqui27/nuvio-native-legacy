#!/usr/bin/env bash
# Capítulos MKV e créditos no player, sem reprodução ou rede.
set -euo pipefail
cd "${1:-$(dirname "$0")/..}"
tmp=$(mktemp -d "${TMPDIR:-/tmp}/capitulos-creditos.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
sed -n '/^static double credEfetivo(void) {/,/^}/p; /^static int capitulosDoArquivo(/,/^}/p; /^int player_regra_proximo(/,/^}/p; /^static double credJanela[A-Za-z]*(/p; /^#define PLR_CAT_MIN_S/p; /^#define PLR_AVISO_MAX_S/p; /^int player_duracao_suspeita(/,/^}/p; /^int player_janela_proximo(/,/^}/p' src/player.c > "$tmp/player-test.inc"
cat > "$tmp/fixture.c" <<'C'
#include "capmkv.h"
#include "credfonte.h"
#include "dados.h"
#include "rede.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *dados_dir(void) { return ""; }
char *dados_caminho(char *d, unsigned n, const char *p) { (void)d; (void)n; (void)p; return NULL; }
// Sem credenciais ou fila local. Ler marcadores jamais deve publicar ou gravar.
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int dados_gravar(const char *nome, const char *conteudo) { (void)nome; (void)conteudo; abort(); }
int dados_apagar(const char *nome) { (void)nome; abort(); }
void dados_uuid(char *dst, unsigned n) { (void)dst; (void)n; abort(); }
void dados_fs_travar(void) {}
void dados_fs_liberar(void) {}
void dados_marcar_sujo(int x) { (void)x; }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; (void)r; abort(); }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
int mkvass_cabecalho(const char *u, unsigned char **b, long *n) { (void)u; (void)b; (void)n; abort(); }
char *rede_baixar_trecho_st(const char *u, int s, long long i, long long f, long *n,
    int *st, int *err, char *dest, unsigned cap) {
  (void)u; (void)s; (void)i; (void)f; (void)n; (void)st; (void)err; (void)dest; (void)cap; abort();
}
char *rede_baixar_trecho(const char *u, int s, long i, long f, long *n) {
  (void)u; (void)s; (void)i; (void)f; (void)n; abort();
}

double video_creditos_nomeado(void) { return capmkv_creditos_nomeado(); }
double video_creditos_ultimo(double d) { return capmkv_creditos_ultimo(d); }
double video_creditos(void) { abort(); }
static int video_pronto(void) { return 1; }
static int capitulosLigadosAqui(void) { return 1; }
static int ehCanal(void) { return 0; }
typedef struct { char imdb[24]; } CatItem;
static const CatItem *item(void) { return NULL; }
static const int epT = 1, epE = 1, duracaoReal = 1;
static const double duracaoSeg = 1000.0;
static const int comVideo = 1;
static double posSeg, credAvisadoEm, credAvisadoDur;
static int credFonteAtual, durPassouAvisado, semProxAvisado, credAvisado, durCurtaAvisado, credFimAvisado;
typedef struct { int ep; } CatEp;
static const CatEp *player_proximo_episodio(void) { static const CatEp ep = {2}; return &ep; }
static double player_velocidade_efetiva(void) { return 100; }
static int idxAtual(void) { return 0; }
static int cat_n_episodios(int i) { (void)i; return 2; }
static int desc_episodios_carregando(int i) { (void)i; return 0; }
static double catalogo = 1000.0;
double duracaoCatalogo(void) { return catalogo; }
double cred_aprendido_resto(const char *imdb) { (void)imdb; abort(); }
#include "player-test.inc"

static void caso(const char *nome, double inicio, double fim, double redeIni, double redeFim,
                 int duracaoPrimeiro, int nomeado, int origem, double esperadoIni, double esperadoFim) {
  const char *filtro = getenv("CASO");
  if (filtro && strcmp(filtro, nome)) return;
  MkvCap caps[] = {{0, "Part A"}, {600, "Part B"}, {inicio, "Capítulo III"}, {fim, "Part C"}};
  if (nomeado) strcpy(caps[2].nome, "Credits");
  MkvCap visiveis[MKV_MAX_CAPS];
  IntroTrecho rd = {redeIni, redeFim, INTRO_CREDITOS, 0, 0}, tr[8];
  capmkv_zerar();
  intro_desligar();
  intro_definir_duracao(duracaoPrimeiro ? duracaoSeg : 0.0, 0);
  if (redeFim > 0.0) intro_shot_rede(&rd, 1, &rd, 1);
  assert(capmkv_aplicar_ger(caps, 4, capmkv_geracao()));
  intro_definir_duracao(duracaoSeg, 0);
  assert(capmkv_creditos_nomeado() == (nomeado ? inicio : 0.0));
  int ncap = capitulosDoArquivo(visiveis, MKV_MAX_CAPS);
  assert(ncap == 2 + (inicio < duracaoSeg) + (fim < duracaoSeg));
  for (int i = 0; i < ncap; i++)
    assert(visiveis[i].inicio == caps[i].inicio && !strcmp(visiveis[i].nome, caps[i].nome));
  int n = intro_trechos(tr, 8), nCreditos = 0;
  double manualFim = 0.0, autoFim = 0.0;
  int tipo = 0;
  double amostra = redeFim > 0.0 ? redeIni + 1.0 : inicio + 1.0;
  int manual = intro_botao_config(amostra, 1.0, 1, 0, &manualFim, &tipo, 1, 1, 1, 0);
  int automatico = intro_auto_ativo(amostra, &autoFim, &tipo);
  double cred = credEfetivo();
  posSeg = esperadoIni - 1.0;
  int antes = player_janela_proximo(0.0);
  posSeg = esperadoIni;
  int proximo = player_janela_proximo(0.0);
  printf("RESULT %s: capítulos=%d intervalos=", nome, ncap);
  for (int i = 0; i < n; i++) {
    if (tr[i].tipo != INTRO_CREDITOS) continue;
    nCreditos++;
    printf("[%.0f,%.0f]%s", tr[i].inicio, tr[i].fim, tr[i].arquivo ? "(MKV)" : "(fonte)");
  }
  printf(" nCréditos=%d manual@%.0f=%.0f auto@%.0f=%.0f início=%.0f(%s) próximo@%.0f/%.0f=%d/%d\n",
         nCreditos, amostra, manualFim, amostra, autoFim, cred, cred_fonte_nome(credFonteAtual),
         esperadoIni - 1.0, esperadoIni, antes, proximo);
  fflush(stdout);
  assert(nCreditos == (esperadoFim > 0.0));
  assert(manual == (esperadoFim > 0.0) && manualFim == esperadoFim);
  assert(automatico == manual && autoFim == esperadoFim);
  if (nCreditos)
    for (int i = 0; i < n; i++)
      if (tr[i].tipo == INTRO_CREDITOS) assert(tr[i].inicio == esperadoIni && tr[i].fim == esperadoFim);
  assert(cred == esperadoIni && credFonteAtual == origem);
  assert(!antes && proximo);
}
// Network has only a PREVIEW (980-995 s), the file's "Credits" chapter starts
// past the reported 1000 s. A preview times Up next but does not confirm the
// duration: only the catalogue can, so below 80% of it the chapter stays and
// still disproves the duration (no watched at 90%).
static void casoPrevia(const char *nome, double catalogoSeg, int origem, double esperadoIni) {
  const char *filtro = getenv("CASO");
  if (filtro && strcmp(filtro, nome)) return;
  MkvCap caps[] = {{0, "Part A"}, {600, "Part B"}, {1310, "Credits"}, {1400, "Part C"}};
  IntroTrecho rd = {980, 995, INTRO_PREVIA, 0, 0};
  catalogo = catalogoSeg;
  capmkv_zerar();
  intro_desligar();
  intro_definir_duracao(0.0, 0);
  intro_shot_rede(&rd, 1, &rd, 1);
  assert(capmkv_aplicar_ger(caps, 4, capmkv_geracao()));
  intro_definir_duracao(duracaoSeg, 0);
  int previa = 0;
  assert(intro_creditos_seg_previa(&previa) == 980.0 && previa);
  double cred = credEfetivo();
  int contradiz = cred > 1.0 && cred - duracaoSeg > intro_creditos_janela(duracaoSeg);
  printf("RESULT %s: catálogo=%.0f início=%.0f(%s) contradiz=%d\n",
         nome, catalogoSeg, cred, cred_fonte_nome(credFonteAtual), contradiz);
  fflush(stdout);
  assert(cred == esperadoIni && credFonteAtual == origem);
  assert(contradiz == (origem == CRED_FONTE_CAPITULO));
  catalogo = 1000.0;
}
int main(void) {
  caso("dentro", 940, 985, 943, 985, 0, 1, CRED_FONTE_CAPITULO, 940, 985);
  caso("folga-10s", 985, 1010, 988, 998, 0, 1, CRED_FONTE_CAPITULO, 985, 1010);
  caso("começa-fora", 1015, 1083, 929, 983, 0, 1, CRED_FONTE_INTRODB, 929, 983);
  caso("termina-fora-distante", 985, 1020, 940, 974, 0, 1, CRED_FONTE_INTRODB, 940, 974);
  caso("termina-fora-próximo-duração-tardia", 985, 1015, 960, 990, 0, 1, CRED_FONTE_INTRODB, 960, 990);
  caso("termina-fora-próximo-duração-primeiro", 985, 1015, 960, 990, 1, 1, CRED_FONTE_INTRODB, 960, 990);
  caso("sem-nome-duração-tardia", 985, 1015, 960, 990, 0, 0, CRED_FONTE_INTRODB, 960, 990);
  caso("sem-alternativa", 985, 1015, 0, 0, 0, 1, CRED_FONTE_CAPITULO, 985, 0);
  casoPrevia("prévia-catálogo-1400", 1400, CRED_FONTE_CAPITULO, 1310);
  casoPrevia("prévia-sem-catálogo", 0, CRED_FONTE_CAPITULO, 1310);
  casoPrevia("prévia-catálogo-1100", 1100, CRED_FONTE_INTRODB, 980);
  return 0;
}
C
flags=()
if [[ ${SANITIZE:-1} = 1 ]]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
"${CC:-cc}" "${flags[@]}" -DNV_SHOT_HOOKS \
  -O1 -g -Isrc src/js.c src/credfonte.c src/segfontes.c src/intro.c src/introcontrib.c src/capmkv.c src/mkv.c \
  "$tmp/fixture.c" -pthread -lm -o "$tmp/fixture"
"$tmp/fixture"
