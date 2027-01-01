// A ACAO DO USUARIO COM A REDE FORA (ilha.c: redePassiva/acaoDoUsuario).
// Sem internet, ilhasinais.c poe "rede" como ILHA_ERRO (P1) de 60 min; a
// confirmacao de "Nao e para mim", "Salvar" e "Assistido" (ilhaacao.c ->
// ilha_acao, chave ILHA_ACAO_CHAVE, P3) ficava na fila atras dele e o usuario
// nunca via nem acionava o Desfazer.
//
// Sem janela e sem GL: ilha.c, ilhasinais.c e ilhaacao.c de producao (o
// "rede" entra pelo proprio ilhasinais, com a saude da rede em stub) e o
// desenho em stubs no-op, com o relogio injetado. Fora do NUVIO_UI_PREVIEW.
//
// CENARIOS:
//   1. offline + Nao e para mim -> Desfazer na tela ja e restaura;
//   2. offline + Salvar (voltarMantem) -> idem;
//   3. offline + Assistido -> idem;
//   4. offline continuo -> a acao vence e o "Sem internet" volta sozinho,
//      com o prazo que faltava;
//   5. reconexao com a acao na tela -> ao fechar, nada de "Sem internet"
//      velho (so o "Internet de volta", que vence em 3 s);
//   6. P1 de verdade na tela -> a acao NAO o fura; depois dele a acao vem
//      antes do "Sem internet" que esperava.
//   7. (R2) a rede cai com a acao na tela, ou com ela pendente na fila: o
//      "Sem internet" nao a prende; a acao seguinte troca a pendente;
//   8. (R2) fila cheia de P1 reais: a acao fura o "Sem internet" sem tirar
//      nenhum P1 real da fila;
//   9. (R2) reconexao com a acao na tela: o "Internet de volta" (P3) nao
//      passa na frente de um P1 real nem de um P2 que esperavam.
//  10. (R3) segunda queda com o "Internet de volta" NA TELA e a acao na fila:
//      o "Sem internet" cede a vez (com o saldo da hora); fila cheia (6 P2 ou
//      6 P1) na queda: a acao aceita nao e despejada;
//  11. (R3) estresse deterministico: o "Sem internet" nunca fica na tela com
//      uma acao esperando, e nenhuma acao aceita ou P1 real some sem aparecer.
#include "ilha.h"
#include "ilhaacao.h"
#include "ilhasinais.h"
#include "anim.h"
#include "ponteiro.h"
#include "farolilha.h"
#include "farolregra.h"
#include "farol.h"
#include "resolverregra.h"
#include "ilha_voo.h"
#include "desempenho.h"
#include "plrilha.h"
#include "catalogo.h"
#include "recomenda.h"
#include "sync.h"
#include "perfis.h"
#include "traktauth.h"
#include "farolsonda.h"
#include "farolanel.h"
#include "rede.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// A saude da rede que ilhasinais.c le (rede()).
static int stubOffline;
static unsigned stubRedeSeq;
static void redeFora(int fora) { stubOffline = fora; stubRedeSeq++; }
// Opcional em ilhasinais.c (weak/weak_import): definido aqui para ligar no
// macOS sem -undefined dynamic_lookup. Farol desligado: so a fila importa.
int ajustes_farol_avisos(void) { return 0; }

// ---------------------------------------------------------------- relogio --
static unsigned msAgora;
Uint32 SDL_GetTicks(void) { return msAgora; }   // ilha.c le isto no guarda
static long long segAgora = 1800000000LL;
static long long relSeg(void) { return segAgora; }
static unsigned  relMs(void)  { return msAgora; }

// ------------------------------------------------------------- cenario ---
static int stubPlayerAberto, stubPlayerRetido, stubPlayerMini, stubResolver;
int player_aberto(void)       { return stubPlayerAberto; }
int player_retido(void)       { return stubPlayerRetido; }
int player_mini_ativo(void)   { return stubPlayerMini; }
void plrui_tempo(char *b, size_t n, double s) { if (b && n) snprintf(b, n, "%d", (int)s); }
void plrui_folha_leitura(GfxRect r, float raioPx, float a) { (void)r; (void)raioPx; (void)a; }
int player_ultimo_titulo(CatItem *out, int *temporada, int *episodio) {
  (void)out; (void)temporada; (void)episodio; return 0;
}
int resolver_aberto(void)     { return stubResolver; }

static int stubFalhas, stubParadas;
void farol_fatos_ler(FarolFatos *out) {
  farolregra_fatos_iniciar(out);
  out->falhasSeguidas = stubFalhas;
  out->paradas5min    = stubParadas;
}
void resolverregra_testar(int sintoma, const ResolverFatos *f, ResolverResultado *r) {
  (void)sintoma; (void)f; memset(r, 0, sizeof *r);
}
int  farolsonda_estado(FarolSonda *out) { if (out) memset(out, 0, sizeof *out); return 0; }
uint64_t farolanel_seq(void) { return 0; }
int  farolanel_ler_seq(FarolEvento *dst, int max, uint32_t desde_ms, uint64_t *seqFim) {
  (void)dst; (void)max; (void)desde_ms; if (seqFim) *seqFim = 0; return 0;
}
void plrilha_pedir(const PlrIlhaPedido *p) { (void)p; }
char *dados_ler(const char *nome)      { (void)nome; return NULL; }
int   dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 0; }
const char *i18n(const char *s)        { return s; }

