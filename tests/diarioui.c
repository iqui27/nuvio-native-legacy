// Testes unitarios e de interacao do Diario Visual (Proposta B: Revista do Mes).
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "diario.h"
#include "diarioui.h"
#include "dormiu.h"
#include "ajustes.h"
#include "corviva.h"
#include "gfx.h"
#include "idioma.h"
#include "menu.h"
#include "modal21.h"
#include "perfis.h"
#include "plrui.h"
#include "ponteiro.h"
#include "simkl.h"
#include "tex_cache.h"
#include "text.h"
#include "trakt.h"
#include "perftv.h"

#ifndef DIARIO_ORIG_SIMKL
#define DIARIO_ORIG_SIMKL 's'
#endif

#ifdef NV_DIARIOUI_SEM_NUVEM_H
typedef struct {
  int disponivel, ligado, sincronizando, pendentes, erro;
  long long ultimaSync, revisao;
} DiarioNuvemStatus;
void diarionuvem_status(DiarioNuvemStatus *s);
void diarionuvem_sincronizar_agora(void);
#else
#include "diarionuvem.h"
#endif

// Test hooks expostos apenas sob -DNV_DIARIOUI_TEST
extern long long diarioui_relogio_teste;
int diarioui_teste_n(void);
int diarioui_teste_item(int i, DiarioEntrada *s);
void diarioui_teste_mes(int *ano, int *mes);
int diarioui_teste_filtro(void);
int diarioui_teste_pagina(void);
int diarioui_teste_paginas_total(void);
int diarioui_teste_folha(void);
int diarioui_teste_zona(int *foco);
int diarioui_teste_mural_sel(void);
int diarioui_teste_filtro_contagem(int f);
unsigned diarioui_teste_alternar_tag(unsigned tags, int idx, int lim);
int diarioui_teste_acoes_folha(int *ids, int max);

// ------------------------------------------------------------------ stubs

typedef struct {
  char nome[128];
  char *dados;
} ArqMem;

static ArqMem fsArqs[32];
static int fsN;
static int gPerfil = 1;
static uint64_t gSessao = 1;
static int gMenuTopo = 0;
static int gReduzida = 1;
static int gVidro = 0;
static int gModalDesenhado = 0;
static float gModalAlpha = 0.0f;
static int gModalBtnChamadas = 0;
static int gModalBtnDesabilitados = 0;
static int gSyncFocado;
static int gModalIlha, gFocosPintados, gTintasFoco;
static int gNuvemDefinirChamadas = 0;
static int gNuvemPedirDesligar = 0;
static float gEscalaTxt = 1.0f;
static int gTraktAtivo = 1, gTraktAg = 0, gTraktRec = 0, gTraktMorta = 0;
static int gSimklAtivo = 1, gSimklAg = 0;
static DiarioNuvemStatus gNuvemSt = { 1, 1, 0, 2, 0, 1700000000LL, 1 };
static int gSyncChamadas = 0;
static int gPonteiroOcultarChamadas = 0;
static int gPonteiroCamadas = 0;
static int gFalharNovo = 0;
static int gIlhaAvisos = 0;
static int gIlhaTipo = -1;
static char gIlhaTexto[256];

typedef struct {
  float x, y, w, h;
  int camada;
  PonteiroFn focar, ativar;
  int dadoA, dadoB;
} AlvoPtr;

static AlvoPtr gAlvos[256];
static int gNAlvos;
static int gCapturarAlvos;
static float gMaxHdrDir = 0.0f;

static void fsZerar(void) {
  int i;
  for (i = 0; i < fsN; i++) free(fsArqs[i].dados);
  memset(fsArqs, 0, sizeof fsArqs);
  fsN = 0;
}

int perfis_ativo(void) { return gPerfil; }
uint64_t perfis_sessao_geracao(void) { return gSessao; }
int perfis_sessao_atual(uint64_t g) { return g == gSessao; }

char *dados_ler(const char *nome) {
  int i;
  if (!nome) return NULL;
  for (i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome) && fsArqs[i].dados) {
      size_t n = strlen(fsArqs[i].dados);
      char *c = malloc(n + 1);
      if (c) memcpy(c, fsArqs[i].dados, n + 1);
      return c;
    }
  }
  return NULL;
}

static int gGravDiario;
int dados_gravar(const char *nome, const char *conteudo) {
  int i;
  size_t n;
  char *c;
  if (!nome || !conteudo) return 0;
  if (!strncmp(nome, "diario-u", 8)) gGravDiario++;
  if (gFalharNovo && strstr(nome, "-novo")) return 0;
  n = strlen(conteudo);
  c = malloc(n + 1);
  if (!c) return 0;
  memcpy(c, conteudo, n + 1);
  for (i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      free(fsArqs[i].dados);
      fsArqs[i].dados = c;
      return 1;
    }
  }
  if (fsN >= 32) { free(c); return 0; }
  snprintf(fsArqs[fsN].nome, sizeof fsArqs[fsN].nome, "%s", nome);
  fsArqs[fsN].dados = c;
  fsN++;
  return 1;
}

int dados_gravar_leve(const char *nome, const char *conteudo) {
  return dados_gravar(nome, conteudo);
}

int dados_apagar(const char *nome) {
  int i;
  if (!nome) return 0;
  for (i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      free(fsArqs[i].dados);
      fsArqs[i] = fsArqs[--fsN];
      return 1;
    }
  }
  return 0;
}

void diarionuvem_status(DiarioNuvemStatus *s) {
  if (s) *s = gNuvemSt;
}

void diarionuvem_sincronizar_agora(void) {
  gSyncChamadas++;
}

void diarionuvem_definir(int ligado) {
  gNuvemDefinirChamadas++;
  gNuvemSt.ligado = ligado ? 1 : 0;
}

void diarionuvem_pedir_desligar(void) {
  assert(!diarioui_cobre_ilha());
  gNuvemPedirDesligar++;
}

