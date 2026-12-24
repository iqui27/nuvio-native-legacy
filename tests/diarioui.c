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
void ajustes_acento_marca(float *r, float *g, float *b) { *r = 0.4f; *g = 0.8f; *b = 1.0f; }
int ajustes_tinta_foco(void) { gTintasFoco++; return 20; }
int ajustes_animacoes_reduzidas_usuario(void) { return gReduzida; }
int ajustes_animacoes_reduzidas(void) { return gReduzida; }
Uint32 SDL_GetTicks(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_menu_topo(void) { return gMenuTopo; }
int ajustes_vidro(void) { return gVidro; }
float ajustes_vidro_opacidade(void) { return 0.78f; }
int ajustes_foco_acento(void) { return 0; }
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
// Padrao de movimento: o item em foco cresce por transformacao; aqui so liga.
GfxTransforma gfx_transforma_ler(void) { return (GfxTransforma){ 0, 0, 0, 1, 0, 0 }; }
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar_sobre(float cx, float cy, float s, float dx, float dy) {
  (void)cx; (void)cy; (void)s; (void)dx; (void)dy;
}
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
static TxtLinha linhaFalsa(const char *s) {
  TxtLinha l;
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

static AlvoPtr alvoCofreSync(void) {
  for (int i = 0; i < 16; i++) desenharQuadro();
  // Primeiro alvo da camada superior no centro da linha do Cofre em 1080p.
  for (int i = gNAlvos - 1; i >= 0; i--) {
    AlvoPtr a = gAlvos[i];
    if (a.camada == gPonteiroCamadas && a.ativar && a.w < 1000.0f &&
        a.x <= 960 && a.x + a.w > 960 && a.y <= 320 && a.y + a.h > 320) return a;
  }
  assert(0 && "A linha do Cofre precisa de um alvo de ponteiro");
  return (AlvoPtr){0};
}

static const AlvoPtr *acharAlvoCab(int cabId) {
  int i;
  for (i = 0; i < gNAlvos; i++) {
    if (gAlvos[i].y < 110.0f && gAlvos[i].dadoA == 0 && gAlvos[i].dadoB == cabId && gAlvos[i].ativar)
      return &gAlvos[i];
  }
  return NULL;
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

// D-12: o modal da Ilha recebe o foco sem perder a origem na pagina.
static void conferirFocoIlha(const char *chave) {
  for (int red = 0; red <= 1; red++) {
    gReduzida = red;
    for (int i = 0; i < 24; i++) desenharQuadro();
    assert(!strcmp(diarioui_foco_chave(), chave));
    assert(gFocosPintados == 1 && gNAlvos > 0);
    gModalIlha = 1;
    desenharQuadro();
    assert(gNAlvos == 0);
    if (red) assert(!gFocosPintados && !gTintasFoco);
    for (int i = 1; i < 24; i++) desenharQuadro();
    assert(!gFocosPintados && !gTintasFoco && !gNAlvos);
    gModalIlha = 0;
    desenharQuadro();
    assert(gFocosPintados == 1 && gNAlvos > 0);
    assert(!strcmp(diarioui_foco_chave(), chave));
  }
}

static void testeFocoIlha(void) {
  iniciarCenario("conta-ilha");
  addEntrada("tt1001", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 1, 20, 0),
             0, 0, 0, 0, 7200, DIARIO_ORIG_PLAYER, 0, 0, "Primeiro");
  addEntrada("tt1002", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 2, 20, 0),
             0, 0, 0, 0, 7200, DIARIO_ORIG_PLAYER, 0, 0, "Segundo");
  diarioui_abrir();
  tecla(SDLK_RIGHT);
  conferirFocoIlha("diario:tt1001");
  assert(diarioui_teste_mural_sel() == 1);
  tecla(SDLK_RETURN);
  conferirFocoIlha("diario:acao:nota");
  tecla(SDLK_RIGHT);
  conferirFocoIlha("diario:acao:acoes");
  tecla(SDLK_RIGHT);
  conferirFocoIlha("diario:acao:detalhes");
  tecla(SDLK_UP);
  tecla(SDLK_RIGHT);
  tecla(SDLK_RIGHT);
  conferirFocoIlha("diario:filtro:series");
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);
  conferirFocoIlha("diario:vazio:tudo");
  diarioui_fechar();

  diarioui_abrir_mes(2026, 9);
  conferirFocoIlha("diario:vazio:mes-anterior");
  diarioui_fechar();
}