// Sem sinais de sonda: nada de avisos estranhos na fila.
int  rede_saude_offline(void) { return stubOffline; }
unsigned rede_saude_seq(void) { return stubRedeSeq; }
void rede_avisar_saude(void (*f)(int codigo, const char *url, unsigned primeiraMs)) { (void)f; }
void rede_avisar_host(void (*f)(const char *url, int codigo, int http, unsigned ms)) { (void)f; }
void rede_saude_nota_desde(int codigo, const char *url, unsigned primeiraMs) { (void)codigo; (void)url; (void)primeiraMs; }
void rede_hosts_nota(const char *url, int codigo, int http, unsigned ms) { (void)url; (void)codigo; (void)http; (void)ms; }
unsigned addons_fora_do_ar(char *nome, unsigned tam) { (void)nome; (void)tam; return 0; }
SyncEstado sync_estado(void) { return SYNC_PARADO; }
int  sync_manual_addons_estado(int *a, int *r, int *m) { (void)a; (void)r; (void)m; return 0; }
int  sync_addons_fora(void) { return 0; }
int  sync_servidor_fora(void) { return 0; }
int  debrid_sem_plano(void) { return 0; }
const char *debrid_sem_plano_nome(int m) { (void)m; return NULL; }
const char *debrid_sem_plano_frase(int m) { (void)m; return NULL; }
TraEstado traktauth_estado(void) { return 0; }
int  trakt_ativo(void) { return 0; }
int  trakt_sessao_e_morta(void) { return 0; }
int  trakt_recusada(void) { return 0; }
int  recomenda_ativo(void) { return 0; }
int  recomenda_n_pedidos(void) { return 0; }
int  recomenda_pedido(int i, RecPessoa *s) { (void)i; (void)s; return 0; }
int  recomenda_aceitar(const char *p) { (void)p; return 0; }
int  recomenda_recusar(const char *p) { (void)p; return 0; }
int  recomenda_contatos(RecContato *s, int max) { (void)s; (void)max; return 0; }
const char *rec_genero_rotulo(int i) { (void)i; return ""; }
int  perfis_sessao_atual(uint64_t g) { (void)g; return 1; }
uint64_t perfis_sessao_geracao(void) { return 1; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
float modal21_cabecalho(GfxRect box, float padX, float topoY, const char *titulo,
                        const char *hora, const char *inicial, unsigned corBadge, float a) {
  (void)box; (void)padX; (void)titulo; (void)hora; (void)inicial; (void)corBadge; (void)a;
  return topoY + 52.0f;
}
float modal21_botao_largura(const char *rotulo, const char *icone) {
  (void)rotulo; (void)icone; return 120.0f;
}
float modal21_botao(GfxRect r, const char *rotulo, const char *icone,
                    int focado, int estilo, float a) {
  (void)rotulo; (void)icone; (void)focado; (void)estilo; (void)a;
  return r.w > 0.0f ? r.w : 120.0f;
}

float modal21_botao_f(GfxRect r, const char *rotulo, const char *icone,
                      float foco, int estilo, float a) {
  return modal21_botao(r, rotulo, icone, foco > 0.5f, estilo, a);
}
void modal21_botao_repouso(unsigned cor, unsigned anel) { (void)cor; (void)anel; }
GfxTransforma modal21_botao_mover(GfxRect r, const char *rotulo, float f, int linha) {
  GfxTransforma t; (void)r; (void)rotulo; (void)f; (void)linha; memset(&t, 0, sizeof t); return t;
}
void gfx_transforma_por(GfxTransforma t) { (void)t; }
void gfx_transformar(float ox, float oy, float s, float dx, float dy) { (void)ox; (void)oy; (void)s; (void)dx; (void)dy; }
void gfx_sem_transformar(void) {}
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h;
  return (GfxRecorteAnt){ 0 };
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }

void ilhasalvar_acao(const char *c, int b) { (void)c; (void)b; }
void ilhasalvar_passo(Uint32 a)          { (void)a; }
void lstesc_passo(void)                  {}
void enquete_passo(Uint32 a)             { (void)a; }
void enquete_acao(const char *c, int b)  { (void)c; (void)b; }
void juntos_passo(Uint32 a)              { (void)a; }
void juntos_acao(const char *c, int b)   { (void)c; (void)b; }
void juntosui_atualizar(Uint32 a)        { (void)a; }
void dormiu_acao(const char *c, int b)   { (void)c; (void)b; }
static int respostaCofre;
void diarionuvem_acao(int b)             { respostaCofre = b; }
int roteiro_sem_rede(void) { return 0; }
int senseui_ilha_estado(char *txt, size_t tam) { (void)txt; (void)tam; return 0; }
void diarionuvem_acao_desligar(int b)    { (void)b; }
void travarede_ilha_acao(const char *c, int b) { (void)c; (void)b; }
void avisos_ilha_acao(const char *c, int b) { (void)c; (void)b; }
void ilhacart_vendo_acao(const char *c)  { (void)c; }
void avisodisp_por(const char *c)        { (void)c; }
int  avisodisp_tem(const char *c)        { (void)c; return 0; }