int trakt_ativo(void) { return gTraktAtivo; }
int trakt_aguardando(void) { return gTraktAg; }
int trakt_recusada(void) { return gTraktRec; }
int trakt_sessao_e_morta(void) { return gTraktMorta; }
static int gSyncTrakt, gSyncSimkl, gSyncReacao;
static unsigned gSemProva;
static int gAvisosReconectar;
static int outboxTem(const char *destino, const char *imdb, int nota) {
  // a intencao duravel agora vive no journal do Diario: linha da ocorrencia
  // com a nota E revisao/bit de provedor gravados no mesmo registro
  char chave[160], notaStr[10];
  int i;
  snprintf(chave, sizeof chave, "%s\t", imdb);
  snprintf(notaStr, sizeof notaStr, "\t%d\t", nota);
  for (i = 0; i < fsN; i++)
    if (!strncmp(fsArqs[i].nome, "diario-pend-u", 13) && fsArqs[i].dados &&
        strstr(fsArqs[i].dados, chave) && strstr(fsArqs[i].dados, notaStr)) {
      char *pb = strstr(fsArqs[i].dados, "\tP");
      char *pr = strstr(fsArqs[i].dados, "\tR");
      if (pb && pr && pb[2] != '0') {
        int bits = atoi(pb + 2);
        int quer = !strcmp(destino, "trakt") ? 1 : 2;
        if (bits & quer) return 1;
      }
    }
  return 0;
}
// Prova de ordenacao do write-ahead: no instante em que o provedor e
// chamado, a intencao ja esta duravel — fechar o app antes desta chamada
// nao perde a nota. As chamadas diretas da ficha tambem burlariam essa prova.
static int gForaDeOrdem;
int trakt_avaliar(const char *imdb, const char *tipo, int nota) {
  (void)tipo; (void)imdb; (void)nota;
  gForaDeOrdem++;
  gSyncTrakt++; return 1;
}
int trakt_avaliar_rev(const char *imdb, const char *tipo, int nota, int perfil, unsigned long long rev,
                      const char *hexDono, const char *vinculo, int conferirRemota) {
  (void)conferirRemota;
  (void)tipo; (void)perfil; (void)hexDono; (void)vinculo;
  // prova de ordenacao: quando o Diario despacha, a intencao ja esta duravel
  // no journal com ESTA revisao — o id aqui pode vir com ":T:E"
  { char base[64]; snprintf(base, sizeof base, "%s", imdb);
    { char *c = strchr(base, ':'); if (c) *c = 0; }
    if (!outboxTem("trakt", base, nota) || !rev) gForaDeOrdem++; }
  gSyncTrakt++; return 1;
}
int simkl_ativo(void) { return gSimklAtivo; }
int simkl_aguardando(void) { return gSimklAg; }
int simkl_avaliar(const char *imdb, const char *tipo, int nota) {
  (void)tipo; (void)imdb; (void)nota;
  gForaDeOrdem++;
  gSyncSimkl++; return 1;
}
int simkl_avaliar_rev(const char *imdb, const char *tipo, int nota, int perfil, unsigned long long rev,
                      const char *hexDono, const char *vinculo, int conferirRemota) {
  (void)conferirRemota;
  (void)tipo; (void)perfil; (void)hexDono; (void)vinculo;
  { char base[64]; snprintf(base, sizeof base, "%s", imdb);
    { char *c = strchr(base, ':'); if (c) *c = 0; }
    if (!outboxTem("simkl", base, nota) || !rev) gForaDeOrdem++; }
  gSyncSimkl++; return 1;
}

// diarioui.c importa reacao_nota_sincronizar como opcional (weak_import no
// Mach-O). O ld do macOS ainda exige o simbolo ao ligar este executavel de
// teste, que nao liga reacao.c; o stub cobre os dois sistemas.
void reacao_nota_sincronizar(const char *imdb, int nota) { (void)imdb; (void)nota; gSyncReacao++; }

int ilha_modal_aberto(void) { return gModalIlha; }
void ilha_avisar(const char *chave, int tipo, const char *icone,
                 const char *texto, unsigned ms, int tecla) {
  (void)chave; (void)icone; (void)ms; (void)tecla;
  gIlhaAvisos++;
  gIlhaTipo = tipo;
  snprintf(gIlhaTexto, sizeof gIlhaTexto, "%s", texto ? texto : "");
}

const char *i18n(const char *s) { return s ? s : ""; }

void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
float ajustes_acento_tinta(float *r, float *g, float *b) { if (r) *r = 0.2f; if (g) *g = 0.6f; if (b) *b = 1.0f; return 0.0f; }
void ajustes_acento_marca(float *r, float *g, float *b) { *r = 0.4f; *g = 0.8f; *b = 1.0f; }
int ajustes_tinta_foco(void) { gTintasFoco++; return 20; }
int ajustes_animacoes_reduzidas_usuario(void) { return gReduzida; }
int ajustes_idioma(void) { return 0; }
int ajustes_menu_topo(void) { return gMenuTopo; }
int ajustes_vidro(void) { return gVidro; }
float ajustes_vidro_opacidade(void) { return 0.78f; }
GLuint tex_obter_logo_larg_qualquer(const char *c, float l) { (void)c; (void)l; return 0; }
int tex_marca_escura(const char *c) { (void)c; return 0; }
int ajustes_foco_acento(void) { return 0; }
int ajustes_foco_branco(void) { return 1; }
void ajustes_area_conteudo(float padEsq, float padDir, float *x, float *w) {
  if (x) *x = padEsq;
  if (w) *w = 1920.0f - padEsq - padDir;
}

int menu_pilula_rect(float *x, float *y, float *w, float *h) {
  if (x) *x = 1640.0f;
  if (y) *y = 32.0f;
  if (w) *w = 216.0f;
  if (h) *h = 60.0f;
  return 1;
}
float menu_pilula_alfa(void) { return 1.0f; }