static void testeFiltragemOrdenacaoPaginacao(void) {
  int i, ano = 0, mes = 0;
  DiarioEntrada it, ant;

  iniciarCenario("conta-1");

  // Outubro 2026: 11 entradas (mistura de filmes, series, notas, sono, juntos e origens)
  addEntrada("tt1001", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 1, 20, 0),
             8, DIARIO_F_DORMIU | DIARIO_F_PARCIAL, 0, 4320, 7200,
             DIARIO_ORIG_PLAYER, 0xD28A42u, 0, "Filme Sono Um");
  addEntrada("tt1002", DIARIO_SERIE, 2, 5, dataLocal(2026, 10, 2, 21, 0),
             0, DIARIO_F_JUNTOS, 0, 0, 2800,
             DIARIO_ORIG_TRAKT, 0, (1u << 1), "Serie Juntos");
  addEntrada("tt1003", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 3, 22, 0),
             9, DIARIO_F_CORACAO | DIARIO_F_REVER, (1u << 0) | (1u << 3), 0, 6000,
             DIARIO_ORIG_SIMKL, 0x3A88F0u, 0, "Filme Coracao Simkl");
  addEntrada("tt1004", DIARIO_SERIE, 1, 1, dataLocal(2026, 10, 5, 19, 0),
             6, DIARIO_F_DORMIU_SUS, 0, 1800, 3200,
             DIARIO_ORIG_CONTA, 0, 0, "Serie Sono Sus");
  addEntrada("tt1005", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 7, 23, 0),
             10, 0, 0, 0, 5400,
             DIARIO_ORIG_LETTERBOXD, 0, 0, "Filme Letterboxd");
  addEntrada("tt1006", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 10, 20, 0),
             0, DIARIO_F_DATA_APROX, 0, 0, 5000,
             DIARIO_ORIG_MANUAL, 0, 0, "Filme Data Aprox");
  addEntrada("tt1007", DIARIO_SERIE, 3, 4, dataLocal(2026, 10, 12, 21, 0),
             7, 0, 0, 0, 3000, DIARIO_ORIG_PLAYER, 0, 0, "Serie A");
  addEntrada("tt1008", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 15, 22, 0),
             0, 0, 0, 0, 6100, DIARIO_ORIG_PLAYER, 0, 0, "Filme Sem Nota");
  addEntrada("tt1009", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 18, 20, 0),
             5, 0, 0, 0, 5900, DIARIO_ORIG_TRAKT, 0, 0, "Filme Trakt");
  addEntrada("tt1010", DIARIO_SERIE, 1, 8, dataLocal(2026, 10, 22, 21, 0),
             0, 0, 0, 0, 2700, DIARIO_ORIG_PLAYER, 0, (1u << 2), "Serie ComPerfis");
  addEntrada("tt1011", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 30, 16, 0),
             8, DIARIO_F_CORACAO, 0, 0, 7000, DIARIO_ORIG_PLAYER, 0xFF7733u, 0, "Filme Mais Recente");

  // Setembro 2026: 3 entradas
  addEntrada("tt0901", DIARIO_FILME, 0, 0, dataLocal(2026, 9, 10, 20, 0),
             9, 0, 0, 0, 6200, DIARIO_ORIG_PLAYER, 0, 0, "Setembro 1");
  addEntrada("tt0902", DIARIO_SERIE, 1, 2, dataLocal(2026, 9, 20, 21, 0),
             7, DIARIO_F_DORMIU, 0, 900, 2900, DIARIO_ORIG_PLAYER, 0, 0, "Setembro 2");
  addEntrada("tt0903", DIARIO_FILME, 0, 0, dataLocal(2026, 9, 25, 22, 0),
             0, 0, 0, 0, 5800, DIARIO_ORIG_CONTA, 0, 0, "Setembro 3");

  diarioui_abrir();
  assert(diarioui_aberto() == 1);
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 10);
  assert(diarioui_teste_filtro() == 0);
  assert(diarioui_teste_n() == 11);
  assert(diarioui_teste_paginas_total() == 2);
  assert(diarioui_teste_pagina() == 0);

  // Ordenacao decrescente por quando
  assert(diarioui_teste_item(0, &ant));
  assert(!strcmp(ant.id, "tt1011"));
  for (i = 1; i < diarioui_teste_n(); i++) {
    assert(diarioui_teste_item(i, &it));
    assert(ant.quando >= it.quando);
    ant = it;
  }

  // Contagens dos 6 chips em Outubro 2026
  assert(diarioui_teste_filtro_contagem(0) == 11); // Tudo
  assert(diarioui_teste_filtro_contagem(1) == 7);  // Filmes
  assert(diarioui_teste_filtro_contagem(2) == 4);  // Series
  assert(diarioui_teste_filtro_contagem(3) == 7);  // Com nota
  assert(diarioui_teste_filtro_contagem(4) == 2);  // Sono
  assert(diarioui_teste_filtro_contagem(5) == 2);  // Juntos

  // Paginacao teclado e mouse wheel
  tecla(SDLK_PAGEDOWN);
  assert(diarioui_teste_pagina() == 1);
  assert(diarioui_teste_mural_sel() == 8);
  tecla(SDLK_PAGEUP);
  assert(diarioui_teste_pagina() == 0);

  {
    SDL_Event w;
    memset(&w, 0, sizeof w);
    w.type = SDL_MOUSEWHEEL;
    w.wheel.y = -1;
    diarioui_evento(&w);
    assert(diarioui_teste_pagina() == 1);
    w.wheel.y = 1;
    diarioui_evento(&w);
    assert(diarioui_teste_pagina() == 0);
  }

  // Navegacao Mural -> linha 1 (slot 4) -> DOWN avanca pagina 1 (D-04)
  tecla(SDLK_DOWN); // slot 0 -> slot 4
  tecla(SDLK_DOWN); // slot 4 -> pagina 1
  assert(diarioui_teste_pagina() == 1);

  // Cabecalho nao invade Ilha do Relogio (top-right >= 1640)
  desenharQuadro();
  assert(gMaxHdrDir < 1640.0f);

  // Filtrar todos os 6 chips via teclado
  tecla(SDLK_UP); // slot 0 -> filtros
  assert(diarioui_teste_zona(NULL) == 1);

  // Filtro Filmes (7 itens -> <= 7: tem 8o cartao "Mes anterior")
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 1);
  assert(diarioui_teste_n() == 7);
  for (i = 0; i < 7; i++) {
    assert(diarioui_teste_item(i, &it));
    assert(it.tipo == DIARIO_FILME);
  }

  // Filtro Series (4 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 2);
  assert(diarioui_teste_n() == 4);
  for (i = 0; i < 4; i++) {
    assert(diarioui_teste_item(i, &it));
    assert(it.tipo == DIARIO_SERIE);
  }

  // Filtro Com nota (7 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 3);
  assert(diarioui_teste_n() == 7);
  for (i = 0; i < 7; i++) {
    assert(diarioui_teste_item(i, &it));
    assert(it.nota10 > 0);
  }

  // Filtro Sono (2 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 4);
  assert(diarioui_teste_n() == 2);
  for (i = 0; i < 2; i++) {
    assert(diarioui_teste_item(i, &it));
    assert((it.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS)) != 0);
  }

  // Filtro Juntos (2 itens)
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_filtro() == 5);
  assert(diarioui_teste_n() == 2);
  for (i = 0; i < 2; i++) {
    assert(diarioui_teste_item(i, &it));
    assert((it.flags & DIARIO_F_JUNTOS) != 0 || it.comPerfis != 0);
  }

  // F07 Lote 1: Z_FILTROS -> UP -> Z_RITMO (5) -> UP -> Z_CAB (0) diario:mes (foco 1)
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT);
  tecla(SDLK_RETURN); // DF_TUDO
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); // DF_FILMES (7 itens)
  assert(diarioui_teste_n() == 7);
  // P2-1: foco do chip de filtro usa slug estavel
  assert(!strcmp(diarioui_foco_chave(), "diario:filtro:filmes"));
  tecla(SDLK_UP); // Z_RITMO
  assert(diarioui_teste_zona(NULL) == 5);
  tecla(SDLK_RETURN); // D-03 Dias ativos
  assert(diarioui_teste_folha() == 4);
  desenharQuadro();
  assert(!strncmp(diarioui_foco_chave(), "dias:2026-10-", 13));
  tecla(SDLK_DOWN); // navega dias ativos
  tecla(SDLK_ESCAPE);
  assert(diarioui_teste_folha() == 0);

  // Z_RITMO -> UP -> Z_CAB (diario:mes); xuUkC: OK e NO-OP, LEFT/RIGHT trocam mes
  tecla(SDLK_UP);
  {
    int foco = -1;
    assert(diarioui_teste_zona(&foco) == 0 && foco == 1);
    tecla(SDLK_RETURN); // OK em diario:mes e NO-OP
    diarioui_teste_mes(&ano, &mes);
    assert(ano == 2026 && mes == 10);
    tecla(SDLK_LEFT); // troca para 2026-09 (trocarMes reseta filtro -> DF_TUDO)
    diarioui_teste_mes(&ano, &mes);
    assert(ano == 2026 && mes == 9 && diarioui_teste_n() == 3 && diarioui_teste_filtro() == 0);
    tecla(SDLK_RIGHT); // volta para 2026-10
    diarioui_teste_mes(&ano, &mes);
    assert(ano == 2026 && mes == 10);
    tecla(SDLK_RIGHT); // no mes atual, RIGHT vai para CAB_COFRE (3)
    assert(diarioui_teste_zona(&foco) == 0 && foco == 3);
  }

  // Estado vazio D-06 (filtro ativo) -> Ver tudo -> D-07 -> Mes anterior
  tecla(SDLK_LEFT); // CAB_MES_ANT
  tecla(SDLK_LEFT); // 2026-09
  tecla(SDLK_LEFT); // 2026-08 (vazio)
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 8 && diarioui_teste_n() == 0 && diarioui_teste_filtro() == 0);
  desenharQuadro();
  tecla(SDLK_DOWN); // Z_RITMO
  tecla(SDLK_DOWN); // Z_FILTROS
  tecla(SDLK_RIGHT); // chip Filmes
  tecla(SDLK_RETURN); // DF_FILMES (filtro ativo sem resultados)
  assert(diarioui_teste_filtro() == 1 && diarioui_teste_n() == 0);
  tecla(SDLK_DOWN); // CTA D-06 "Ver tudo"
  assert(!strcmp(diarioui_foco_chave(), "diario:vazio:tudo"));
  tecla(SDLK_RETURN); // restaura DF_TUDO em 2026-08
  assert(diarioui_teste_filtro() == 0 && diarioui_teste_n() == 0);
  desenharQuadro();
  assert(!strcmp(diarioui_foco_chave(), "diario:vazio:mes-anterior"));
  tecla(SDLK_RETURN); // D-07 "Mes anterior" -> 2026-07
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 7);

  // D-16 Folha Dias ativos vazia (2026-07 sem dias ativos): sem foco, Esc fecha
  tecla(SDLK_UP); // Z_FILTROS
  tecla(SDLK_UP); // Z_RITMO
  tecla(SDLK_RETURN); // abre FOLHA_DIAS vazia (D-16)
  assert(diarioui_teste_folha() == 4);
  assert(!strcmp(diarioui_foco_chave(), "")); // D-16 sem alvo
  desenharQuadro();
  tecla(SDLK_DOWN); // no-op
  tecla(SDLK_ESCAPE);
  assert(diarioui_teste_folha() == 0);

  diarioui_fechar();
  diarioui_atualizar(0.1f, 200);
}