// ------------------------------------------------------------------ gfx ---
int gfx_sense_luz(GfxRect r, float raioPx, float fase, const float a[4], const float b[4], const float c[4], const float d[4], float op) {
  (void)r; (void)raioPx; (void)fase; (void)a; (void)b; (void)c; (void)d; (void)op; return 0;
}
int gfx_sense_marca(GfxRect r, float giro, float abre, float pulso, float op) { (void)r; (void)giro; (void)abre; (void)pulso; (void)op; return 0; }
int gfx_sense_fluxo(GfxRect r, float raio, float fase, int campo, float a) { return 0; }
int gfx_sense_material(GfxRect r, float raio, int mat, float still, float p1, float p2, float a) { return 0; }
void gfx_degrade(GfxRect r, float raio, int horizontal, int n, const float *pos, const unsigned *cor) {}
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float raio, float s,
              float a, float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)f; (void)raio; (void)s; (void)a;
  (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel_fora(GfxRect p, float raio, float folga, float esp,
                   float cr, float cg, float cb, float ca) {
  (void)p; (void)raio; (void)folga; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_chrome(GfxRect r, float raio, float a)       { (void)r; (void)raio; (void)a; }
void gfx_dissolver_tela(float a)                      { (void)a; }
int  gfx_efeitos_leves(void)                          { return 1; }
int  gfx_efeitos_minimos(void)                        { return 1; }
float gfx_escala_entrar(void)                         { return 1.0f; }
void  gfx_escala_sair(float a)                        { (void)a; }
float gfx_escala_txt(void)                            { return 1.0f; }
float gfx_escala_ui(void)                             { return 1.0f; }
void  gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float alc,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)raio; (void)cx; (void)cy; (void)alc; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
void gfx_sem_recorte(void)                           {}
void gfx_vidro_chip(GfxRect r, float raio, float f, float a) { (void)r; (void)raio; (void)f; (void)a; }
void gfx_vidro_material(GfxRect r, float raio, float d, float a) { (void)r; (void)raio; (void)d; (void)a; }
void gfx_material_tv(GfxRect r, float raio, int p, float a) { (void)r; (void)raio; (void)p; (void)a; }
void gfx_vidro_cobrir(void) {}
int gfx_vidro_camada;
GLuint gfx_modal_blur_obter(void) { return 0u; }
GLuint gfx_vidro_fonte_fixa(GLuint t) { (void)t; return 0u; }
int layout_modo_mobile(void) { return 0; }
void gfx_vidro_miolo(GfxRect r, float raio, float cr, float cg, float cb, float ca, float a) {
  (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; (void)a;
}
float gfx_opacidade_grupo = 1.0f;
float gfx_tex_aspect_atual;       // dados citados pelo desenho (nao usado aqui)
float gfx_card_forcar_cover_atual;
int   gfx_n_rect;
double gfx_ms_rect;

// ------------------------------------------------------------------ txt ---
int txt_pendentes;
int   txt_largura(TxtEstilo e, const char *s)       { (void)e; return s ? (int)strlen(s) * 8 : 0; }
int   txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) { (void)e; (void)f; return s ? (int)strlen(s) * 8 : 0; }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b; (void)a;
  TxtLinha l; memset(&l, 0, sizeof l); l.w = s ? (int)strlen(s) * 8 : 0; l.h = 20; return l;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)w; return txt_linha(e, s, r, g, b, a);
}
TxtLinha txt_linha_corta_familia(TxtEstilo e, const char *s, int r, int g, int b, int a, float w, TxtFamilia f) {
  (void)f; return txt_linha_corta(e, s, r, g, b, a, w);
}
void  txt_desenhar(TxtLinha l, float x, float y)                 { (void)l; (void)x; (void)y; }
void  txt_desenhar_alpha(TxtLinha l, float x, float y, float a)  { (void)l; (void)x; (void)y; (void)a; }
void  txt_desenhar_peso(TxtLinha l, float x, float y, float a, float p) { (void)l; (void)x; (void)y; (void)a; (void)p; }
void  txt_desenhar_borda(TxtLinha l, float x, float y, int b, float a)  { (void)l; (void)x; (void)y; (void)b; (void)a; }
void  txt_desenhar_tom(TxtLinha l, float x, float y, float cr, float cg, float cb, float a) {
  (void)l; (void)x; (void)y; (void)cr; (void)cg; (void)cb; (void)a;
}
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b,
                      float x, float y, float larg, float leading, float alpha, int maxLinhas) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)larg;
  (void)leading; (void)alpha; (void)maxLinhas; return 0.0f;
}
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tr) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tr; return 0.0f;
}
float sinopse_bloco_corta(TxtEstilo o, const char *t, int r, int g, int b,
                          float x, float y, float w, float leading, float a, int maxL) {
  (void)o; (void)t; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w;
  (void)leading; (void)a; (void)maxL; return 0.0f;
}
float sinopse_entrelinha(TxtEstilo o, float leading) { (void)o; return leading; }
int   tex_marca_escura(const char *c) { (void)c; return 0; }
int   tex_falhou(const char *c)       { (void)c; return 0; }
float tex_aspecto(const char *c)      { (void)c; return 0.0f; }
GLuint tex_obter_larg(const char *c, float l)        { (void)c; (void)l; return 0; }
GLuint tex_obter_larg_qualquer(const char *c, float l) { (void)c; (void)l; return 0; }

// ------------------------------------------------------------------ ui ----
void  ajustes_acento(float *r, float *g, float *b) { if (r) *r = 0.4f; if (g) *g = 0.7f; if (b) *b = 1.0f; }
int   ajustes_relogio_12h(void)   { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
int   ajustes_relogio_ligado(void){ return 1; }
int   ajustes_animacoes_reduzidas(void) { return 0; }
int   ajustes_vidro(void)         { return 1; }
float botao_largura(const char *rotulo, const char *icone, int prim) {
  (void)rotulo; (void)icone; (void)prim; return 120.0f;
}
void  central_segurar_desenhar(GfxRect r, float raio, float a, Uint32 agora) {
  (void)r; (void)raio; (void)a; (void)agora;
}
float central_segurar_progresso(Uint32 agora) { (void)agora; return 0.0f; }
void  desempenho_corpo(int forma, GfxRect r, float a)          { (void)forma; (void)r; (void)a; }
void  desempenho_corpo_tam(int forma, float *w, float *h)      { (void)forma; if (w) *w = 0; if (h) *h = 0; }
int   desempenho_forma(void)                                   { return DS_DESLIGADO; }
void  desempenho_linha(int forma, float x, float yc, float a)  { (void)forma; (void)x; (void)yc; (void)a; }
void  desempenho_linha_tv(int f, float e, float x, float yc, float a) { (void)f; (void)e; (void)x; (void)yc; (void)a; }
float desempenho_linha_w(int forma)                            { (void)forma; return 0.0f; }
void  menu_avatar(float x, float y, float size, float alpha)   { (void)x; (void)y; (void)size; (void)alpha; }
void menu_avatar_perfil(float x, float y, float size, float alpha) { menu_avatar(x, y, size, alpha); }
void menu_avatar_d21(float x, float y, float size, float alpha) { menu_avatar(x, y, size, alpha); }
unsigned gfx_mat_foco_tinta(void) { return GFX_CINZA_RGB(16); }
int   ajustes_idioma(void) { return 0; }
TxtEstilo sinopse_estilo(TxtEstilo original) { return original; }
unsigned ajustes_tinta_sobre_acento(void) { return GFX_CINZA_RGB(255); }
float plrui_botao(float x, float y, const char *rotulo, const char *icone, float foco, float a) {
  (void)x; (void)y; (void)rotulo; (void)icone; (void)foco; (void)a; return 0.0f;
}
float plrui_botao_largura(const char *rotulo, const char *icone) { (void)rotulo; (void)icone; return 0.0f; }
void  plrui_respira(float cx, float cy, float d, Uint32 agora, float a) { (void)cx; (void)cy; (void)d; (void)agora; (void)a; }
void  plrui_trilho(GfxRect r, float frac, float cr, float cg, float cb, float a) {
  (void)r; (void)frac; (void)cr; (void)cg; (void)cb; (void)a;
}
static PonteiroFn cliqueGuardar;
void  ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int b, int c) {
  if (f && a && b == 0 && h == 60.0f) cliqueGuardar = a;
  (void)x; (void)y; (void)w; (void)h; (void)f; (void)a; (void)b; (void)c;
}
void  ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1,
                          PonteiroFn f, PonteiroFn a, int b, int c) {
  (void)x; (void)y; (void)w; (void)h; (void)y0; (void)y1; (void)f; (void)a; (void)b; (void)c;
}
void  ponteiro_alvo_arrastavel(void)      {}
void  ponteiro_alvo_segurar(PonteiroFn f) { (void)f; }
void  ponteiro_camada(void)               {}
void  rec_avatar_estilo(GfxRect a, const char *url, const char *nome, const char *id,
                        float alfa, int estilo) {
  (void)a; (void)url; (void)nome; (void)id; (void)alfa; (void)estilo;
}
void  sintro_tecla_atalho(float x, float y, float lado, float a) { (void)x; (void)y; (void)lado; (void)a; }
int   trailer_tocando(void) { return 0; }