int perftv_enabled = 0, perftv_uploads = 0;
float gfx_tex_aspect_atual = 0.0f;
int gfx_vidro_camada = 0;
unsigned gfx_quadro_n;
int gfx_vidro_sem_aro = 0;
GLuint gfx_modal_blur_obter(void) { return 0; }
GLuint gfx_vidro_fonte_fixa(GLuint f) { (void)f; return 0; }
int gfx_efeitos_leves(void) { return 0; }
void gfx_degrade_radial(GfxRect r, float cx, float cy, float rx, float ry,
                        int n, const float *pos, const unsigned *cor) {
  (void)r; (void)cx; (void)cy; (void)rx; (void)ry; (void)n; (void)pos; (void)cor;
}
int gfx_foco_placa(GfxRect r, float raio, float foco, float a) {
  (void)r; (void)raio;
  if (foco > .01f && a > 0.f) gFocosPintados++;
  return 1;
}
int gfx_efeitos_minimos(void) { return 0; }
static int gOffline;
int rede_saude_offline(void) { return gOffline; }
int ajustes_relogio_12h(void) { return 0; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
float modal21_cabecalho(GfxRect box, float padX, float topoY, const char *titulo,
                        const char *hora, const char *inicial, unsigned corBadge, float a) {
  (void)box; (void)padX; (void)titulo; (void)hora; (void)inicial; (void)corBadge; (void)a;
  return topoY + 48.0f;
}
int ajustes_vidro_contorno(void) { return 1; }

void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco,
              float cr0, float p0, float p1, float r0, float g0, float b0, float a) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)cr0;
  (void)p0; (void)p1; (void)r0; (void)g0; (void)b0; (void)a;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alcance,
                   float cr, float cg, float cb, float a) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alcance;
  (void)cr; (void)cg; (void)cb; (void)a;
}
void gfx_vidro(GfxRect r, float raio, int tipo, float cinza, float dens, float a) {
  (void)r; (void)raio; (void)tipo; (void)cinza; (void)dens; (void)a;
}
void gfx_material_tv(GfxRect r, float raio, int papel, float a) { (void)r; (void)raio; (void)papel; (void)a; }
void gfx_vidro_cobrir(void) {}
void gfx_vidro_elevacao(GfxRect r, float foco, float a) { (void)r; (void)foco; (void)a; }
void gfx_sombra_sob(GfxRect s, float foco, float parx, float raio,
                    float cr, float cg, float cb, float ca,
                    GfxRect painel, float raioPx, float alfaPainel) {
  (void)s; (void)foco; (void)parx; (void)raio;
  (void)cr; (void)cg; (void)cb; (void)ca;
  (void)painel; (void)raioPx; (void)alfaPainel;
}
void gfx_veu_base(GfxRect card, float raio, float fracao, float alfa) {
  (void)card; (void)raio; (void)fracao; (void)alfa;
}
float gfx_vidro_opacidade(void) { return 0.78f; }
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca;
}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  GfxRecorteAnt a;
  (void)x; (void)y; (void)w; (void)h;
  memset(&a, 0, sizeof a);
  return a;
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_txt(void) { return gEscalaTxt; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
float gfx_escala_tela_txt(void) { return 1.0f; }
void gfx_escala_sair(float anterior) { (void)anterior; }

TxtEstilo txt_papel(int corpo, int peso) {
  (void)corpo;
  (void)peso;
  return TXT_G21B;
}
TxtEstilo txt_papel_vod(int corpo, int peso) {
  (void)corpo;
  (void)peso;
  return TXT_G21B;
}

TxtFamilia txt_fonte_interface(void) { return TXT_FAMILIA_INTER; }
int txt_largura_familia(TxtEstilo estilo, const char *s, TxtFamilia f) {
  (void)f;
  return txt_largura(estilo, s);
}
int txt_largura(TxtEstilo estilo, const char *s) {
  (void)estilo;
  return s ? (int)strlen(s) * 11 : 0;
}
static const char *gProcura;            // conta as linhas da tela que comecam assim
static int gAchou;
static TxtLinha linhaFalsa(const char *s) {
  TxtLinha l;
  if (s && gProcura && !strncmp(s, gProcura, strlen(gProcura))) gAchou++;
  if (s && !strcmp(s, "Para enviar novas notas, reconecte em Ajustes"))
    gAvisosReconectar++;
  memset(&l, 0, sizeof l);
  l.tex = 1;
  l.w = s ? (int)strlen(s) * 11 : 0;
  l.h = 28;
  return l;
}
TxtLinha txt_linha(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  return linhaFalsa(s);
}
TxtLinha txt_linha_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  return linhaFalsa(s);
}
TxtLinha txt_linha_corta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l = linhaFalsa(s);
  if ((float)l.w > maxW && maxW > 0) l.w = (int)maxW;
  return l;
}
TxtLinha txt_linha_corta_bruta(TxtEstilo estilo, const char *s, int r, int g, int b, int a, float maxW) {
  (void)estilo; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l = linhaFalsa(s);
  if ((float)l.w > maxW && maxW > 0) l.w = (int)maxW;
  return l;
}
void menu_avatar_d21(float x, float y, float size, float alpha) { (void)x; (void)y; (void)size; (void)alpha; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float alpha) {
  (void)l; (void)x; (void)y; (void)alpha;
}
void txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float alpha) {
  (void)l; (void)x; (void)y; (void)cr; (void)cg; (void)cb; (void)alpha;
}
float txt_bloco(TxtEstilo estilo, const char *s, int r, int g, int b,
                float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)larg; (void)alpha;
  return leading * (float)(maxLinhas > 0 ? 1 : 1);
}
float txt_bloco_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)larg; (void)alpha; (void)maxLinhas;
  return leading;
}
float txt_bloco_corta_bruto(TxtEstilo estilo, const char *s, int r, int g, int b,
                            float x, float y, float largura, float leading, float alfa, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)largura; (void)alfa; (void)maxLinhas;
  return leading;
}
float txt_bloco_corta(TxtEstilo estilo, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)estilo; (void)s; (void)r; (void)g; (void)b;
  (void)x; (void)y; (void)larg; (void)alpha; (void)maxLinhas;
  return leading;
}

void plrui_material(GfxRect r, float raioPx, int modal, float a) {
  if (modal) { gModalDesenhado++; gModalAlpha = a; }
  (void)r; (void)raioPx; (void)modal; (void)a;
}
void plrui_material_plano(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
void plrui_linha_foco(GfxRect r, float raioPx, float a) {
  (void)r; (void)raioPx;
  if (a > 0.0f) gFocosPintados++;
}
void plrui_pilula_foco(GfxRect r, float a) { (void)r; if (a > 0.0f) gFocosPintados++; }
void plrui_botao_repouso(GfxRect r, float a) { (void)r; (void)a; }
float plrui_botao_largura(const char *rotulo, const char *icone) {
  return (float)txt_largura(TXT_G21B, rotulo) + (icone ? 82.0f : 56.0f);
}
float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  (void)x; (void)y; (void)foco; (void)a;
  return plrui_botao_largura(rotulo, icone);
}
float modal21_botao_largura(const char *rotulo, const char *icone) {
  return (float)txt_largura(TXT_G21B, rotulo) + (icone ? 82.0f : 56.0f);
}
float modal21_botao(GfxRect r, const char *rotulo, const char *icone, int focado, int estilo, float a) {
  if (focado && a > 0.0f) gFocosPintados++;
  if (!strcmp(rotulo, "Sincronizar agora")) gSyncFocado = focado;
  gModalBtnChamadas++;
  if (estilo == 2) gModalBtnDesabilitados++;
  return r.w > 0.0f ? r.w : modal21_botao_largura(rotulo, icone);
}
float plrui_kicker(const char *s, float x, float y, int r, int g, int b, float a) {
  (void)s; (void)x; (void)y; (void)r; (void)g; (void)b; (void)a;
  return 24.0f;
}
float plrui_dicas(const char *const *teclas, const char *const *rotulos, int n,
                  float xDir, float yc, int mostrar, float a) {
  (void)teclas; (void)rotulos; (void)n; (void)xDir; (void)yc; (void)mostrar; (void)a;
  return 0.0f;
}
float plrui_seg_ex(const char *const *rotulos, const int *contagem, int n, int escolhido,
                   float sel, float ed, float x, float y, float a, int fundo) {
  (void)rotulos; (void)contagem; (void)n; (void)escolhido; (void)sel; (void)ed;
  (void)x; (void)y; (void)a; (void)fundo;
  return 720.0f;
}
void plrui_decimal(char *s) { (void)s; }
void plrui_limpar_sep(char *s) { (void)s; }
int plrui_tinta(void) { return 20; }