static void testeNotaETags(void) {
  DiarioEntrada it, lida;
  unsigned u;

  // Testes unitarios da regra de limite 3 nas 12 tags
  u = 0;
  u = diarioui_teste_alternar_tag(u, 0, 3);
  u = diarioui_teste_alternar_tag(u, 5, 3);
  u = diarioui_teste_alternar_tag(u, 11, 3);
  assert(u == ((1u << 0) | (1u << 5) | (1u << 11)));
  assert(diarioui_teste_alternar_tag(u, 2, 3) == u); // 4a bloqueada
  u = diarioui_teste_alternar_tag(u, 5, 3);         // remove tag 5
  assert(u == ((1u << 0) | (1u << 11)));
  u = diarioui_teste_alternar_tag(u, 2, 3);         // agora entra a tag 2
  assert(u == ((1u << 0) | (1u << 2) | (1u << 11)));

  iniciarCenario("conta-nota");
  addEntrada("tt2001", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 15, 20, 0),
             0, 0, 0, 0, 6000, DIARIO_ORIG_PLAYER, 0xCC4433u, 0, "Filme Avaliar");

  diarioui_abrir();
  assert(diarioui_teste_n() == 1);

  // Abrir folha "Nota e tags" (esquerda de mural -> Z_ACOES foco 2 -> esquerda x2 -> foco 0)
  tecla(SDLK_LEFT); // Z_ACOES 2
  tecla(SDLK_LEFT); // 1
  tecla(SDLK_LEFT); // 0 ("Nota e tags")
  assert(diarioui_teste_zona(NULL) == 2);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 1);

  // Nota vai de 0 a 10 com LEFT/RIGHT e confirma com OK (D-08)
  for (int p = 1; p <= 10; p++) {
    tecla(SDLK_RIGHT);
    if (p == 5 || p == 10) {
      int enviosTrakt = gSyncTrakt, enviosSimkl = gSyncSimkl;
      tecla(SDLK_RETURN);
      assert(diarioui_teste_item(0, &it));
      assert(it.nota10 == p);
      assert(gSyncTrakt == enviosTrakt + 1 && gSyncSimkl == enviosSimkl + 1);
    }
  }
  // Voltar a 0 e confirmar limpa a nota para 0
  for (int p = 0; p < 10; p++) tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert(it.nota10 == 0);

  // Define nota 7 e confirma com OK
  for (int p = 0; p < 7; p++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert(it.nota10 == 7);

  // Linha 1: ♥ Gostei
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert((it.flags & DIARIO_F_CORACAO) != 0);

  // Grade 4x3 (linhas 2..4) das 12 tags: marca tag 0, tag 1, tag 4, tenta 4a (tag 5) -> bloqueada
  tecla(SDLK_DOWN); // (lin 2, col 0) = tag 0
  tecla(SDLK_RETURN);
  tecla(SDLK_RIGHT); // (lin 2, col 1) = tag 1
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);  // (lin 3, col 1) = tag 5
  tecla(SDLK_LEFT);  // (lin 3, col 0) = tag 4
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert(it.tags == ((1u << 0) | (1u << 1) | (1u << 4)));

  tecla(SDLK_RIGHT); // (lin 3, col 1) = tag 5 (4a tag) -> rejeitada!
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(0, &it));
  assert(it.tags == ((1u << 0) | (1u << 1) | (1u << 4)));

  // Desmarca tag 4 e marca tag 11 (ultima)
  tecla(SDLK_LEFT);
  tecla(SDLK_RETURN);
  tecla(SDLK_DOWN);  // lin 4, col 0 = tag 8
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); // col 3 = tag 11
  tecla(SDLK_RETURN);
  desenharQuadro();

  assert(diario_entrada(0, 0, &lida));
  assert(lida.nota10 == 7);
  assert((lida.flags & DIARIO_F_CORACAO) != 0);
  assert(lida.tags == ((1u << 0) | (1u << 1) | (1u << 11)));

  // Esc fecha soh a folha, tela segue aberta
  tecla(SDLK_ESCAPE);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_aberto() == 1);

  diarioui_fechar();
}