// ------------------------------------------------------------ o teste -----
static int falhas;
#define CHECA(c, msg) do { if (!(c)) { printf("FALHOU: %s (linha %d)\n", msg, __LINE__); falhas++; } \
                           else printf("ok: %s\n", msg); } while (0)
#define VEZ(c) (!strcmp(ilha_aviso_vez(), (c)))

// Um quadro do app: os sinais (rede, botoes dos modais) e depois a ilha.
static void quadros(int n) {
  int i;
  for (i = 0; i < n; i++) { msAgora += 16; ilhasinais_passo(msAgora); ilha_desenhar(msAgora); }
}
static void segundos(int s) { quadros(s * 1000 / 16 + 1); }

static void sessaoLimpa(void) {
  ilha_abrir_sessao();
  ilha_retirar("rede");          // aviso do aparelho: a sessao nova o mantem
  ilhaacao_abrir_sessao();
  farolilha_zerar();
  stubOffline = 0;               // sem mudar a seq: nada de "Internet de volta"
  msAgora += 100000u;
  quadros(10);
}

// O que cada desfazer restaurou (o ctx copiado por ilhaacao.c).
static char restaurado[3][32];
static void desfazerNaoPraMim(const void *c) { snprintf(restaurado[0], sizeof restaurado[0], "%s", (const char *)c); }
static void desfazerSalvar(const void *c)    { snprintf(restaurado[1], sizeof restaurado[1], "%s", (const char *)c); }
static void desfazerAssistido(const void *c) { snprintf(restaurado[2], sizeof restaurado[2], "%s", (const char *)c); }

// As tres acoes diretas, como detail.c/ctxmenu.c, ilhasalvar.c e ctxmenu.c as poem.
static void naoPraMim(void) {
  static const char id[] = "tt0000001";
  IlhaAcao a; memset(&a, 0, sizeof a);
  a.icone = "aj_x"; a.frase = "Não vou mostrar mais"; a.titulo = "Filme"; a.tipo = ILHA_INFO;
  a.desfazer = desfazerNaoPraMim; a.ctx = id; a.ctxN = sizeof id;
  ilhaacao_feita(&a);
}
static void salvar(void) {
  static const char id[] = "tt0000002";
  IlhaAcao a; memset(&a, 0, sizeof a);
  a.icone = "aj_bookmark"; a.frase = "Salvo na biblioteca"; a.titulo = "Filme"; a.onde = "";
  a.tipo = ILHA_ACENTO; a.voltarMantem = 1;
  a.desfazer = desfazerSalvar; a.ctx = id; a.ctxN = sizeof id;
  ilhaacao_feita(&a);
}
static void assistido(void) {
  static const char id[] = "tt0000003";
  IlhaAcao a; memset(&a, 0, sizeof a);
  a.icone = "check"; a.frase = "Marcado como assistido"; a.titulo = "Filme"; a.tipo = ILHA_OK;
  a.desfazer = desfazerAssistido; a.ctx = id; a.ctxN = sizeof id;
  ilhaacao_feita(&a);
}

static void teclaOk(void) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  ilha_evento(&e);
  e.type = SDL_KEYUP;
  ilha_evento(&e);
}

// OK na pilula da acao abre o modal; OK no foco inicial (Desfazer) aciona.
static int desfazerPelaPilula(void) {
  if (!VEZ(ILHA_ACAO_CHAVE) || !ilha_ok_aviso()) return 0;
  ilha_ok_armar();
  ilha_ok_soltar();
  if (!ilha_modal_aberto() || ilha_modal_teste_foco() != 0) return 0;
  quadros(20);
  teclaOk();
  quadros(2);                    // ilhasinais -> ilhaacao_botao(1)
  return 1;
}

// "rede" na ilha, e o de "Sem internet": o de volta vence em 3 s.
static int semInternetNaTela(void) { return VEZ("rede") && stubOffline; }

static void offlineNaTela(void) {
  redeFora(1);
  quadros(40);
}

static void cenarioDesfazer(const char *nome, void (*acao)(void), int qual, const char *id) {
  char m[160];
  sessaoLimpa();
  offlineNaTela();
  snprintf(m, sizeof m, "%s: 'Sem internet' na ilha antes da acao", nome);
  CHECA(semInternetNaTela(), m);
  restaurado[qual][0] = 0;
  acao();
  snprintf(m, sizeof m, "%s: a acao entra na ilha na hora (fura o 'rede' passivo)", nome);
  CHECA(VEZ(ILHA_ACAO_CHAVE), m);
  snprintf(m, sizeof m, "%s: o 'Sem internet' espera na fila", nome);
  CHECA(ilha_tem("rede") && ilha_esperando() == 1, m);
  quadros(40);
  snprintf(m, sizeof m, "%s: pilula da acao interativa (OK abre o modal)", nome);
  CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_ok_aviso(), m);
  snprintf(m, sizeof m, "%s: Desfazer acessivel e acionado", nome);
  CHECA(desfazerPelaPilula(), m);
  snprintf(m, sizeof m, "%s: Desfazer executou a restauracao (%s)", nome, id);
  CHECA(!strcmp(restaurado[qual], id), m);
  snprintf(m, sizeof m, "%s: 'Desfeito' na ilha, 'Sem internet' esperando", nome);
  CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_tem("rede"), m);
  segundos(8);
  snprintf(m, sizeof m, "%s: acabada a acao, o 'Sem internet' volta sozinho", nome);
  CHECA(semInternetNaTela(), m);
  segundos(5);
  snprintf(m, sizeof m, "%s: e fica (e o de 60 min, nao o de volta)", nome);
  CHECA(semInternetNaTela(), m);
}