GLuint tex_obter_larg(const char *caminho, float largLayout) {
  (void)largLayout;
  return (caminho && caminho[0]) ? 1u : 0u;
}
float tex_aspecto(const char *caminho) { (void)caminho; return 2.0f / 3.0f; }

int ponteiro_mouse(void) { return 0; }
void ponteiro_ocultar(void) { gPonteiroOcultarChamadas++; }
int ponteiro_evento(const SDL_Event *e, void (*entregar)(const SDL_Event *)) {
  (void)e; (void)entregar; return 0;
}
void ponteiro_camada(void) { gPonteiroCamadas++; }
void ponteiro_alvo(float x, float y, float w, float h,
                   PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (!gCapturarAlvos || gNAlvos >= 256) return;
  gAlvos[gNAlvos++] = (AlvoPtr){ x, y, w, h, gPonteiroCamadas, focar, ativar, a, b };
  if (y < 96.0f && w < 1900.0f && x + w > gMaxHdrDir) gMaxHdrDir = x + w;
}

// ------------------------------------------------------------------ helpers

// Cena, veus, sombra e escala do foco: aqui so importa a logica.
Uint32 SDL_GetTicks(void) { return 100; }
GLuint tex_obter_hero(const char *c) { (void)c; return 0; }
int ajustes_animacoes_reduzidas(void) { return gReduzida; }
void gfx_transformar(float cx, float cy, float e, float dx, float dy) { (void)cx; (void)cy; (void)e; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
int gfx_transformado(void) { return 0; }
// A placa do foco (pn_foco) e o unico degrade destas telas.
void gfx_degrade(GfxRect r, float raio, int h, int n, const float *p, const unsigned *c) { (void)r; (void)raio; (void)h; (void)n; (void)p; (void)c; if (raio > 0) gFocosPintados++; }
void gfx_sombra_caixa_sob(GfxRect r, float raio, float dx, float dy, float b, unsigned c, float a) { (void)r; (void)raio; (void)dx; (void)dy; (void)b; (void)c; (void)a; }

static long long dataLocal(int ano, int mes, int dia, int h, int m) {
  struct tm tm;
  memset(&tm, 0, sizeof tm);
  tm.tm_year = ano - 1900;
  tm.tm_mon = mes - 1;
  tm.tm_mday = dia;
  tm.tm_hour = h;
  tm.tm_min = m;
  tm.tm_isdst = -1;
  return (long long)mktime(&tm);
}

static void tecla(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.keysym.sym = k;
  diarioui_evento(&ev);
}

static void teclaRep(SDL_Keycode k) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN;
  ev.key.repeat = 1;
  ev.key.keysym.sym = k;
  diarioui_evento(&ev);
}

static void desenharQuadro(void) {
  gNAlvos = 0;
  gPonteiroCamadas = 0;
  gMaxHdrDir = 0.0f;
  gModalDesenhado = 0;
  gModalAlpha = 0.0f;
  gSyncFocado = 0;
  gFocosPintados = gTintasFoco = 0;
  gCapturarAlvos = 1;
  diarioui_atualizar(0.016f, 100);
  diarioui_desenhar(100);
  gCapturarAlvos = 0;
}

static void addEntrada(const char *id, char tipo, int t, int e, long long q,
                       unsigned char nota10, unsigned short flags,
                       unsigned short tags, int dormiuSeg, int durSeg,
                       char origem, unsigned cor, unsigned comPerfis,
                       const char *titulo) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = tipo;
  d.temporada = t;
  d.episodio = e;
  d.quando = q;
  d.nota10 = nota10;
  d.flags = flags;
  d.tags = tags;
  d.dormiuSeg = dormiuSeg;
  d.durSeg = durSeg;
  d.origem = origem;
  d.cor = cor;
  d.comPerfis = comPerfis;
  assert(diario_adicionar(0, &d) >= 0);
  if (titulo) diario_nome_definir(id, titulo, 2024, "https://img/p.jpg");
}

static void iniciarCenario(const char *dono) {
  diario_esquecer();
  fsZerar();
  gPerfil = 1;
  gMenuTopo = 0;
  gEscalaTxt = 1.0f;
  gSyncChamadas = 0;
  gFalharNovo = 0;
  gIlhaAvisos = 0;
  gIlhaTipo = -1;
  gIlhaTexto[0] = 0;
  gNuvemDefinirChamadas = 0;
  gNuvemPedirDesligar = 0;
  gReduzida = 1;
  gVidro = 0;
  gNuvemSt = (DiarioNuvemStatus){ 1, 1, 0, 2, 0, 1700000000LL, 1 };
  diarioui_teste_sync_sim(0, 0, NULL, 0, 0, NULL, 0, 0, 0, 0, 0);
  diario_dono(dono);
  diario_iniciar();
  diarioui_relogio_teste = dataLocal(2026, 10, 30, 18, 0);
}

// ------------------------------------------------------------------ testes

static int focoEm(const char *chave) {
  if (!strcmp(diarioui_foco_chave(), chave)) return 1;
  fprintf(stderr, "foco %s, esperado %s\n", diarioui_foco_chave(), chave);
  return 0;
}