static void testeFolhaAcoesESyncESinais(void) {
  int ids[8], na, ano = 0, mes = 0;
  DiarioEntrada it;
  char idOut[64], tipoOut = 0;
  int t = 0, e = 0, seg = 0, dur = 0;

  iniciarCenario("conta-acoes");
  // Entrada em 01 Out 2026 com sono e data aproximada
  addEntrada("tt3001", DIARIO_SERIE, 1, 4, dataLocal(2026, 10, 1, 20, 0),
             8, DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL | DIARIO_F_DATA_APROX,
             0, 4320, 3600, DIARIO_ORIG_PLAYER, 0x8855AAu, 0, "Serie Com Sono");
  // Entrada no dia de "hoje" (30 Out)
  addEntrada("tt3002", DIARIO_FILME, 0, 0, dataLocal(2026, 10, 30, 12, 0),
             9, 0, 0, 0, 7200, DIARIO_ORIG_TRAKT, 0, 0, "Filme Hoje");

  diarioui_abrir();
  assert(diarioui_teste_n() == 2);

  // Seleciona slot 1 ("tt3001" de 01 Out) e testa folha Acoes
  tecla(SDLK_RIGHT);
  assert(diarioui_teste_mural_sel() == 1);
  // T10. RIGHT e OK antes da primeira atualização. O OK fica na fila
  // até o quadro depois de M. A capa certa continua selecionada em M.
  tecla(SDLK_RETURN);
  assert(!strcmp(diarioui_foco_chave(), "diario:tt3001:1:4"));
  diarioui_atualizar(.059f, 59);
  assert(!strcmp(diarioui_foco_chave(), "diario:tt3001:1:4"));
  diarioui_atualizar(.001f, 60);
  assert(!strcmp(diarioui_foco_chave(), "diario:tt3001:1:4"));
  diarioui_atualizar(.017f, 77);
  assert(!strcmp(diarioui_foco_chave(), "diario:acao:nota"));

  // De volta ao mural, um OK fora do dip age na mesma obra e no
  // mesmo quadro. A folha a seguir altera a data do episódio T1E4.
  for (int i = 0; i < 3; i++) tecla(SDLK_RIGHT);
  int slot;
  diarioui_teste_zona(&slot);
  assert(slot == 1 && diarioui_teste_mural_sel() == 1);
  assert(!strcmp(diarioui_foco_chave(), "diario:tt3001:1:4"));
  diarioui_atualizar(.1f, 177);
  tecla(SDLK_RETURN);
  assert(!strcmp(diarioui_foco_chave(), "diario:acao:nota"));
  assert(diarioui_teste_item(diarioui_teste_mural_sel(), &it));
  assert(!strcmp(it.id, "tt3001") && it.temporada == 1 && it.episodio == 4);
  tecla(SDLK_RIGHT);  // foco 1 ("Acoes")
  tecla(SDLK_RETURN); // abre FOLHA_ACOES
  assert(diarioui_teste_folha() == 2);

  na = diarioui_teste_acoes_folha(ids, 8);
  assert(na == 5); // Episodio: a recuperacao so oferece Trakt (antes de Apagar).
  assert(ids[0] == 0 && ids[1] == 1 && ids[2] == 2 && ids[3] == 4 && ids[4] == 3);

  // Linha 0: Mudar data (-1 dia) -> passa de 01 Out para 30 Set, limpa DATA_APROX e muda mes visto
  tecla(SDLK_RETURN);
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 9);
  assert(diarioui_teste_n() == 1);
  assert(diarioui_teste_item(0, &it));
  assert((it.flags & DIARIO_F_DATA_APROX) == 0);
  assert(it.quando == dataLocal(2026, 9, 30, 20, 0));

  // (+1 dia) -> SDLK_RIGHT volta para 01 Out e mes visto volta a 2026-10
  tecla(SDLK_RIGHT);
  diarioui_teste_mes(&ano, &mes);
  assert(ano == 2026 && mes == 10);
  assert(diarioui_teste_n() == 2);

  // Linha 1: Retomar de ~...
  desenharQuadro();
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_pediu_retomar(idOut, sizeof idOut, &t, &e, &seg, &dur) == 1);
  assert(!strcmp(idOut, "tt3001") && t == 1 && e == 4 && seg == 4320 && dur == 3600);
  assert(diarioui_pediu_retomar(idOut, sizeof idOut, &t, &e, &seg, &dur) == 0);

  // Reabrir Acoes e marcar como "Nao dormi" -> limpa flags de sono/parcial e dormiuSeg
  tecla(SDLK_RETURN); // ja esta em Z_ACOES foco 1!
  assert(diarioui_teste_folha() == 2);
  tecla(SDLK_DOWN); // lin 1: RETOMAR
  tecla(SDLK_DOWN); // lin 2: NAO_DORMI
  tecla(SDLK_RETURN);
  assert(diarioui_teste_item(1, &it));
  assert((it.flags & (DIARIO_F_DORMIU | DIARIO_F_DORMIU_SUS | DIARIO_F_PARCIAL)) == 0);
  assert(it.dormiuSeg == 0);
  na = diarioui_teste_acoes_folha(ids, 8);
  assert(na == 3); // DATA (0), ENVIAR_TRAKT (4), APAGAR (3)
  assert(ids[0] == 0 && ids[1] == 4 && ids[2] == 3);
  // Seguranca: limpar sono reseta cursor para DATA (0), nunca em APAGAR
  assert(!strcmp(diarioui_foco_chave(), "acao:data"));

  tecla(SDLK_DOWN); // ENVIAR_TRAKT (lin 1)
  assert(!strcmp(diarioui_foco_chave(), "acao:enviar-trakt"));
  tecla(SDLK_DOWN); // APAGAR (lin 2)
  assert(!strcmp(diarioui_foco_chave(), "acao:apagar"));
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_teste_n() == 1); // restou apenas tt3002
  assert(diario_n(0) == 1);

  // Testar "Detalhes" no item restante ("tt3002")
  tecla(SDLK_LEFT); // vai de mural para Z_ACOES foco 2 ("Detalhes")
  tecla(SDLK_RETURN);
  assert(diarioui_pediu_titulo(idOut, sizeof idOut, &tipoOut) == 1);
  assert(!strcmp(idOut, "tt3002") && tipoOut == DIARIO_FILME);

  // Testar Folha de Sincronizacao D-10 (CAB_COFRE)
  tecla(SDLK_UP); // Z_FILTROS
  tecla(SDLK_UP); // Z_RITMO
  tecla(SDLK_UP); // Z_CAB (CAB_MES_ANT)
  tecla(SDLK_RIGHT); // CAB_COFRE
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 3);
  assert(diarioui_cobre_ilha() == 1);
  desenharQuadro();
  // D-13: um envio iniciado entre o desenho e o OK não pode desligar o
  // Cofre nem disparar outro envio, inclusive pelo alvo do quadro anterior.
  for (int i = 0; i < 12; i++) desenharQuadro();
  AlvoPtr botaoSync = {0}, cofre = {0};
  for (int i = 0; i < gNAlvos; i++) {
    if (!gAlvos[i].camada || !gAlvos[i].ativar) continue;
    if (gAlvos[i].h == MODAL21_BOTAO_H) botaoSync = gAlvos[i];
    if (gAlvos[i].h == 72.0f) cofre = gAlvos[i];
  }
  assert(botaoSync.ativar && gSyncFocado);
  assert(botaoSync.x == 628.0f && botaoSync.y == 552.0f);
  assert(cofre.ativar && cofre.x == 628.0f && cofre.y == 296.0f && cofre.w == 664.0f);
  gNuvemSt.sincronizando = 1;
  botaoSync.ativar(botaoSync.dadoA, botaoSync.dadoB);
  tecla(SDLK_RETURN);
  assert(diarioui_cobre_ilha() && !diarioui_teste_sync_disponivel());
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  assert(!diarioui_pediu_sync() && !gSyncChamadas && !gNuvemDefinirChamadas);
  desenharQuadro();
  assert(gSyncFocado);
  for (int i = 0; i < gNAlvos; i++) assert(gAlvos[i].ativar != botaoSync.ativar);
  tecla(SDLK_ESCAPE);
  cofre.ativar(cofre.dadoA, cofre.dadoB);
  assert(!gNuvemDefinirChamadas);
  diarioui_teste_abrir_sync();
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  tecla(SDLK_UP);
  assert(!strcmp(diarioui_foco_chave(), "sync:cofre"));
  tecla(SDLK_DOWN);
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  gNuvemSt.sincronizando = 0;
  assert(diarioui_teste_sync_disponivel());
  // Alternar Cofre antes de sincronizar
  tecla(SDLK_UP); // sync:cofre
  assert(!strcmp(diarioui_foco_chave(), "sync:cofre"));
  // G07: o controle deve fechar a folha que cobre a Ilha antes de pedir a confirmação.
  teclaRep(SDLK_RETURN);
  assert(!gNuvemPedirDesligar && !gNuvemDefinirChamadas);
  tecla(SDLK_RETURN);
  assert(gNuvemPedirDesligar == 1 && !gNuvemDefinirChamadas && gNuvemSt.ligado);
  assert(!diarioui_teste_folha() && !diarioui_cobre_ilha());
  assert(!gSyncChamadas && !diarioui_pediu_sync());

  // O clique tem o mesmo contrato, inclusive se o controle já fechou a folha.
  diarioui_teste_abrir_sync();
  AlvoPtr interruptor = alvoCofreSync();
  gSessao++;
  interruptor.ativar(interruptor.dadoA, interruptor.dadoB);
  assert(gNuvemPedirDesligar == 1 && !gNuvemDefinirChamadas);
  tecla(SDLK_ESCAPE);
  diarioui_teste_abrir_sync();
  interruptor = alvoCofreSync();
  gNuvemSt.sincronizando = 1;
  interruptor.ativar(interruptor.dadoA, interruptor.dadoB);
  tecla(SDLK_RETURN);
  assert(gNuvemPedirDesligar == 1 && !gNuvemDefinirChamadas && diarioui_cobre_ilha());
  assert(!gSyncChamadas);
  gNuvemSt.sincronizando = 0;
  interruptor.ativar(interruptor.dadoA, interruptor.dadoB);
  assert(gNuvemPedirDesligar == 2 && !gNuvemDefinirChamadas && !diarioui_cobre_ilha());
  interruptor.ativar(interruptor.dadoA, interruptor.dadoB);
  assert(gNuvemPedirDesligar == 2 && !gNuvemDefinirChamadas && gNuvemSt.ligado);

  // Ligar continua sendo uma ação direta e não abre a pergunta de exclusão.
  gNuvemSt.ligado = 0;
  diarioui_teste_abrir_sync();
  tecla(SDLK_UP);
  tecla(SDLK_RETURN);
  assert(gNuvemDefinirChamadas == 1 && gNuvemSt.ligado == 1 && gNuvemPedirDesligar == 2);
  tecla(SDLK_DOWN); // sync:agora
  tecla(SDLK_RETURN); // Sincronizar agora
  assert(gSyncChamadas == 1);
  assert(diarioui_pediu_sync() == 1);
  assert(diarioui_pediu_sync() == 0);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_cobre_ilha() == 0);

  // Testar Folha D-11 desconectado (Sync now desabilitado, Entrar -> pediu_login)
  diarioui_teste_sync_sim(1, 0, "Offline", 0, 0, "Offline", 0, 0, 0, 0, 0);
  diarioui_teste_abrir_sync();
  assert(diarioui_teste_folha() == 3);
  assert(diarioui_cobre_ilha() == 1);
  assert(diarioui_teste_sync_disponivel() == 0);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  desenharQuadro();
  tecla(SDLK_LEFT);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  tecla(SDLK_UP);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  tecla(SDLK_DOWN); // nao move para Sync now
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  tecla(SDLK_RIGHT);
  assert(!strcmp(diarioui_foco_chave(), "sync:entrar"));
  tecla(SDLK_RETURN);
  assert(gSyncChamadas == 1);
  assert(diarioui_pediu_sync() == 0);
  assert(diarioui_pediu_login() == 1 && diarioui_pediu_login() == 0);
  assert(diarioui_teste_folha() == 0);
  assert(diarioui_cobre_ilha() == 0);
  diarioui_teste_sync_sim(0, 0, NULL, 0, 0, NULL, 0, 0, 0, 0, 0);

  // G08: com uma fonte ligada e a TV sem rede, só Fechar responde.
  gNuvemSt.disponivel = gNuvemSt.ligado = 1;
  gOffline = 1;
  diarioui_teste_abrir_sync();
  assert(diarioui_teste_folha() == 3 && !strcmp(diarioui_foco_chave(), "sync:fechar"));
  desenharQuadro();
  tecla(SDLK_UP); tecla(SDLK_RIGHT);
  assert(!strcmp(diarioui_foco_chave(), "sync:fechar"));
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 0 && gSyncChamadas == 1 && !diarioui_pediu_sync());
  gOffline = 0;

  // Seta UP no cabecalho: pede relogio quando menu_topo == 0; pede sair quando menu_topo == 1
  tecla(SDLK_UP);
  assert(diarioui_pediu_relogio() == 1);
  assert(diarioui_pediu_relogio() == 0);
  gMenuTopo = 1;
  tecla(SDLK_UP);
  assert(diarioui_quer_sair() == 1);
  assert(diarioui_quer_sair() == 0);

  // Esc na raiz pede sair
  tecla(SDLK_ESCAPE);
  assert(diarioui_quer_sair() == 1);

  // Troca de escala de texto e ponteiro alvo funcional
  gEscalaTxt = 1.5f;
  desenharQuadro();
  {
    const AlvoPtr *cofre = acharAlvoCab(3);
    assert(cofre != NULL);
    cofre->ativar(cofre->dadoA, cofre->dadoB);
    assert(diarioui_teste_folha() == 3);
    desenharQuadro();
    assert(gPonteiroCamadas >= 1); // folha chama ponteiro_camada
    tecla(SDLK_ESCAPE);
    assert(diarioui_teste_folha() == 0);
    desenharQuadro();
  }
  {
    const AlvoPtr *mesAntBtn = acharAlvoCab(1);
    int a0 = 0, m0 = 0;
    assert(mesAntBtn != NULL);
    mesAntBtn->ativar(mesAntBtn->dadoA, mesAntBtn->dadoB);
    diarioui_teste_mes(&a0, &m0);
    assert(a0 == 2026 && m0 == 9);
  }
  assert(gPonteiroOcultarChamadas > 0);

  // Ciclo repetido abrir/fechar sem vazar memoria
  for (int r = 0; r < 4; r++) {
    diarioui_fechar();
    assert(diarioui_aberto() == 0);
    diarioui_abrir();
    desenharQuadro();
  }
  diarioui_fechar();
  diarioui_atualizar(0.1f, 300);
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
    tecla(SDLK_LEFT);
    tecla(SDLK_LEFT);
    tecla(SDLK_LEFT);
    tecla(SDLK_RETURN);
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
  tecla(SDLK_RIGHT);
  assert(diarioui_teste_zona(NULL) == 2);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_folha() == 2);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN); // de Data para Apagar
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
  tecla(SDLK_RETURN); // acoes do cartao, Nota
  tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); // abre Acoes

  // P2-2: Enviar aparece antes de Apagar do Diario.
  int acoesIni[8];
  assert(diarioui_teste_acoes_folha(acoesIni, 8) == 4);
  assert(acoesIni[0] == 0 && acoesIni[1] == 4 && acoesIni[2] == 5 && acoesIni[3] == 3);

  // Reabrir o mesmo perfil invalida os destinos da folha da sessão anterior.
  gSessao++;
  assert(diarioui_teste_acoes_folha(acoesIni, 8) == 2);
  assert(acoesIni[0] == 0 && acoesIni[1] == 3);
  tecla(SDLK_ESCAPE);
  tecla(SDLK_RETURN);
  assert(diarioui_teste_acoes_folha(acoesIni, 8) == 4);
  assert(gSyncTrakt == tr && gSyncSimkl == si);

  // P2-2: Cancelar durante /users/settings em voo (estado == 1) e reabrir sem virar no-op.
  tecla(SDLK_DOWN);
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
  assert(diarioui_teste_acoes_folha(acoes, 8) == 2); // A folha antiga nao oferece envio.
  diarioui_fechar();
  diario_esquecer();
  fsZerar();
}