// ESTRESSE DETERMINISTICO (cenario 11). Operacoes ao acaso (semente fixa):
// queda/volta da rede, P1 reais, P2, P3, as tres acoes e o tempo passando.
// A cada operacao e a cada quadro:
//   I1. offline, o "Sem internet" nunca esta na tela com uma acao na fila;
//   I2. uma acao aceita (ilha_tem logo depois) aparece antes de sumir;
//   I3. um P1 real aceito aparece antes de sumir. Para nao medir a lotacao
//       entre P1 (sai o P1 mais novo; regra antiga), so entra P1 novo com no
//       maximo 4 P1 esperando.
// No fim a rede volta e tudo que esperava tem que aparecer.
#define EST_P1 8
static unsigned estSemente = 20261213u;
static unsigned estAcaso(unsigned n) { estSemente = estSemente * 1103515245u + 12345u; return (estSemente >> 16) % n; }
static int estP1Pend[EST_P1], estAcaoPend, estQuadrosRede, estViolou[3];
static const char *estOnde;

static void estVerificar(void) {
  char ch[8];
  int k;
  for (k = 0; k < EST_P1; k++) {
    if (!estP1Pend[k]) continue;
    snprintf(ch, sizeof ch, "s1-%d", k);
    if (VEZ(ch)) estP1Pend[k] = 0;
    else if (!ilha_tem(ch)) {
      estP1Pend[k] = 0;
      if (!estViolou[2]++) printf("  estresse I3 (%s): P1 %s sumiu sem aparecer\n", estOnde, ch);
    }
  }
  if (estAcaoPend) {
    if (VEZ(ILHA_ACAO_CHAVE)) estAcaoPend = 0;
    else if (!ilha_tem(ILHA_ACAO_CHAVE)) {
      estAcaoPend = 0;
      if (!estViolou[1]++) printf("  estresse I2 (%s): acao aceita sumiu sem aparecer\n", estOnde);
    }
  }
  if (stubOffline && estQuadrosRede > 0 && VEZ("rede") && ilha_tem(ILHA_ACAO_CHAVE))
    if (!estViolou[0]++) printf("  estresse I1 (%s): 'Sem internet' na tela com acao na fila\n", estOnde);
}
static void estQuadros(int n) {
  int i;
  for (i = 0; i < n; i++) { quadros(1); estQuadrosRede++; estVerificar(); }
}
static int estP1Esperando(void) {
  int k, n = 0;
  for (k = 0; k < EST_P1; k++) n += estP1Pend[k];
  return n;
}

static void estresse(void) {
  char ch[8];
  int op, k;
  sessaoLimpa();
  memset(estP1Pend, 0, sizeof estP1Pend);
  estAcaoPend = 0; estQuadrosRede = 1;
  for (op = 0; op < 4000; op++) {
    unsigned r = estAcaso(100);
    estOnde = "operacao";
    if (r < 10) { redeFora(!stubOffline); estQuadrosRede = 0; }
    else if (r < 25) {
      k = (int)estAcaso(EST_P1);
      snprintf(ch, sizeof ch, "s1-%d", k);
      if (!ilha_tem(ch) && estP1Esperando() <= 4) {
        ilha_avisar(ch, ILHA_ERRO, "aj_puzzle", ch, 1000u + estAcaso(6000u), 0);
        if (ilha_tem(ch) && !VEZ(ch)) estP1Pend[k] = 1;
      }
    } else if (r < 40) {
      snprintf(ch, sizeof ch, "s2-%u", estAcaso(8));
      ilha_avisar(ch, ILHA_ACENTO, "sino", ch, 1000u + estAcaso(6000u), 0);
    } else if (r < 50) {
      snprintf(ch, sizeof ch, "s3-%u", estAcaso(8));
      ilha_avisar(ch, ILHA_INFO, "sino", ch, 1000u + estAcaso(6000u), 0);
    } else if (r < 65) {
      unsigned qual = estAcaso(3);
      if (qual == 0) naoPraMim(); else if (qual == 1) salvar(); else assistido();
      estAcaoPend = ilha_tem(ILHA_ACAO_CHAVE) && !VEZ(ILHA_ACAO_CHAVE);
    } else if (r < 90) {
      estVerificar();
      estQuadros(1 + (int)estAcaso(120));
      continue;
    } else {
      estVerificar();
      estQuadros(1 + (int)estAcaso(8) * 1000 / 16);
      continue;
    }
    estVerificar();
  }
  estOnde = "fim";
  if (stubOffline) { redeFora(0); estQuadrosRede = 0; }
  estQuadros(150 * 1000 / 16);
  CHECA(!estViolou[0], "11: estresse I1 ('Sem internet' nunca na tela com acao esperando)");
  CHECA(!estViolou[1], "11: estresse I2 (acao aceita sempre aparece)");
  CHECA(!estViolou[2], "11: estresse I3 (P1 real aceito sempre aparece)");
  CHECA(!estAcaoPend && !estP1Esperando() && !ilha_esperando(), "11: no fim, com a rede de volta, tudo apareceu");
  printf("  estresse: I1=%d I2=%d I3=%d violacoes\n", estViolou[0], estViolou[1], estViolou[2]);
}