// A fita, os filtros, os botoes, a nota e as tags, so com o controle.
static void testeFita(void) {
  DiarioEntrada it;
  iniciarCenario("conta-fita");
  addEntrada("tt1001", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 1, 20, 0), 0, 0, 0, 0, 7200, DIARIO_ORIG_PLAYER, 0, 0, "Primeiro");
  for (int e = 1; e <= 3; e++)
    addEntrada("tt1002", DIARIO_SERIE, 1, e, dataLocal(2026, 10, 2, 17 + e, 0), 0, 0, 0, 0, 2400, DIARIO_ORIG_PLAYER, 0, 0, "Segundo");
  addEntrada("tt1002", DIARIO_SERIE, 1, 4, dataLocal(2026, 10, 5, 20, 0), 0, 0, 0, 0, 2400, DIARIO_ORIG_PLAYER, 0, 0, "Segundo");
  addEntrada("tt1003", DIARIO_FILME, 0, 0, dataLocal(2026, 9, 9, 20, 0), 0, 0, 0, 0, 7200, DIARIO_ORIG_PLAYER, 0, 0, "Outubro");
  diarioui_abrir();
  // Tres episodios do mesmo dia sao um cartaz so; outro dia, outro cartaz.
  assert(diarioui_teste_fita_n() == 3 && diarioui_teste_fita_sel() == 2);
  assert(diarioui_teste_filtro_contagem(0) == 3 && diarioui_teste_filtro_contagem(1) == 1 && diarioui_teste_filtro_contagem(2) == 2);
  assert(focoEm("diario:tt1002:1:4"));
  tecla(SDLK_LEFT); assert(focoEm("diario:tt1002:1:3"));
  tecla(SDLK_UP); assert(focoEm("diario:acao:ver"));
  tecla(SDLK_UP); assert(focoEm("diario:filtro:tudo"));
  tecla(SDLK_RIGHT); assert(focoEm("diario:filtro:filmes") && diarioui_teste_fita_sel() == 0);
  tecla(SDLK_RIGHT); assert(focoEm("diario:filtro:series") && diarioui_teste_fita_sel() == 1);
  tecla(SDLK_RIGHT); assert(focoEm("diario:cofre") && diarioui_teste_filtro() == 0);
  tecla(SDLK_RETURN); assert(diarioui_teste_folha() == 3);
  tecla(SDLK_ESCAPE); assert(diarioui_teste_folha() == 0);
  tecla(SDLK_UP); assert(focoEm("diario:mes"));
  tecla(SDLK_RIGHT); assert(focoEm("diario:mes"));               // nao ha mes no futuro
  tecla(SDLK_LEFT); assert(focoEm("diario:mes") && diarioui_teste_fita_n() == 1);
  tecla(SDLK_RIGHT); assert(diarioui_teste_fita_n() == 3);
  // OK no mes abre o calendario; OK num dia volta a fita parada nele.
  tecla(SDLK_RETURN); assert(diarioui_teste_folha() == 4 && focoEm("dias:1"));
  tecla(SDLK_UP); tecla(SDLK_LEFT); assert(focoEm("dias:1"));
  tecla(SDLK_RIGHT); desenharQuadro(); tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 0 && focoEm("diario:tt1002:1:3"));
  tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_RETURN); tecla(SDLK_LEFT); tecla(SDLK_RETURN);
  tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_UP); assert(focoEm("diario:mes"));
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); assert(focoEm("diario:tt1001"));   // para a frente, o mes comeca do dia 1
  // Repetir a seta na ponta nao troca de mes; apertar de novo troca.
  teclaRep(SDLK_LEFT); assert(focoEm("diario:tt1001"));
  tecla(SDLK_LEFT); assert(focoEm("diario:tt1003"));
  tecla(SDLK_RIGHT); assert(focoEm("diario:tt1001"));

  // Nota: a escada, as tags (no maximo tres) e os favoritos.
  tecla(SDLK_RETURN); tecla(SDLK_RIGHT); assert(focoEm("diario:acao:nota"));
  tecla(SDLK_RETURN); assert(diarioui_teste_folha() == 1 && focoEm("nota:0"));
  for (int i = 0; i < 12; i++) tecla(SDLK_RIGHT);
  assert(focoEm("nota:10"));
  tecla(SDLK_LEFT);
  int sync = gSyncReacao;
  tecla(SDLK_DOWN);                                              // sair da escada guarda
  assert(diario_titulo(0, "tt1001", &(DiarioTitulo){0}) && diario_entrada(0, 1, &it) && it.nota10 == 9 && gSyncReacao == sync + 1);
  assert(focoEm("nota:tag:0"));
  for (int i = 0; i < 4; i++) { tecla(SDLK_RETURN); tecla(SDLK_RIGHT); }
  assert(diario_entrada(0, 1, &it) && it.tags == 7);             // a quarta nao entra
  for (int i = 0; i < 3; i++) tecla(SDLK_DOWN);
  assert(focoEm("nota:coracao"));
  tecla(SDLK_RETURN); assert(diario_entrada(0, 1, &it) && (it.flags & DIARIO_F_CORACAO));
  tecla(SDLK_LEFT); assert(focoEm("nota:salvar"));
  tecla(SDLK_RETURN); assert(diarioui_teste_folha() == 0);

  // Com a Ilha aberta por cima, nada aqui responde nem mostra foco.
  for (int i = 0; i < 40; i++) desenharQuadro();
  assert(gNAlvos > 0 && gFocosPintados == 1);
  gModalIlha = 1;
  desenharQuadro(); assert(!gNAlvos && !gFocosPintados);
  gModalIlha = 0;
  desenharQuadro(); assert(gNAlvos > 0 && gFocosPintados == 1);
  tecla(SDLK_ESCAPE); assert(diarioui_quer_sair());
  diarioui_fechar();
  diario_esquecer();
  fsZerar();
}

static int naTela(const char *s) {
  gProcura = s; gAchou = 0;
  desenharQuadro();
  gProcura = NULL;
  return gAchou;
}

static int vezDe(int ep, DiarioEntrada *s) {
  for (int i = 0; i < diarioui_teste_n(); i++) if (diarioui_teste_item(i, s) && s->episodio == ep) return 1;
  return 0;
}