int main(void) {
  { DiarioProvedores cb;
    extern void diario_provedores_registrar(const DiarioProvedores *);
    cb.vinculo = cbUiVinculo; cb.aplicavel = cbUiAplicavel; cb.enviar = cbUiEnviar;
    diario_provedores_registrar(&cb); }
  testeFocoIlha();
  testeFiltragemOrdenacaoPaginacao();
  testeNotaETags();
  testeFolhaAcoesESyncESinais();
  testeRecusaComAviso();
  testeStatusNotaLegada();
  testeEnviarNotaSalva();

  // D-05 vazio total + T1 curva de folha (320ms abrir / 180ms fechar / 120ms reduzido) + Vidro
  iniciarCenario("conta-t1-vazio");
  diarioui_abrir();
  assert(diarioui_teste_n() == 0);
  assert(diarioui_teste_zona(NULL) == 0);
  desenharQuadro();
  tecla(SDLK_DOWN); // pula Z_RITMO -> Z_FILTROS
  assert(diarioui_teste_zona(NULL) == 1);
  tecla(SDLK_DOWN); // sem botao D-05 -> volta a Z_CAB
  assert(diarioui_teste_zona(NULL) == 0);

  // T1 animacao completa (320ms abrir, 180ms fechar) vs reduzida (120ms)
  gReduzida = 0;
  gVidro = 1;
  diarioui_teste_abrir_sync();
  for (int i = 0; i < 3; i++) diarioui_atualizar(0.05f, (Uint32)(i * 50)); // 150ms < 320ms
  desenharQuadro();
  assert(gModalDesenhado >= 1 && gModalAlpha > 0.05f && gModalAlpha < 0.99f);
  for (int i = 3; i < 8; i++) diarioui_atualizar(0.05f, (Uint32)(i * 50)); // 400ms > 320ms
  desenharQuadro();
  assert(gModalDesenhado >= 1 && gModalAlpha > 0.99f);
  tecla(SDLK_ESCAPE); // inicia fecho 180ms
  diarioui_atualizar(0.05f, 500);
  diarioui_atualizar(0.05f, 550); // 100ms < 180ms
  desenharQuadro();
  assert(gModalDesenhado >= 1 && gModalAlpha > 0.01f && gModalAlpha < 0.99f);
  diarioui_atualizar(0.05f, 600);
  diarioui_atualizar(0.05f, 650); // 200ms > 180ms
  desenharQuadro();
  assert(gModalDesenhado == 0);

  gReduzida = 1; // T1 reduzida 120ms
  diarioui_teste_abrir_sync();
  diarioui_atualizar(0.05f, 700);
  diarioui_atualizar(0.05f, 750);
  diarioui_atualizar(0.05f, 800); // 150ms > 120ms
  desenharQuadro();
  assert(gModalDesenhado >= 1 && gModalAlpha > 0.99f);

  // P1-4: reversao continua no meio da abertura e 120 ms em modo reduzido
  gVidro = 1;
  gReduzida = 0;
  diarioui_teste_abrir_sync();
  diarioui_atualizar(0.05f, 1000);
  diarioui_atualizar(0.05f, 1050); // 100ms abrir -> anim alta (~0.97)
  float animAntesFecho = diarioui_teste_folha_anim();
  assert(animAntesFecho > 0.80f);
  tecla(SDLK_ESCAPE); // inicia fechamento durante abertura
  diarioui_atualizar(0.016f, 1066); // 1 quadro depois -> reversao continua sem queda brusca
  float anim1Quadro = diarioui_teste_folha_anim();
  assert(anim1Quadro > 0.50f && anim1Quadro < animAntesFecho);
  for (int i = 0; i < 15; i++) diarioui_atualizar(0.02f, (Uint32)(1100 + i * 20));
  assert(diarioui_teste_folha_anim() < 0.01f);

  gReduzida = 1; // T1_RED_S = 120ms deve animar (nao pular instantaneamente para 1.0/0.0)
  diarioui_teste_abrir_sync();
  diarioui_atualizar(0.05f, 1500);
  float animRedAbre = diarioui_teste_folha_anim();
  assert(animRedAbre > 0.25f && animRedAbre < 0.70f);
  diarioui_atualizar(0.05f, 1550);
  diarioui_atualizar(0.05f, 1600);
  assert(diarioui_teste_folha_anim() > 0.99f);
  tecla(SDLK_ESCAPE);
  diarioui_atualizar(0.05f, 1650);
  float animRedFecha = diarioui_teste_folha_anim();
  assert(animRedFecha > 0.35f && animRedFecha < 0.80f);
  diarioui_atualizar(0.05f, 1700);
  diarioui_atualizar(0.05f, 1750);
  assert(diarioui_teste_folha_anim() < 0.01f);

  // P1-7: Cofre disponivel desligado sem Trakt/Simkl desabilita Sync now + focus em sync:cofre
  diarioui_fechar();
  iniciarCenario("conta-p17-p15");
  addEntrada("tt950", DIARIO_SERIE, 1, 2, dataLocal(2026, 10, 20, 22, 0),
             9, DIARIO_F_DORMIU | DIARIO_F_PARCIAL, 0, 1200, 3200, 'p', 0x3A88F0u, 0, "Bear");
  diarioui_abrir();
  gSyncChamadas = 0;
  gNuvemDefinirChamadas = 0;
  gModalBtnDesabilitados = 0;
  gNuvemSt.disponivel = 1;
  gNuvemSt.ligado = 0;
  diarioui_teste_sync_sim_ex(1, 1, 0, "Offline", 0, 0, 0, "Offline", 0, 0, 0, 0, 0, 0);
  diarioui_teste_abrir_sync();
  assert(diarioui_teste_sync_disponivel() == 0);
  assert(diarioui_teste_sync_foco() == 1);
  assert(!strcmp(diarioui_foco_chave(), "sync:cofre"));
  tecla(SDLK_DOWN);
  assert(!strcmp(diarioui_foco_chave(), "sync:cofre"));
  desenharQuadro();
  assert(gModalBtnDesabilitados >= 1);
  teclaRep(SDLK_RETURN); // P1-5: repeat nao aciona
  assert(gNuvemDefinirChamadas == 0);
  tecla(SDLK_RETURN); // aciona toggle Cofre (nao Sincronizar)
  assert(gNuvemDefinirChamadas == 1 && gSyncChamadas == 0);

  // Sem rede e sem nenhuma fonte ligada: a folha nao vira a pergunta que so
  // fecha, e o Cofre continua ao alcance. Com o Cofre ligado, G08.
  diarioui_teste_sync_offline(1, 0);
  diarioui_teste_abrir_sync();
  assert(!strcmp(diarioui_foco_chave(), "sync:cofre"));
  desenharQuadro();
  tecla(SDLK_RETURN);
  assert(gNuvemDefinirChamadas == 2 && gSyncChamadas == 0);
  diarioui_teste_sync_sim_ex(1, 1, 1, "Offline", 0, 0, 0, "Offline", 0, 0, 0, 0, 0, 0);
  diarioui_teste_abrir_sync();
  assert(!strcmp(diarioui_foco_chave(), "sync:fechar"));
  diarioui_teste_sync_offline(0, 0);

  // D-15: Cofre desligado mas Trakt ativo permite Sync now
  diarioui_teste_sync_sim_ex(1, 1, 0, "Connected", 1, 0, 0, "Offline", 0, 0, 0, 0, 0, 0);
  diarioui_teste_abrir_sync();
  assert(!strcmp(diarioui_foco_chave(), "sync:agora"));
  tecla(SDLK_ESCAPE);
  diarioui_teste_sync_sim_ex(0, 0, 0, NULL, 0, 0, 0, NULL, 0, 0, 0, 0, 0, 0);

  // P1-5: OK repeat nao dispara exclusao nem toggle na folha
  diarioui_teste_abrir_nota();
  tecla(SDLK_DOWN); // linha coracao
  teclaRep(SDLK_RETURN);
  DiarioEntrada chk;
  assert(diarioui_teste_item(0, &chk) && !(chk.flags & DIARIO_F_CORACAO));
  tecla(SDLK_ESCAPE);
  diarioui_teste_abrir_acoes();
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN);
  tecla(SDLK_DOWN); // ultima linha: Apagar
  assert(!strcmp(diarioui_foco_chave(), "acao:apagar"));
  teclaRep(SDLK_RETURN);
  assert(diarioui_teste_n() == 1);
  tecla(SDLK_ESCAPE);

  diarioui_fechar();
  diario_esquecer();
  fsZerar();
  assert(gForaDeOrdem == 0);   // write-ahead: provedor nunca chamado antes da intencao duravel
  printf("tests/diarioui: OK\n");
  return 0;
}