// T4. O gesto só vale se a pergunta ficou visível desde o pressionamento.
// O relógio passa por zero durante a entrada, como numa sessão longa de TV.
static void perguntaCofre(int reduz) {
  sessaoLimpa();
  anim_politica_reduzida = reduz;
  respostaCofre = 0;
  IlhaModal m = {.cabecalho = 2, .nBotoes = 2, .prazoMs = 15000u,
                 .titulo = "Guardar?", .botao = {"Guardar", "Agora nao"}};
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "diario-cofre", .texto = m.titulo, .modal = &m, .ms = 15000u});
  quadros(40);
  CHECA(ilha_aviso_abrir(), "D-12: aviso abre a pergunta");
  cliqueGuardar = NULL;
  msAgora = (Uint32)-90;
  ilha_desenhar(msAgora);
  msAgora += reduz ? 119 : 319;
  ilha_desenhar(msAgora);
  teclaOk();
  CHECA(!cliqueGuardar && ilha_modal_teste_foco() < 0, "D-12: sem clique ou OK antes do marco");
  quadros(1);
  CHECA(cliqueGuardar && ilha_modal_teste_foco() == 0 && !respostaCofre,
        "D-12: Guardar recebe foco sem aceitar OK antecipado");
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = SDLK_RETURN;
  e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  ilha_evento(&e);
  ilha_coberta(1);
  quadros(1);
  if (cliqueGuardar) cliqueGuardar(0, 0);
  quadros(1);
  e.type = SDL_KEYUP;
  ilha_evento(&e);
  quadros(1);
  CHECA(ilha_modal_aberto() && !respostaCofre, "D-12: cobertura invalida tecla e clique pendentes");

  // O sistema pode parar de enviar quadros por mais que o prazo do aviso.
  const Uint8 perda[] = {SDL_WINDOWEVENT_MINIMIZED, SDL_WINDOWEVENT_HIDDEN,
                         SDL_WINDOWEVENT_FOCUS_LOST, 0};
  const Uint8 volta[] = {SDL_WINDOWEVENT_RESTORED, SDL_WINDOWEVENT_SHOWN,
                         SDL_WINDOWEVENT_FOCUS_GAINED, 0};
  for (int i = 0; i < 4; i++) {
    e.type = SDL_KEYDOWN;
    ilha_evento(&e);
    SDL_Event ciclo = { .type = perda[i] ? SDL_WINDOWEVENT : SDL_APP_WILLENTERBACKGROUND };
    ciclo.window.event = perda[i];
    ilha_ciclo_evento(&ciclo);
    CHECA(ilha_janela_suspensa(), "O aviso congela antes do último quadro");
    if (cliqueGuardar) cliqueGuardar(0, 0);
    msAgora += 16000;
    if (i & 1) ilha_desenhar(msAgora);  // Também há sistemas que seguem desenhando.
    ciclo.type = volta[i] ? SDL_WINDOWEVENT : SDL_APP_DIDENTERFOREGROUND;
    ciclo.window.event = volta[i];
    ilha_ciclo_evento(&ciclo);
    CHECA(!ilha_janela_suspensa(), "O aviso volta com o foco da janela");
    quadros(1);
    e.type = SDL_KEYUP;
    ilha_evento(&e);
    quadros(1);
    CHECA(ilha_modal_aberto() && !respostaCofre && ilha_modal_teste_foco() == 0,
          "D-12: retomar preserva o prazo e não confirma o OK da janela anterior");
  }
  if (cliqueGuardar) cliqueGuardar(0, 0);
  quadros(1);
  CHECA(!ilha_modal_aberto() && respostaCofre == 1, "D-12: novo clique confirmado chega ao Cofre");
  sessaoLimpa();
}