// O cartaz junta os episodios do dia; as Opcoes chegam a cada um deles.
static void testeVezesDoDia(void) {
  DiarioEntrada it;
  iniciarCenario("conta-vezes");
  for (int e = 1; e <= 3; e++)
    addEntrada("tt2001", DIARIO_SERIE, 1, e, dataLocal(2026, 10, 12, 17 + e, 0), 0, 0, 0, 0, 2400, DIARIO_ORIG_PLAYER, 0, 0, "Maratona");
  diarioui_abrir();
  assert(diarioui_teste_fita_n() == 1 && focoEm("diario:tt2001:1:3"));
  tecla(SDLK_RETURN);
  for (int i = 0; i < 3; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); assert(diarioui_teste_folha() == 2 && focoEm("acao:episodio"));
  assert(naTela("S1 · E3 · 3 de 3"));
  tecla(SDLK_RIGHT); assert(naTela("S1 · E3 · 3 de 3"));          // o ultimo do dia
  tecla(SDLK_LEFT); assert(naTela("S1 · E2 · 2 de 3"));
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); assert(naTela("S1 · E1 · 1 de 3"));
  tecla(SDLK_RETURN); assert(naTela("S1 · E2 · 2 de 3"));         // OK (e o toque) passa para o seguinte

  // Nota no do meio; os outros ficam como estavam, e a folha nao troca de vez.
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); assert(focoEm("acao:nota"));
  tecla(SDLK_RETURN);
  for (int i = 0; i < 8; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_DOWN);
  desenharQuadro(); desenharQuadro();
  for (int i = 0; i < 4; i++) tecla(SDLK_DOWN);
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  assert(vezDe(2, &it) && it.nota10 == 8 && (it.flags & DIARIO_F_CORACAO));
  assert(naTela("Nos favoritos"));
  assert(vezDe(1, &it) && !it.nota10 && vezDe(3, &it) && !it.nota10 && !(it.flags & DIARIO_F_CORACAO));
  tecla(SDLK_ESCAPE);

  // Mudar o dia do primeiro: ele vira cartaz proprio e o foco fica na Data.
  assert(focoEm("diario:acao:acoes"));
  tecla(SDLK_RETURN); tecla(SDLK_LEFT); tecla(SDLK_LEFT);
  tecla(SDLK_DOWN); assert(focoEm("acao:data"));
  tecla(SDLK_LEFT); assert(focoEm("acao:data"));
  desenharQuadro();
  tecla(SDLK_UP); assert(focoEm("acao:data"));
  assert(vezDe(1, &it) && it.quando == dataLocal(2026, 10, 11, 18, 0));
  tecla(SDLK_ESCAPE); desenharQuadro();
  assert(diarioui_teste_fita_n() == 2 && diarioui_teste_fita_sel() == 0);

  // Apagar um do dia deixa o outro.
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT); assert(focoEm("diario:tt2001:1:3"));
  tecla(SDLK_RETURN);
  for (int i = 0; i < 3; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); tecla(SDLK_LEFT);
  for (int i = 0; i < 8; i++) tecla(SDLK_DOWN);
  assert(focoEm("acao:apagar"));
  tecla(SDLK_RETURN); desenharQuadro();
  assert(!vezDe(2, &it) && vezDe(1, &it) && vezDe(3, &it) && diarioui_teste_fita_n() == 2);
  diarioui_fechar();
  diario_esquecer();
  fsZerar();
}

// Conta sem hora: a tela diz que a data e aproximada e o dia nao entra na conta.
static void testeDataAprox(void) {
  DiarioEntrada it;
  iniciarCenario("conta-aprox");
  addEntrada("tt3001", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 5, 20, 0), 0, DIARIO_F_DATA_APROX, 0, 0, 7200, DIARIO_ORIG_TRAKT, 0, 0, "Sem data");
  addEntrada("tt3002", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 8, 20, 0), 0, 0, 0, 0, 7200, DIARIO_ORIG_PLAYER, 0, 0, "Com data");
  diarioui_abrir();
  assert(diarioui_teste_fita_n() == 2 && focoEm("diario:tt3002"));
  assert(!naTela("data aprox.") && naTela("Quinta, "));
  assert(naTela("~5"));                                          // o dia do cartaz e palpite
  tecla(SDLK_LEFT); desenharQuadro();
  assert(naTela("data aprox.") && !naTela("Segunda, "));
  tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_UP); tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 4 && naTela("1 dia · ") && naTela("data aprox."));
  tecla(SDLK_RETURN); tecla(SDLK_RETURN);
  for (int i = 0; i < 3; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); assert(focoEm("acao:data"));
  assert(naTela("data aprox.") == 2);                           // no titulo e na linha Data
  // Escolher o dia faz a data valer.
  tecla(SDLK_RIGHT);
  assert(!naTela("data aprox.") && naTela("Terça, ") == 2);
  assert(diarioui_teste_item(1, &it) && !strcmp(it.id, "tt3001") && !(it.flags & DIARIO_F_DATA_APROX));
  diarioui_fechar();
  diario_esquecer();
  fsZerar();
}

// Quem dormiu retoma do ponto; "nao dormi" tira a marca.
static void testeSono(void) {
  DiarioEntrada it;
  char id[64]; int t, e, seg, dur;
  iniciarCenario("conta-sono");
  addEntrada("tt3001", DIARIO_SERIE, 3, 2, dataLocal(2026, 10, 19, 22, 0), 0, DIARIO_F_DORMIU, 0, 2040, 2940, DIARIO_ORIG_PLAYER, 0, 0, "Urso");
  diarioui_abrir();
  tecla(SDLK_RETURN); tecla(SDLK_RETURN);
  assert(diarioui_pediu_retomar(id, sizeof id, &t, &e, &seg, &dur) && !strcmp(id, "tt3001") && t == 3 && e == 2 && seg == 2040);
  diarioui_teste_abrir_acoes();
  assert(focoEm("acao:retomar"));
  tecla(SDLK_DOWN); assert(focoEm("acao:nao-dormiu"));
  tecla(SDLK_RETURN);
  assert(diario_entrada(0, 0, &it) && !(it.flags & DIARIO_F_DORMIU) && focoEm("acao:data"));
  long long q = it.quando;
  tecla(SDLK_LEFT);
  assert(diario_entrada(0, 0, &it) && it.quando == q - 86400);
  tecla(SDLK_RIGHT);
  assert(diario_entrada(0, 0, &it) && it.quando == q);
  diarioui_fechar();
  diario_esquecer();
  fsZerar();
}

static int acharPrincipalMem(char *out, size_t tam) {
  int i;
  for (i = 0; i < fsN; i++) {
    if (!strncmp(fsArqs[i].nome, "diario-u", 8) && !strstr(fsArqs[i].nome, "-novo") &&
        strstr(fsArqs[i].nome, "-p1.txt")) {
      snprintf(out, tam, "%s", fsArqs[i].nome);
      return 1;
    }
  }
  return 0;
}

static void ciclarDono(const char *dono) {
  diario_dono("ui-outra-conta");
  diario_dono(dono);
}

static void testeRecusaComAviso(void) {
  DiarioEntrada it;
  char nomeP[128];
  char *valido, *incerto;
  long long q = dataLocal(2026, 10, 15, 20, 0);

  iniciarCenario("ui-recusa");
  addEntrada("tt6601", DIARIO_FILME, 0, 0, q,
             7, 0, 0, 0, 6000, DIARIO_ORIG_PLAYER, 0xCC4433u, 0, "Filme Recusa");
  diario_gravar_agora();
  assert(acharPrincipalMem(nomeP, sizeof nomeP));
  valido = dados_ler(nomeP);
  assert(valido != NULL);
  incerto = malloc(strlen(valido) + 1);
  assert(incerto != NULL);
  strcpy(incerto, valido);
  incerto[0] = 'X';
  assert(dados_gravar(nomeP, incerto));

  ciclarDono("ui-recusa");
  assert(diario_n(0) == 0);
  {
    DiarioEntrada d;
    memset(&d, 0, sizeof d);
    snprintf(d.id, sizeof d.id, "%s", "tt6601");
    d.tipo = DIARIO_FILME;
    d.quando = q;
    d.origem = DIARIO_ORIG_TRAKT;
    d.hora = -1;
    assert(diario_adicionar(0, &d) == 1);
  }
  diario_gravar_agora();
  assert(dados_gravar(nomeP, valido));

  ciclarDono("ui-recusa");
  assert(diario_n(0) == 1);
  gFalharNovo = 1;
  diario_gravar_agora();
  gFalharNovo = 0;

  diarioui_abrir();
  assert(diarioui_teste_n() == 1);
  assert(diarioui_teste_item(0, &it) && it.nota10 == 7);

  // Nota recusada: dados permanecem, folha segue aberta para retry e ha aviso.
  // E o provedor ficticio NAO recebe a nota recusada — nada foi salvo.
  {
    int sAntes = gSyncTrakt + gSyncSimkl + gSyncReacao;
    diarioui_teste_abrir_nota();
    assert(diarioui_teste_folha() == 1);
    tecla(SDLK_RIGHT);
    tecla(SDLK_RETURN);
    assert(diarioui_teste_item(0, &it) && it.nota10 == 7);
    assert(diarioui_teste_folha() == 1);
    assert(gIlhaAvisos == 1);
    assert(strstr(gIlhaTexto, "Não foi possível salvar") != NULL);
    assert(gSyncTrakt + gSyncSimkl + gSyncReacao == sAntes);   // recusada nao sai ao provedor
    assert(!outboxTem("trakt", it.id, 8));   // nem entra no outbox:
    assert(!outboxTem("simkl", it.id, 8));   // nada vaza para um envio atrasado
    tecla(SDLK_ESCAPE);
    assert(diarioui_teste_folha() == 0);
  }

  // Remocao recusada: dados permanecem, folha segue aberta e o aviso e de apagar.
  diarioui_teste_abrir_acoes();
  for (int i = 0; i < 8; i++) tecla(SDLK_DOWN);
  assert(!strcmp(diarioui_foco_chave(), "acao:apagar"));
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 2);
  assert(diarioui_teste_n() == 1);
  assert(diarioui_teste_item(0, &it) && !strcmp(it.id, "tt6601"));
  assert(gIlhaAvisos == 2);
  assert(strstr(gIlhaTexto, "Não foi possível apagar") != NULL);

  diarioui_fechar();
  diario_esquecer();
  fsZerar();
  free(valido);
  free(incerto);
}


// Cola de bancada equivalente ao provnota.c do arranque: sem ela o Diario
// nao despacha e a prova de ordenacao ficaria vacua.
static int cbUiVinculo(int destino, int perfil, char *out) {
  (void)perfil;
  if (gSemProva & (1u << destino)) return 0;
  if (destino ? !simkl_ativo() : !trakt_ativo()) return 0;
  memset(out, 'a' + destino, DIARIO_PROV_VINCULO_TAM - 1);
  out[DIARIO_PROV_VINCULO_TAM - 1] = 0;
  return 1;
}
int trakt_nota_vinculo(int perfil, char *out) { return cbUiVinculo(0, perfil, out); }
int simkl_nota_vinculo(int perfil, char *out) { return cbUiVinculo(1, perfil, out); }
static int gContaTravar = 0, gContaEntrou = 0, gContaLiberar = 0;
static const char *gContaTraktNome = "trakt-ficticio";
int trakt_nota_conta(int perfil, const char *vinculo, char *out, size_t tam) {
  (void)perfil; (void)vinculo;
  if (__atomic_load_n(&gContaTravar, __ATOMIC_ACQUIRE)) {
    __atomic_store_n(&gContaEntrou, 1, __ATOMIC_RELEASE);
    while (!__atomic_load_n(&gContaLiberar, __ATOMIC_ACQUIRE)) usleep(1000);
  }
  return snprintf(out, tam, "%s", gContaTraktNome) > 0;
}
int simkl_nota_conta(int perfil, const char *vinculo, char *out, size_t tam) {
  (void)perfil; (void)vinculo;
  return snprintf(out, tam, "simkl-ficticio") > 0;
}
static int cbUiAplicavel(int destino, char tipo, int t, int e, int nota) {
  (void)nota; (void)t;
  if (destino == 0) return 1;
  if (destino == 1) return !(tipo == DIARIO_SERIE && e > 0);
  return 0;
}
static int cbUiEnviar(int destino, int perfil, const char *id, char tipo, int t, int e,
                      int nota, unsigned long long rev, const char *hexDono, const char *vinculo,
                      int conferirRemota) {
  char idNota[64];
  assert(vinculo[0] == 'a' + destino);
  const char *midia = tipo == DIARIO_FILME ? "movie" : "series";
  if (tipo == DIARIO_SERIE && e > 0) snprintf(idNota, sizeof idNota, "%s:%d:%d", id, t, e);
  else snprintf(idNota, sizeof idNota, "%s", id);
  if (destino == 0) return trakt_avaliar_rev(idNota, midia, nota, perfil, rev, hexDono, vinculo, conferirRemota);
  if (destino == 1) return simkl_avaliar_rev(id, midia, nota, perfil, rev, hexDono, vinculo, conferirRemota);
  return 0;
}

static void testeStatusNotaLegada(void) {
  iniciarCenario("conta-legada");
  diarioui_abrir();
  diarioui_teste_abrir_sync();
  gTraktAtivo = gSimklAtivo = 1;
  for (unsigned semProva = 0; semProva < 4; semProva++) {
    gSemProva = semProva;
    gAvisosReconectar = 0;
    desenharQuadro();
    assert(gAvisosReconectar == (int)((semProva & 1u) + (semProva >> 1)));
  }
  gTraktAtivo = gSimklAtivo = 0;
  gAvisosReconectar = 0;
  desenharQuadro();
  assert(gAvisosReconectar == 0);
  gSemProva = 0;
  diarioui_fechar();
  diario_esquecer();
  fsZerar();
}

static void esperarContaEnvio(void) {
  for (int i = 0; i < 120; i++) {
    desenharQuadro();
    tecla(SDLK_RIGHT);
    if (!strcmp(diarioui_foco_chave(), "envio:confirmar")) return;
    usleep(1000);
  }
  assert(0 && "a confirmacao ficou sem conta");
}