int main(void) {
  anim_politica_reduzida = 1;
  farolilha_relogio(relSeg, relMs);
  ilha_relogio_visivel(0);
  ilha_ancorar(1600.0f, 30.0f, 1);
  ilhasinais_iniciar();
  msAgora = 100000u;

  // --- 1-3. offline + acao direta: Desfazer na hora e funcional -------------
  cenarioDesfazer("1 Nao e para mim", naoPraMim, 0, "tt0000001");
  cenarioDesfazer("2 Salvar", salvar, 1, "tt0000002");
  cenarioDesfazer("3 Assistido", assistido, 2, "tt0000003");

  // --- 4. offline continuo: a acao vence e o aviso volta com o prazo dele ---
  sessaoLimpa();
  offlineNaTela();
  msAgora += 59u * 60u * 1000u;   // 59 min de "Sem internet" ja lidos
  quadros(2);
  CHECA(semInternetNaTela(), "4: 'Sem internet' ainda na ilha aos 59 min");
  naoPraMim();
  CHECA(VEZ(ILHA_ACAO_CHAVE), "4: a acao entra na hora");
  segundos(7);                    // ninguem toca: a acao vence (6 s)
  CHECA(semInternetNaTela(), "4: a acao venceu e o 'Sem internet' voltou sozinho");
  msAgora += 2u * 60u * 1000u;    // passa da hora cheia
  quadros(2);
  CHECA(!ilha_tem("rede"), "4: o aviso voltou com o prazo que faltava (nao recomeca 60 min)");

  // --- 5. reconexao com a acao na tela: nada de "Sem internet" velho --------
  sessaoLimpa();
  offlineNaTela();
  salvar();
  quadros(40);
  CHECA(VEZ(ILHA_ACAO_CHAVE), "5: a acao na ilha, offline");
  redeFora(0);                    // a rede volta (ilhasinais: "Internet de volta")
  quadros(2);
  CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_tem("rede"), "5: a acao segue; 'rede' trocado na fila");
  segundos(7);
  CHECA(!ilha_tem(ILHA_ACAO_CHAVE), "5: a acao fechou");
  segundos(4);
  CHECA(!ilha_tem("rede"), "5: so o 'Internet de volta' (3 s) passou; o 'Sem internet' nao voltou");
  //    o mesmo com o modal do Desfazer aberto e acionado durante a reconexao
  sessaoLimpa();
  offlineNaTela();
  restaurado[1][0] = 0;
  salvar();
  quadros(40);
  ilha_ok_armar(); ilha_ok_soltar();
  CHECA(ilha_modal_aberto(), "5b: o modal do Desfazer abriu offline");
  redeFora(0);
  quadros(20);
  teclaOk();
  quadros(2);
  CHECA(!strcmp(restaurado[1], "tt0000002"), "5b: Desfazer restaurou depois da reconexao");
  segundos(7);
  segundos(4);
  CHECA(!ilha_tem("rede") && VEZ(""), "5b: depois do 'Desfeito' nao volta 'Sem internet' velho");

  // --- 6. P1 de verdade: a acao nao o fura nem o esconde --------------------
  sessaoLimpa();
  ilha_avisar("addon:Fonte", ILHA_ERRO, "aj_puzzle", "O addon Fonte não respondeu", 6000u, 0);
  quadros(40);
  CHECA(VEZ("addon:Fonte"), "6: P1 do addon na ilha");
  redeFora(1);                    // a rede cai com o P1 na tela: P1 nao fura P1
  quadros(2);
  CHECA(VEZ("addon:Fonte") && ilha_tem("rede"), "6: 'Sem internet' espera o P1");
  naoPraMim();
  CHECA(VEZ("addon:Fonte"), "6: a acao NAO fura o P1 critico");
  CHECA(ilha_tem(ILHA_ACAO_CHAVE), "6: a acao espera na fila");
  segundos(7);                    // o P1 vence
  CHECA(VEZ(ILHA_ACAO_CHAVE), "6: vencido o P1, a acao vem antes do 'Sem internet' passivo");
  restaurado[0][0] = 0;
  quadros(40);
  CHECA(desfazerPelaPilula() && !strcmp(restaurado[0], "tt0000001"), "6: Desfazer funciona depois do P1");
  segundos(8);
  CHECA(semInternetNaTela(), "6: e o 'Sem internet' volta no fim");
  //    6b. P1 de verdade chegando com a acao na tela (offline): ele nao some
  sessaoLimpa();
  offlineNaTela();
  naoPraMim();
  ilha_avisar("addon:Fonte", ILHA_ERRO, "aj_puzzle", "O addon Fonte não respondeu", 6000u, 0);
  CHECA(VEZ("addon:Fonte"), "6b: o P1 fura a acao (regra de sempre)");
  segundos(7);
  CHECA(VEZ(ILHA_ACAO_CHAVE), "6b: depois do P1, a acao (que ele furou) e nao o 'Sem internet'");
  segundos(7);
  CHECA(semInternetNaTela(), "6b: e no fim o 'Sem internet'");
  //    6c. offline na tela, P1 espera atras dele; a acao fura so o passivo e,
  //        quando acaba, o P1 vem antes do 'Sem internet' (nao fica escondido)
  sessaoLimpa();
  offlineNaTela();
  ilha_avisar("addon:Fonte", ILHA_ERRO, "aj_puzzle", "O addon Fonte não respondeu", 6000u, 0);
  CHECA(VEZ("rede"), "6c: P1 nao fura P1 (o 'rede' segue na tela)");
  naoPraMim();
  CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_tem("addon:Fonte"), "6c: a acao fura so o passivo; P1 preservado na fila");
  segundos(7);
  CHECA(VEZ("addon:Fonte"), "6c: acabada a acao, o P1 critico aparece");
  segundos(7);
  CHECA(semInternetNaTela(), "6c: e depois o 'Sem internet'");

  // --- 7. a rede cai com a acao na tela / pendente --------------------------
  //    7a. Salvar online, a rede cai com ele na pilula, e o usuario faz
  //        "Nao e para mim": o Desfazer segue na tela.
  sessaoLimpa();
  salvar();
  quadros(40);
  CHECA(VEZ(ILHA_ACAO_CHAVE), "7a: Salvar online na ilha");
  redeFora(1);
  quadros(40);
  CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_tem("rede"), "7a: a queda nao tira a acao da tela ('rede' espera)");
  restaurado[0][0] = 0;
  naoPraMim();
  CHECA(VEZ(ILHA_ACAO_CHAVE), "7a: 'Nao e para mim' offline na ilha na hora");
  quadros(40);
  CHECA(desfazerPelaPilula() && !strcmp(restaurado[0], "tt0000001"), "7a: Desfazer acessivel e restaura");
  segundos(8);
  CHECA(semInternetNaTela(), "7a: no fim, o 'Sem internet'");
  //    7b. a acao PENDENTE (atras de um P2) quando a rede cai: o "Sem
  //        internet" fura o P2, mas a acao nao fica presa atras dele.
  sessaoLimpa();
  ilha_avisar("aviso-p2", ILHA_ACENTO, "sino", "Um aviso", 20000u, 0);
  quadros(40);
  salvar();
  CHECA(VEZ("aviso-p2") && ilha_tem(ILHA_ACAO_CHAVE), "7b: Salvar espera o P2");
  redeFora(1);
  quadros(2);
  CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_tem("rede") && ilha_tem("aviso-p2"),
        "7b: a queda nao prende a acao pendente (ela vai para a tela)");
  restaurado[0][0] = 0;
  naoPraMim();
  CHECA(VEZ(ILHA_ACAO_CHAVE), "7b: a acao seguinte troca a da tela");
  quadros(40);
  CHECA(desfazerPelaPilula() && !strcmp(restaurado[0], "tt0000001"), "7b: Desfazer acessivel e restaura");
  segundos(8);
  CHECA(semInternetNaTela(), "7b: depois o 'Sem internet' (antes do P2)");

  // --- 8. fila cheia de P1 reais atras do "Sem internet" --------------------
  sessaoLimpa();
  offlineNaTela();
  {
    char ch[8];
    int k, todos = 1;
    for (k = 0; k < 6; k++) {
      snprintf(ch, sizeof ch, "p1-%d", k);
      ilha_avisar(ch, ILHA_ERRO, "aj_puzzle", ch, 6000u, 0);
    }
    CHECA(semInternetNaTela() && ilha_esperando() == 6, "8: 'Sem internet' na tela, seis P1 reais na fila cheia");
    salvar();
    CHECA(VEZ(ILHA_ACAO_CHAVE), "8: a acao fura o 'Sem internet'");
    for (k = 0; k < 6; k++) { snprintf(ch, sizeof ch, "p1-%d", k); todos = todos && ilha_tem(ch); }
    CHECA(todos, "8: nenhum dos seis P1 reais sai da fila para guardar o 'Sem internet'");
    quadros(40);
    CHECA(ilha_ok_aviso(), "8: Desfazer acessivel");
    segundos(7);
    CHECA(VEZ("p1-0"), "8: depois da acao, os P1 reais na ordem");
  }

  // --- 9. reconexao nao poe o "Internet de volta" na frente -----------------
  //    9a. de um P1 real que esperava
  sessaoLimpa();
  offlineNaTela();
  ilha_avisar("addon:Fonte", ILHA_ERRO, "aj_puzzle", "O addon Fonte não respondeu", 6000u, 0);
  salvar();
  CHECA(VEZ(ILHA_ACAO_CHAVE), "9a: a acao na tela, P1 real e 'rede' na fila");
  redeFora(0);
  quadros(2);
  segundos(7);
  CHECA(VEZ("addon:Fonte"), "9a: depois da acao vem o P1 real, nao o 'Internet de volta'");
  segundos(7);
  CHECA(VEZ("rede") && !stubOffline, "9a: e depois o 'Internet de volta'");
  segundos(4);
  CHECA(!ilha_tem("rede"), "9a: que vence em 3 s");
  //    9b. de um P2 que esperava (a troca reordena pela nova prioridade)
  sessaoLimpa();
  offlineNaTela();
  ilha_avisar("aviso-p2", ILHA_ACENTO, "sino", "Um aviso", 6000u, 0);
  salvar();
  CHECA(VEZ(ILHA_ACAO_CHAVE), "9b: a acao na tela, 'rede' e P2 na fila");
  redeFora(0);
  quadros(2);
  segundos(7);
  CHECA(VEZ("aviso-p2"), "9b: o 'Internet de volta' (P3) desce para depois do P2");
  segundos(7);
  CHECA(VEZ("rede"), "9b: e vem depois dele");

  // --- 10. (R3) segunda queda / fila cheia na queda -------------------------
  //    10a. dois P1 de 6 s; queda e volta durante o primeiro: "Internet de
  //         volta" na tela depois deles; Salvar espera; a rede cai de novo.
  sessaoLimpa();
  ilha_avisar("k0", ILHA_ERRO, "aj_puzzle", "k0", 6000u, 0);
  ilha_avisar("k1", ILHA_ERRO, "aj_puzzle", "k1", 6000u, 0);
  redeFora(1); quadros(40);
  redeFora(0); quadros(40); segundos(12);
  CHECA(VEZ("rede") && !stubOffline, "10a: 'Internet de volta' na tela");
  restaurado[1][0] = 0;
  salvar(); quadros(10);
  CHECA(ilha_tem(ILHA_ACAO_CHAVE), "10a: Salvar aceito (esperando o de volta)");
  {
    Uint32 queda = msAgora;
    redeFora(1); quadros(2);
    CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_tem("rede"), "10a: a nova queda cede a vez a acao");
    quadros(40);
    CHECA(desfazerPelaPilula() && !strcmp(restaurado[1], "tt0000002"), "10a: Desfazer acessivel e restaura");
    segundos(8);
    CHECA(semInternetNaTela(), "10a: depois, o 'Sem internet'");
    msAgora = queda + 59u * 60u * 1000u; quadros(2);
    CHECA(semInternetNaTela(), "10a: com o saldo da hora (ainda aos 59 min)");
    msAgora = queda + 61u * 60u * 1000u; quadros(2);
    CHECA(!ilha_tem("rede"), "10a: e vence na hora (nao recomeca)");
  }
  //    10b. seis P2: um na tela, cinco e "Nao e para mim" na fila cheia; a
  //         queda repoe o P2 interrompido sem despejar a acao.
  sessaoLimpa();
  {
    char ch[8];
    int k;
    for (k = 0; k < 6; k++) {
      snprintf(ch, sizeof ch, "p2-%d", k);
      ilha_avisar(ch, ILHA_ACENTO, "sino", ch, 6000u, 0);
    }
    quadros(40);
    restaurado[0][0] = 0;
    naoPraMim();
    CHECA(ilha_tem(ILHA_ACAO_CHAVE) && ilha_esperando() == 6, "10b: acao aceita na fila cheia (5 P2 + acao)");
    offlineNaTela();
    CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_ok_aviso(), "10b: na queda a acao vai para a tela, interativa");
    CHECA(desfazerPelaPilula() && !strcmp(restaurado[0], "tt0000001"), "10b: Desfazer restaura");
  }
  //    10c. seis P1: um na tela, cinco e Salvar na fila cheia; a queda nao
  //         despeja a acao (nem um P1): sem vaga, o aviso passivo fica de fora.
  sessaoLimpa();
  {
    char ch[8];
    int k, todos = 1;
    for (k = 0; k < 6; k++) {
      snprintf(ch, sizeof ch, "p1-%d", k);
      ilha_avisar(ch, ILHA_ERRO, "aj_puzzle", ch, 6000u, 0);
    }
    quadros(40);
    restaurado[1][0] = 0;
    salvar();
    CHECA(ilha_tem(ILHA_ACAO_CHAVE) && ilha_esperando() == 6, "10c: acao aceita na fila cheia (5 P1 + acao)");
    offlineNaTela();
    for (k = 0; k < 6; k++) { snprintf(ch, sizeof ch, "p1-%d", k); todos = todos && ilha_tem(ch); }
    CHECA(todos && ilha_tem(ILHA_ACAO_CHAVE), "10c: na queda ficam os seis P1 e a acao");
    segundos(36);
    CHECA(VEZ(ILHA_ACAO_CHAVE) && ilha_ok_aviso(), "10c: depois dos P1, a acao interativa");
    CHECA(desfazerPelaPilula() && !strcmp(restaurado[1], "tt0000002"), "10c: Desfazer restaura");
  }
  //    10d. com a vaga, a acao que chega a fila cheia (5 P1 + "Sem internet")
  //         tira o aviso passivo, nunca um P1.
  sessaoLimpa();
  {
    char ch[8];
    int k, todos = 1;
    ilha_avisar("p1-0", ILHA_ERRO, "aj_puzzle", "p1-0", 6000u, 0);
    quadros(40);
    redeFora(1); quadros(2);
    for (k = 1; k < 6; k++) {
      snprintf(ch, sizeof ch, "p1-%d", k);
      ilha_avisar(ch, ILHA_ERRO, "aj_puzzle", ch, 6000u, 0);
    }
    CHECA(VEZ("p1-0") && ilha_tem("rede") && ilha_esperando() == 6, "10d: P1 na tela, 5 P1 + 'Sem internet' na fila");
    assistido();
    for (k = 0; k < 6; k++) { snprintf(ch, sizeof ch, "p1-%d", k); todos = todos && ilha_tem(ch); }
    CHECA(todos && ilha_tem(ILHA_ACAO_CHAVE), "10d: a acao entra sem tirar P1 (sai o aviso passivo)");
  }

  // --- 11. (R3) estresse: invariantes a cada operacao e a cada quadro --------
  estresse();
  perguntaCofre(0);
  perguntaCofre(1);

  if (falhas) { printf("ilha_acao_offline: %d falha(s)\n", falhas); return 1; }
  printf("ilha_acao_offline: tudo ok\n");
  return 0;
}

// Escala da tela (gfx.c): neste teste a interface fica em 100%.
float gfx_escala(void) { return 1.0f; }