static void testeEnviarNotaSalva(void) {
  iniciarCenario("conta-recuperacao");
  gTraktAtivo = gSimklAtivo = 1;
  addEntrada("tt6601", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 30, 12, 0),
             7, 0, 0, 0, 7200, DIARIO_ORIG_MANUAL, 0, 0, "Filme local");
  int tr = gSyncTrakt, si = gSyncSimkl;
  diarioui_abrir();
  diarioui_teste_abrir_acoes();

  // P2-2: Enviar aparece antes de Apagar do Diario.
  int acoesIni[8];
  assert(diarioui_teste_acoes_folha(acoesIni, 8) == 6);
  assert(acoesIni[0] == 0 && acoesIni[1] == 6 && acoesIni[2] == 7 && acoesIni[3] == 4 && acoesIni[4] == 5 && acoesIni[5] == 3);

  // Reabrir o mesmo perfil invalida os destinos da folha da sessão anterior.
  gSessao++;
  assert(diarioui_teste_acoes_folha(acoesIni, 8) == 4);
  assert(acoesIni[0] == 0 && acoesIni[3] == 3);
  tecla(SDLK_ESCAPE);
  diarioui_teste_abrir_acoes();
  assert(diarioui_teste_acoes_folha(acoesIni, 8) == 6);
  assert(gSyncTrakt == tr && gSyncSimkl == si);

  // P2-2: Cancelar durante /users/settings em voo (estado == 1) e reabrir sem virar no-op.
  for (int i = 0; i < 3; i++) tecla(SDLK_DOWN);
  assert(!strcmp(diarioui_foco_chave(), "acao:enviar-trakt"));
  __atomic_store_n(&gContaEntrou, 0, __ATOMIC_RELEASE);
  __atomic_store_n(&gContaLiberar, 0, __ATOMIC_RELEASE);
  __atomic_store_n(&gContaTravar, 1, __ATOMIC_RELEASE);
  gContaTraktNome = "conta-obsoleta";
  tecla(SDLK_RETURN);
  assert(!strcmp(diarioui_foco_chave(), "envio:cancelar"));
  for (int i = 0; i < 100 && !__atomic_load_n(&gContaEntrou, __ATOMIC_ACQUIRE); i++) usleep(1000);
  assert(__atomic_load_n(&gContaEntrou, __ATOMIC_ACQUIRE));
  tecla(SDLK_ESCAPE); // cancela com leitura Trakt ainda em voo
  tecla(SDLK_DOWN);
  assert(!strcmp(diarioui_foco_chave(), "acao:enviar-simkl"));
  tecla(SDLK_RETURN); // deve abrir imediatamente mesmo com leitura anterior em voo
  assert(!strcmp(diarioui_foco_chave(), "envio:cancelar"));
  esperarContaEnvio();
  gIlhaAvisos = 0;
  tecla(SDLK_RETURN); // confirma Simkl -> r == 1 ("Na fila")
  assert(gSyncSimkl == si + 1 && gSyncTrakt == tr && !gForaDeOrdem);
  assert(gIlhaAvisos == 1 && gIlhaTipo == 0 && !strcmp(gIlhaTexto, "Simkl · Na fila"));

  // Libera leitura Trakt obsoleta atrasada e garante que nao contamina a reconfirmacao Simkl.
  __atomic_store_n(&gContaLiberar, 1, __ATOMIC_RELEASE);
  usleep(10000);
  __atomic_store_n(&gContaTravar, 0, __ATOMIC_RELEASE);
  gContaTraktNome = "trakt-ficticio";

  // P2-2: Reconfirmacao Simkl (r == 2) exibe feedback claro sem reenviar.
  tecla(SDLK_RETURN);
  esperarContaEnvio();
  gIlhaAvisos = 0;
  tecla(SDLK_RETURN);
  assert(gSyncSimkl == si + 1);
  assert(gIlhaAvisos == 1 && gIlhaTipo == 1 && !strcmp(gIlhaTexto, "Simkl · Confirmado"));

  // Fluxo Trakt: cancelar primeiro, depois confirmar (r == 1) e reconfirmar (r == 2).
  tecla(SDLK_UP);
  assert(!strcmp(diarioui_foco_chave(), "acao:enviar-trakt"));
  tecla(SDLK_RETURN);
  assert(!strcmp(diarioui_foco_chave(), "envio:cancelar"));
  esperarContaEnvio();
  tecla(SDLK_LEFT);
  tecla(SDLK_RETURN); // Cancelar
  assert(gSyncTrakt == tr && gSyncSimkl == si + 1);

  tecla(SDLK_RETURN);
  esperarContaEnvio();
  teclaRep(SDLK_RETURN);
  assert(gSyncTrakt == tr && gSyncSimkl == si + 1);
  gIlhaAvisos = 0;
  tecla(SDLK_RETURN);
  assert(gSyncTrakt == tr + 1 && gSyncSimkl == si + 1 && !gForaDeOrdem);
  assert(gIlhaAvisos == 1 && gIlhaTipo == 0 && !strcmp(gIlhaTexto, "Trakt · Na fila"));
  DiarioEntrada e;
  assert(diario_entrada(1, 0, &e) && e.nota10 == 7);

  tecla(SDLK_RETURN);
  esperarContaEnvio();
  gIlhaAvisos = 0;
  tecla(SDLK_RETURN);
  assert(gSyncTrakt == tr + 1);
  assert(gIlhaAvisos == 1 && gIlhaTipo == 1 && !strcmp(gIlhaTexto, "Trakt · Confirmado"));

  // Falha r == 0 mostra aviso de erro e prova sumida bloqueia confirmacao.
  tecla(SDLK_DOWN);
  assert(!strcmp(diarioui_foco_chave(), "acao:enviar-simkl"));
  tecla(SDLK_RETURN);
  esperarContaEnvio();
  gSemProva = 2;
  tecla(SDLK_RETURN); // a prova sumiu depois de a conta ser exibida
  assert(gSyncSimkl == si + 1);
  gSemProva = 0;
  tecla(SDLK_ESCAPE); // volta da folha de confirmacao sem enviar
  tecla(SDLK_RETURN); // reabre confirmacao Simkl
  esperarContaEnvio();
  assert(diario_apagar(1, "tt6601", 0, 0, e.quando));
  gIlhaAvisos = 0;
  tecla(SDLK_RETURN); // entrada apagada antes de confirmar -> r == 0
  assert(gSyncSimkl == si + 1);
  assert(gIlhaAvisos == 1 && gIlhaTipo == 2 &&
         !strcmp(gIlhaTexto, "Não foi possível confirmar agora."));

  diario_dono("outro-dono");
  int acoes[8];
  assert(diarioui_teste_acoes_folha(acoes, 8) == 4); // A folha antiga nao oferece envio.
  diarioui_fechar();
  diario_esquecer();
  fsZerar();
}

int main(void) {
  { DiarioProvedores cb;
    extern void diario_provedores_registrar(const DiarioProvedores *);
    cb.vinculo = cbUiVinculo; cb.aplicavel = cbUiAplicavel; cb.enviar = cbUiEnviar;
    diario_provedores_registrar(&cb); }
  testeFita();
  testeVezesDoDia();
  testeDataAprox();
  testeSono();
  testeRecusaComAviso();
  testeStatusNotaLegada();
  testeEnviarNotaSalva();
  puts("diarioui: tudo ok");
  return 0;
}
