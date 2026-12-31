// Fluxo 07 · Suite dos 8 testes de integracao do contrato (README.md / perfil.md).
// Compilado em 6 partes (-DF07_INTEG_PARTE=1..6) por tests/f07_contrato_integracao.sh
// com -ffunction-sections -fdata-sections -Wl,--gc-sections em S0 (-O1 -Werror) e S1 (ASan+UBSan).
//
//   PARTE=1 -> Testes #1 e #2 (perfil.c: T9 5 campos, 199/200/201 ms, H-15->H-16->H-01 foco travas)
//   PARTE=2 -> Teste  #3      (diarioui.c: D-01->D-09 excluir preservando vizinha / D-06 / D-07)
//   PARTE=3 -> Testes #4 e #8 (conquistas.c + cristal.inc + celebracao.inc: segmento Conquistas,
//                              J-07->J-11->Back, A-04 apice/recuperacao/2x Back/duck/fila/semVideo)
//   PARTE=4 -> Teste  #5      (travaui.c: S-05 OK@143 ms 1x vs Back@150 ms 0x + S-33 sem rede)
//   PARTE=5 -> Teste  #6      (companion.c: S-18 expirado/renovar/confirmacao atrasada ignorada)
//   PARTE=6 -> Teste  #7      (perfilsel.c + perfisedit.c: G-03 PIN errado/sem rede, G-12 Manter,
//                              G-02 8s Back->Login+OK vs G-05 Back->Login direto)

#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define CHECK(c) do { if (!(c)) { \
  fprintf(stderr, "FALHOU %s:%d: %s\n", __FILE__, __LINE__, #c); exit(1); \
} } while (0)

// ===================================================================== PARTE 1
// Testes #1 e #2: Hub Perfil (T9 5 campos + H-15 -> H-16 -> H-01)
#if F07_INTEG_PARTE == 1
#define NV_PERFIL_TEST
#include "../src/perfil.c"

void gfx_mini_liberar(GfxMini *m) { *m = (GfxMini){0}; }

static int gPerfilAtivo = 1, gSessao = 1, gTrakt = 1, gSimkl = 0, gInfantil = 0;
static int gRecAtivo = 1, gRecN = 2, gRecNovas = 0;
static ContaPerfil gPerfis[2] = { { .indice = 1, .nome = "Henrique" }, { .indice = 2, .nome = "Ana" } };

Uint32 SDL_GetTicks(void) { return 1000u; }
int sessao_logada(void) { return gSessao; }
int trakt_ativo(void) { return gTrakt; }
int simkl_ativo(void) { return gSimkl; }
int perfil_infantil_ativo(void) { return gInfantil; }
int perfis_ativo(void) { return gPerfilAtivo; }
const ContaPerfil *perfis_item_ativo(void) { return &gPerfis[gPerfilAtivo == 2 ? 1 : 0]; }
int recomenda_ativo(void) { return gRecAtivo; }
int recomenda_n(void) { return gRecN; }
int recomenda_n_novas(void) { return gRecNovas; }
int ajustes_vidro(void) { return 1; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int ajustes_tinta_foco(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
float ajustes_acento_tinta(float *r, float *g, float *b) { if (r) *r = 0.2f; if (g) *g = 0.6f; if (b) *b = 1.0f; return 0.0f; }
int ajustes_foco_acento(void) { return 0; }
int ajustes_foco_branco(void) { return 1; }
void gfx_degrade(GfxRect r, float ra, int h, int n, const float *p, const unsigned *c) { (void)r;(void)ra;(void)h;(void)n;(void)p;(void)c; }
int gfx_efeitos_minimos(void) { return 1; }
int companionui_aberta(void) { return 0; }
int ajustes_menu_topo(void) { return 0; }
void travaui_perfil_atualizar(float dt) { (void)dt; }
int travaui_pediu_serie(char *id, size_t tam) { (void)id; (void)tam; return 0; }
void gfx_sombra_caixa_sob(GfxRect r, float ra, float dx, float dy, float bl, unsigned c, float a) { (void)r;(void)ra;(void)dx;(void)dy;(void)bl;(void)c;(void)a; }
const char *i18n(const char *s) { return s ? s : ""; }
int menu_aberto(void) { return 0; }
void ponteiro_ocultar(void) {}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)fo; (void)at; (void)a; (void)b;
}
int socialvis_n_amigos(void) { return 0; }
const SvAmigo *socialvis_amigo(int i) { (void)i; return NULL; }
int caca_n(void) { return 0; }
int caca_info(int i, CacaInfo *s) { (void)i; (void)s; return 0; }
int caca_n_filmes(int i) { (void)i; return 0; }
int caca_filme(int i, int j, CacaFilme *s) { (void)i; (void)j; (void)s; return 0; }
int caca_proximo_filme(int i, CacaFilme *s) { (void)i; (void)s; return -1; }
void caca_chave(int t, long a, const char *l, char *d, size_t n) {
  (void)t; (void)a; (void)l; if (d && n) d[0] = 0;
}
void cqd_mapa(CqMapa *m) { if (m) memset(m, 0, sizeof *m); }
void cqd_carregar(CqEstado *s) { if (s) memset(s, 0, sizeof *s); }
void cqd_atualizar_local(void) {}
int companion_conectados(void) { return 0; }
int companion_dispositivos(CompDispositivo *d, int max) { (void)d; (void)max; return 0; }
void companionui_abrir_gerenciar(void) {}
void companionui_fechar(void) {}
int companionui_aberto(void) { return 0; }
int companionui_evento(const SDL_Event *e) { (void)e; return 0; }
void companionui_atualizar(float dt, Uint32 ag) { (void)dt; (void)ag; }
void companionui_desenhar(Uint32 ag) { (void)ag; }
void travaui_perfil_entrar(void) {}
int travaui_aberto(void) { return 0; }
void travaui_evento(const SDL_Event *e) { (void)e; }
void travaui_atualizar(float dt, Uint32 ag) { (void)dt; (void)ag; }
void travaui_desenhar(Uint32 ag) { (void)ag; }
int trava_n_ativas(void) { return 0; }
int trava_n_bloqueados(void) { return 0; }
int diario_perfil_dados_mes(int p, int a, int m, PerfilDados *d, long long ag) {
  (void)p; (void)a; (void)m; (void)d; (void)ag; return 0;
}
int diario_perfil_n_mes(int p, int a, int m) { (void)p; (void)a; (void)m; return 0; }
int diario_n(int p) { (void)p; return 0; }
unsigned diario_geracao(int p) { (void)p; return 1u; }
unsigned diario_dono_geracao(void) { return 1u; }
unsigned caca_revisao(void) { return 1u; }
unsigned long long trakt_credencial_geracao(void) { return 1u; }
unsigned long long simklauth_credencial_copiar(char *d, size_t n) { (void)d; (void)n; return 1u; }
int ajustes_idioma(void) { return 0; }
void diario_dormiu_listar(int p, DiarioEntrada *o, int max, int *n) {
  (void)p; (void)o; (void)max; if (n) *n = 0;
}
int diario_nome(const char *id, char *t, size_t tt, int *a, char *p, size_t tp) {
  (void)id; (void)a; if (t && tt) t[0] = 0; if (p && tp) p[0] = 0; return 0;
}
int cat_indice_por_imdb(const char *id) { (void)id; return -1; }
const CatItem *cat_item(int idx) { (void)idx; return NULL; }
void arte_metahub_preencher(CatItem *it) { (void)it; }
GLuint tex_obter_larg(const char *p, float w) { (void)p; (void)w; return 0; }
float tex_aspecto(const char *p) { (void)p; return 1.0f; }
float gfx_tex_aspect_atual;
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float ra,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)f; (void)px; (void)py; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel(GfxRect r, float ra, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float al,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)cx; (void)cy; (void)al; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_girar(float rad, float cx, float cy) { (void)rad; (void)cx; (void)cy; }
void gfx_sem_girar(void) {}
void gfx_transformar(float ox, float oy, float s, float dx, float dy) {
  (void)ox; (void)oy; (void)s; (void)dx; (void)dy;
}
void gfx_sem_transformar(void) {}
int gfx_transformado(void) { return 0; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0};
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
void gfx_material_tv(GfxRect r, float ra, int p, float a) { (void)r; (void)ra; (void)p; (void)a; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void gfx_escala_sair(float ant) { (void)ant; }
TxtFamilia txt_fonte_interface(void) { return (TxtFamilia)0; }
int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) {
  (void)e; (void)f; return s ? (int)strlen(s) * 9 : 0;
}
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo; (void)peso; return (TxtEstilo)0; }
static const char *gLinha;
static int gLinhas;                        // quantas vezes gLinha foi escrita na tela
static TxtLinha linhaTela(const char *s) {
  if (gLinha && s && !strcmp(s, gLinha)) gLinhas++;
  return (TxtLinha){ .w = 100, .h = 24 };
}
TxtLinha txt_linha_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)e; (void)r; (void)g; (void)b; (void)a; return linhaTela(s);
}
TxtLinha txt_linha_corta_bruta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max) {
  (void)e; (void)r; (void)g; (void)b; (void)a; (void)max; return linhaTela(s);
}
TxtLinha txt_linha_familia_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float max, TxtFamilia f) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; (void)f;
  return (TxtLinha){ .w = (int)max, .h = 24 };
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b,
                      float x, float y, float w, float ld, float a, int ml) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)ld; (void)a; (void)ml;
  return 28.0f;
}
float plrui_seg_ex(const char *const *rot, const int *cont, int n, int ativo,
                   float sel, float foco, float x, float y, float a, int m) {
  (void)rot; (void)cont; (void)n; (void)ativo; (void)sel; (void)foco; (void)x; (void)y; (void)a; (void)m;
  return 260.0f;
}
void plrui_material(GfxRect r, float ra, int m, float a) { (void)r; (void)ra; (void)m; (void)a; }
void plrui_pilula_foco(GfxRect r, float a) { (void)r; (void)a; }
void plrui_linha_foco(GfxRect r, float ra, float a) { (void)r; (void)ra; (void)a; }
void plrui_trilho(GfxRect r, float f, float cr, float cg, float cb, float a) {
  (void)r; (void)f; (void)cr; (void)cg; (void)cb; (void)a;
}
void plrilha_hora_atual(char *d, size_t n) { snprintf(d, n, "20:14"); }
int ajustes_relogio_ligado(void) { return 1; }
int ajustes_conquistas(void) { return 1; }

int diario_percorrer(int p, const DiarioFiltro *q, DiarioVisita v, void *c) { (void)p; (void)q; (void)v; (void)c; return 0; }
int cat_copiar_por_id(const char *id, const char *tipo, CatItem *d) { (void)id; (void)tipo; (void)d; return 0; }
int diario_n_titulos(int p) { (void)p; return 0; }
int diario_titulo_i(int p, int i, DiarioTitulo *t) { (void)p; (void)i; (void)t; return 0; }
int diario_perfil_sobre(int p, PerfilSobre *o, long long q) { (void)p; (void)o; (void)q; return 0; }
static PerfilDados mkDados(int ano, int mes, int filmes, int min) {
  PerfilDados d;
  memset(&d, 0, sizeof d);
  d.ano = ano; d.mes = mes; d.filmes = filmes; d.minutos = min; d.diasAtivosMes = 5;
  d.ultimaSync = 1765000000LL;
  return d;
}

int main(void) {
  // Teste #1: T9 mes out -> selec nov -> recebe nov -> falha out + 5 campos + 199/200/201 ms
  CHECK(!f07_t9_esqueleto(199, 1, 0));
  CHECK(f07_t9_esqueleto(200, 1, 0));
  CHECK(f07_t9_esqueleto(201, 1, 0));

  perfil_teste_definir_agora_ms(1000u, 1765000000LL); // dez/2025
  perfil_abrir();
  int serv = perfil_servico_atual();
  // Seleciona outubro (mes 10/2025) e dispara carga
  carregarMesSelecionado(2025, 10, 1);
  unsigned gOut = perfil_geracao_t9();
  CHECK(gOut != 0u);
  // Seleciona novembro (mes 11/2025) antes da resposta de outubro
  carregarMesSelecionado(2025, 11, 1);
  unsigned gNov = perfil_geracao_t9();
  CHECK(gNov != gOut && gNov != 0u);
  // Recebe novembro valido nos 5 campos
  PerfilDados dNov = mkDados(2025, 11, 14, 1520);
  perfil_definir_dados_pedido(&dNov, gPerfilAtivo, serv, 2025, 11, gNov);
  CHECK(perfil_estado() == PERFIL_ESTADO_PRONTO);
  CHECK(dados.mes == 11 && dados.filmes == 14);
  // Falha atrasada de outubro (geracao antiga) DEVE ser descartada
  perfil_definir_estado_pedido(PERFIL_ESTADO_ERRO, "falha out", gPerfilAtivo, serv, 2025, 10, gOut);
  CHECK(perfil_estado() == PERFIL_ESTADO_PRONTO && dados.filmes == 14);
  // Erro com geracao=0 DEVE ser descartado
  perfil_definir_estado_pedido(PERFIL_ESTADO_ERRO, "gen 0", gPerfilAtivo, serv, 2025, 11, 0u);
  CHECK(perfil_estado() == PERFIL_ESTADO_PRONTO && dados.filmes == 14);
  // Resposta de outro servico ou outro perfil DEVE ser descartada
  PerfilDados dOutro = mkDados(2025, 11, 99, 9999);
  perfil_definir_dados_pedido(&dOutro, gPerfilAtivo, serv ^ 2, 2025, 11, gNov);
  CHECK(dados.filmes == 14);
  perfil_definir_dados_pedido(&dOutro, 2, serv, 2025, 11, gNov);
  CHECK(dados.filmes == 14);

  // Teste #2: H-01 foco Travas -> refresh c/ cache (H-15) -> erro (H-16 STALE) -> sucesso (H-01)
  perfil_focar_chave("porta:travas");
  CHECK(!strcmp(perfil_foco_chave(), "porta:travas"));
  perfil_definir_carregando(1);
  CHECK(perfil_estado() == PERFIL_ESTADO_ATUALIZANDO);
  CHECK(!strcmp(perfil_foco_chave(), "porta:travas"));
  CHECK(dados.filmes == 14);
  perfil_definir_estado_pedido(PERFIL_ESTADO_INDISPONIVEL, "sem rede", gPerfilAtivo, serv, 2025, 11, gNov);
  CHECK(perfil_estado() == PERFIL_ESTADO_STALE);
  CHECK(!strcmp(perfil_foco_chave(), "porta:travas"));
  CHECK(dados.filmes == 14);
  PerfilDados dNov2 = mkDados(2025, 11, 16, 1700);
  perfil_definir_dados_pedido(&dNov2, gPerfilAtivo, serv, 2025, 11, gNov);
  CHECK(perfil_estado() == PERFIL_ESTADO_PRONTO);
  CHECK(!strcmp(perfil_foco_chave(), "porta:travas"));
  CHECK(dados.filmes == 16);

  // Sem Diario nesta TV e com numeros da conta o mes nao esta vazio; sem numero nenhum, esta.
  perfil_atualizar(.016f, 1000);
  CHECK(!PM.f.n && pmSoNumeros() && !pmVazio());
  focoZ1 = Z1_VAZIO; perfil_atualizar(.016f, 1000);
  CHECK(focoZ1 == Z1_CARTAO);
  eventoVisaoGeral(SDLK_UP, 0, 0); CHECK(focoZ1 == Z1_MES);
  gLinha = "16 filmes · 5 dias"; gLinhas = 0; pmMes(1000, 1); CHECK(gLinhas > 0);
  dNov2.filmes = 0;
  perfil_definir_dados_pedido(&dNov2, gPerfilAtivo, serv, 2025, 11, gNov);
  CHECK(pmVazio());
  gLinha = "O primeiro filme acende o mês."; gLinhas = 0; pmMes(1000, 1); CHECK(gLinhas > 0);

  puts("[PASS] Testes #1 e #2 (T9 5 campos + H-15->H-16->H-01 foco Travas)");
  return 0;
}

// ===================================================================== PARTE 2
// Teste #3: Diario D-01 -> D-09 excluir preservando vizinha / vazio D-06 / D-07
#elif F07_INTEG_PARTE == 2
#define NV_DIARIOUI_TEST
#include "../src/diarioui.c"

typedef struct { char nome[128]; char *dados; } ArqMem;
static ArqMem fsArqs[32];
static int fsN;
static int gPerfil = 1;

char *dados_ler(const char *nome) {
  for (int i = 0; i < fsN; i++)
    if (!strcmp(fsArqs[i].nome, nome)) return strdup(fsArqs[i].dados);
  return NULL;
}
int dados_gravar(const char *nome, const char *c) {
  for (int i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, nome)) {
      free(fsArqs[i].dados);
      fsArqs[i].dados = strdup(c ? c : "");
      return 1;
    }
  }
  if (fsN >= 32) return 0;
  snprintf(fsArqs[fsN].nome, sizeof fsArqs[fsN].nome, "%s", nome);
  fsArqs[fsN].dados = strdup(c ? c : "");
  fsN++;
  return 1;
}
int dados_gravar_leve(const char *n, const char *c) { return dados_gravar(n, c); }
int dados_apagar(const char *n) {
  for (int i = 0; i < fsN; i++) {
    if (!strcmp(fsArqs[i].nome, n)) {
      free(fsArqs[i].dados);
      fsArqs[i] = fsArqs[--fsN];
      return 1;
    }
  }
  return 0;
}
Uint32 SDL_GetTicks(void) { return 1000u; }
int perfis_ativo(void) { return gPerfil; }
int rede_saude_offline(void) { return 0; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }

uint64_t perfis_sessao_geracao(void) { return 1u; }
int perfis_sessao_atual(uint64_t g) { return g == 1u; }
void reacao_nota_sincronizar(const char *imdb, int nota) { (void)imdb; (void)nota; }
int sessao_logada(void) { return 0; }
int trakt_ativo(void) { return 0; }
int trakt_aguardando(void) { return 0; }
int trakt_recusada(void) { return 0; }
int trakt_nota_vinculo(int p, char *o) { (void)p; (void)o; return 0; }
int simkl_ativo(void) { return 0; }
int simkl_aguardando(void) { return 0; }
int simkl_nota_vinculo(int p, char *o) { (void)p; (void)o; return 0; }
int ajustes_vidro(void) { return 1; }
int ajustes_animacoes_reduzidas(void) { return 1; }
int ajustes_animacoes_reduzidas_usuario(void) { return ajustes_animacoes_reduzidas(); }
int ajustes_tinta_foco(void) { return 0; }
int ajustes_relogio_ligado(void) { return 0; }
int ajustes_relogio_12h(void) { return 0; }
int ajustes_relogio_negrito(void) { return 0; }
int ajustes_menu_topo(void) { return 0; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
const char *i18n(const char *s) { return s ? s : ""; }
int menu_aberto(void) { return 0; }
void ponteiro_ocultar(void) {}
int ponteiro_evento(const SDL_Event *e, void (*fn)(const SDL_Event *)) { (void)e; (void)fn; return 0; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)fo; (void)at; (void)a; (void)b;
}
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned m, int k) {
  (void)c; (void)t; (void)i; (void)x; (void)m; (void)k;
}
int ilha_modal_aberto(void) { return 0; }
void diarionuvem_status(DiarioNuvemStatus *s) { if (s) memset(s, 0, sizeof *s); }
void diarionuvem_sincronizar_agora(void) {}
void diarionuvem_definir(int a) { (void)a; }
void diarionuvem_pedir_desligar(void) {}

static void key(SDL_Keycode sym) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = sym;
  diarioui_evento(&ev);
}

static void addEnt(const char *id, int tipo, int t, int e, long long quando) {
  DiarioEntrada d;
  memset(&d, 0, sizeof d);
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = (unsigned char)tipo;
  d.temporada = (unsigned short)t;
  d.episodio = (unsigned short)e;
  d.quando = quando;
  d.durSeg = 6000;
  d.origem = 'n';
  CHECK(diario_adicionar(0, &d) >= 0);
}

int main(void) {
  // Relogio fixo: 15 dez 2026 12:00 UTC
  diarioui_relogio_teste = 1797336000LL;
  diario_iniciar();

  // 1 entrada em novembro/2026 (mes anterior) + 3 entradas em dezembro/2026 (2 filmes + 1 serie)
  addEnt("tt0000100", DIARIO_FILME, 0, 0, 1794744000LL);
  addEnt("tt0000201", DIARIO_FILME, 0, 0, 1796644800LL);
  addEnt("tt0000202", DIARIO_FILME, 0, 0, 1796817600LL);
  addEnt("tt0000203", DIARIO_SERIE, 1, 1, 1797076800LL);

  // A fita abre no mais novo e anda para tras com Esquerda.
  diarioui_abrir_mes(2026, 12);
  CHECK(diarioui_teste_fita_n() == 3 && diarioui_teste_fita_sel() == 2);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:tt0000203:1:1"));
  key(SDLK_LEFT);
  key(SDLK_LEFT);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:tt0000201"));
  // Segurar a seta na ponta nao troca de mes; apertar de novo troca, e volta.
  { SDL_Event ev; memset(&ev, 0, sizeof ev);
    ev.type = SDL_KEYDOWN; ev.key.keysym.sym = SDLK_LEFT; ev.key.repeat = 1;
    diarioui_evento(&ev); }
  CHECK(!strcmp(diarioui_foco_chave(), "diario:tt0000201"));
  key(SDLK_LEFT);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:tt0000100"));
  key(SDLK_RIGHT);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:tt0000201"));
  // OK leva aos botoes; Opcoes abre a pagina com a vez certa, e Apagar e a ultima linha.
  key(SDLK_RETURN);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:acao:ver"));
  for (int i = 0; i < 3; i++) key(SDLK_RIGHT);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:acao:acoes"));
  key(SDLK_RETURN);
  CHECK(diarioui_teste_folha() == FOLHA_ACOES);
  CHECK(!strcmp(S.folhaEnt.id, "tt0000201") && S.folhaEnt.tipo == DIARIO_FILME);
  int acts[8], na = diarioui_teste_acoes_folha(acts, 8);
  CHECK(na >= 2 && acts[na - 1] == ACT_APAGAR);
  for (int i = 0; i < na - 1; i++) key(SDLK_DOWN);
  key(SDLK_RETURN);
  // Apagada: a vizinha da direita assume o lugar.
  CHECK(diarioui_teste_fita_n() == 2 && diarioui_teste_fita_sel() == 0);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:tt0000202"));
  // O foco no filtro ja filtra; o cartaz fora do filtro encolhe, mas fica.
  dfFiltrar(DF_SERIES);
  CHECK(diarioui_teste_fita_n() == 2 && !strcmp(diarioui_foco_chave(), "diario:tt0000203:1:1"));
  S.folhaEnt = D.f.v[D.sel].e;
  apagarEntradaDiario();
  dfRecarregar(1);
  // O filtro que ficou vazio volta sozinho para Tudo.
  CHECK(diarioui_teste_filtro() == DF_TUDO && diarioui_teste_fita_n() == 1);
  S.folhaEnt = D.f.v[D.sel].e;
  apagarEntradaDiario();
  dfRecarregar(1);
  CHECK(diarioui_teste_fita_n() == 0);
  CHECK(!strcmp(diarioui_foco_chave(), "diario:vazio:mes-anterior"));
  key(SDLK_RETURN);
  int a = 0, m = 0;
  diarioui_teste_mes(&a, &m);
  CHECK(a == 2026 && m == 11 && diarioui_teste_fita_n() == 1);

  for (int i = 0; i < fsN; i++) free(fsArqs[i].dados);
  puts("[PASS] Teste #3 (fita do Diario, filtros, apagar e mes vazio)");
  return 0;
}

// ===================================================================== PARTE 3
// Testes #4 e #8: Conquistas (segmento preservado) + Celebracao Platina (apice,
// recuperacao, 2x Back 300/950 ms, duck restaurado, fila cheia, semVideo)
#elif F07_INTEG_PARTE == 30
#include "caca.h"
#include <stdio.h>
#include <string.h>
extern int gT4Pergunta;
int travaui_foco_origem(void) { return gT4Pergunta == 1; }
int travaui_foco_espera(void) { return gT4Pergunta == 2; }
extern int gDuckChamadas, gSomPlatinaChamadas, gFadePlatina;
extern float gUltDuckDb;
extern int gSemSom, gFechando;
int player_som_platina_preparar(void) {
  if (gFechando < 0) return -1;
  if (!gFechando) return 1;
  --gFechando;
  return 0;
}
int player_som_platina_pronto(void) { return !gSemSom; }
void player_duck_conquista(float db) { gUltDuckDb = db; gDuckChamadas++; }
void player_som_platina(void) { gSomPlatinaChamadas++; }
void player_som_platina_parar(int fadeMs) { gFadePlatina = fadeMs; }
extern const char *gCacaChave;
extern unsigned gCacaIdade;
extern uint64_t gSessaoCq;
extern int gTravaCq;
uint64_t perfis_sessao_geracao(void) { return gSessaoCq; }
int perfis_sessao_atual(uint64_t g) { return g == gSessaoCq; }
int perfis_sessao_tentar(uint64_t g) { return perfis_sessao_atual(g) ? gTravaCq : 0; }
void perfis_sessao_destravar(void) { CHECK(gTravaCq == 1); }
int caca_aviso_recente(const char *chave, unsigned janelaMs) {
  return gCacaChave && gCacaIdade <= janelaMs && (!chave || !strcmp(chave, gCacaChave));
}
int caca_n_filmes(int i) { (void)i; return 3; }
int caca_filme(int i, int j, CacaFilme *f) {
  (void)i;
  if (j < 0 || j > 2) return 0;
  memset(f, 0, sizeof *f);
  f->tmdb = 120 + j;
  f->visto = !j;
  snprintf(f->imdb, sizeof f->imdb, "tt000012%d", j);
  return 1;
}
int caca_n(void) { return 1; }
int caca_info(int i, CacaInfo *s) {
  if (i != 0 || !s) return 0;
  memset(s, 0, sizeof *s);
  s->tipo = CACA_SAGA; s->alvo = 119; s->vistos = 1; s->total = 3;
  snprintf(s->nome, sizeof s->nome, "O Senhor dos Aneis");
  return 1;
}
int caca_proximo_filme(int i, CacaFilme *s) {
  if (i != 0) return -1;
  if (s) {
    memset(s, 0, sizeof *s);
    snprintf(s->imdb, sizeof s->imdb, "tt0167261");
    snprintf(s->titulo, sizeof s->titulo, "As Duas Torres");
  }
  return 0;
}
void caca_chave(int t, long a, const char *l, char *d, size_t n) {
  (void)t; (void)l; snprintf(d, n, "saga:%ld", a);
}

#elif F07_INTEG_PARTE == 3
#include "../src/conquistas.c"

static int gPerfilAtivo = 1;
static Uint32 gTicks = 5000u;
int gT4Pergunta;
unsigned gfx_quadro_n;
int gDuckChamadas, gSomPlatinaChamadas, gFadePlatina;
float gUltDuckDb = 0.0f;
int gSemSom, gFechando;
static CqEstado gDiskCq;
static int gDiskGravacoes, gCqdAtualizacoes;
const char *gCacaChave;
unsigned gCacaIdade;
uint64_t gSessaoCq = 1;
int gTravaCq = 1;

void cqd_sincronizar_servidor(void) {}
void cqd_atualizar_local(void) { gCqdAtualizacoes++; }
void cqd_carregar(CqEstado *s) { *s = gDiskCq; }
int cqd_gravar(const CqEstado *s) { gDiskCq = *s; gDiskGravacoes++; return 1; }
int cqd_raridade(const char *ch) {
  if (!strcmp(ch, "dir:rara") || !strcmp(ch, "dir:antiga")) return 120;
  if (!strcmp(ch, "dir:recente")) return 400;
  return 20; // <5% Lendaria
}
int cqd_sugestoes_diario(CqSugestao *o, int max) { (void)o; (void)max; return 0; }
const CqTrilha *cqd_trilha_buscar(const char *ch) { (void)ch; return NULL; }
int trilhas_abrir(const char *ch) { (void)ch; return 0; }

int perfis_ativo(void) { return gPerfilAtivo; }
const ContaPerfil *perfis_item_ativo(void) { return NULL; }
int ajustes_conquistas(void) { return 1; }
int ajustes_conquistas_aviso(void) { return 1; }
int ajustes_idioma(void) { return 0; }
unsigned diario_geracao(int p) { (void)p; return 1; }
void caca_previa(int t, long a, const char *n, const char *f) { (void)t; (void)a; (void)n; (void)f; }
static int gT7Reduzido;
int ajustes_animacoes_reduzidas(void) { return gT7Reduzido; }
int ajustes_vidro(void) { return 1; }
int ajustes_relogio_ligado(void) { return 0; }
float ajustes_acento_tinta(float *r, float *g, float *b) { if (r) *r = 1; if (g) *g = 1; if (b) *b = 1; return 0.0f; }
int gfx_efeitos_minimos(void) { return 0; }
const char *i18n(const char *s) { return s ? s : ""; }
Uint32 SDL_GetTicks(void) { return gTicks; }
unsigned cat_revisao_itens(void) { return 0u; }
int cat_n(void) { return 0; }
// Como spotpessoa.c: sem rede a falha fica presa ao termo, e so outro termo a solta.
static int gPesRede = 1, gPesPedidos, gPesFalhou;
static char gPesTermo[96];
void spotpessoa_pedir(const char *q, Uint32 ag) {
  (void)ag;
  if (!strcmp(q, gPesTermo)) return;
  snprintf(gPesTermo, sizeof gPesTermo, "%s", q);
  gPesFalhou = q[0] && !gPesRede;
  gPesPedidos += q[0] != 0;
}
void spotpessoa_atualizar(Uint32 ag) { (void)ag; }
unsigned spotpessoa_geracao(void) { return 0u; }
int spotpessoa_n(const char *t) { return !t[0] ? 0 : strcmp(t, gPesTermo) ? -1 : gPesFalhou ? SPP_FALHOU : 1; }
int spotpessoa_item(const char *t, int i, SpotPessoa *o) {
  if (i) return 0;
  memset(o, 0, sizeof *o);
  o->tmdb = 525; snprintf(o->nome, sizeof o->nome, "%s", t);
  return 1;
}
void busca_normalizar(const char *in, char *out, size_t n) { snprintf(out, n, "%s", in ? in : ""); }
int busca_codepoints(const char *s) { return (int)strlen(s ? s : ""); }
size_t busca_apagar_ultimo(char *s, size_t n) { (void)n; size_t l = strlen(s); if (l) s[--l] = 0; return l; }
TxtEstilo txt_papel(int corpo, int peso) { (void)corpo; (void)peso; return (TxtEstilo)0; }
TxtEstilo txt_papel_vod(int corpo, int peso) { (void)corpo; (void)peso; return (TxtEstilo)0; }
const char *desc_chave_tmdb(void) { return ""; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)fo; (void)at; (void)a; (void)b;
}
GLuint tex_obter_larg(const char *p, float w) { (void)p; (void)w; return 0; }
float tex_aspecto(const char *p) { (void)p; return 1.0f; }
float gfx_tex_aspect_atual;
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float ra,
              float cr, float cg, float cb, float ca) {
  (void)r; (void)t; (void)m; (void)f; (void)px; (void)py; (void)ra; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {
  (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_anel(GfxRect r, float ra, float esp, float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float al,
                   float cr, float cg, float cb, float ca) {
  (void)r; (void)ra; (void)cx; (void)cy; (void)al; (void)cr; (void)cg; (void)cb; (void)ca;
}
void gfx_transformar(float ox, float oy, float s, float dx, float dy) {
  (void)ox; (void)oy; (void)s; (void)dx; (void)dy;
}
void gfx_sem_transformar(void) {}
int gfx_transformado(void) { return 0; }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){0};
}
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
float gfx_escala(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_tela_txt(void) { return 1.0f; }
float gfx_escala_txt_entrar(void) { return 1.0f; }
void gfx_escala_sair(float ant) { (void)ant; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 9 : 0; }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; (void)w;
  return (TxtLinha){ .w = 40, .h = 22 };
}
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b,
                      float x, float y, float w, float ld, float a, int ml) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)ld; (void)a; (void)ml;
  return 28.0f;
}
void plrui_trilho(GfxRect r, float f, float cr, float cg, float cb, float a) {
  (void)r; (void)f; (void)cr; (void)cg; (void)cb; (void)a;
}
void plrilha_hora_atual(char *d, size_t n) { snprintf(d, n, "20:14"); }

static void key(SDL_Keycode sym) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = sym;
  conquistas_evento(&ev);
}
static int avKey(SDL_Keycode sym) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = sym;
  return conquistas_aviso_evento(&ev);
}

int main(void) {
  // Prepara 3 conquistas no disco (1 pendente nivel 5 Platina)
  memset(&gDiskCq, 0, sizeof gDiskCq);
  cqregra_registrar(&gDiskCq, "dir:nolan", CQ_FAM_DIRETOR, "De ponta a ponta", 2, 6, 11, 100);
  cqregra_registrar(&gDiskCq, "trilha:mundo", CQ_FAM_EXPLORADOR, "Volta ao mundo", 5, 10, 10, 200);
  gDiskCq.e[0].avisado = 2;
  gDiskCq.e[1].avisado = 0; // pendente nivel 5!

  // ---- Teste #4: J-07 -> J-11 -> Back -> sair Perfil -> reabrir preservando Conquistas
  conquistas_teste_esquecer();
  // Com jornada, o Perfil cai direto nela, no proximo filme.
  conquistas_abrir_do_perfil();
  CHECK(conquistas_aberto() && conquistas_vista() == V_JDET && conquistas_foco() >= B_FILME0);
  gTicks += 400u;
  key(SDLK_ESCAPE);
  CHECK(!conquistas_aberto());
  // Cristais: abre no mais alto que ja tem (Volta ao mundo, platina).
  conquistas_abrir_grade();
  CHECK(conquistas_vista() == V_HUB && conquistas_segmento() == HUB_CONQUISTAS);
  CHECK(!strcmp(conquistas_foco_chave(), "cristal:explorador:1"));
  { int fam[3], niv[3];
    CHECK(conquistas_cristais(fam, niv) == 2 && fam[0] == CQ_FAM_EXPLORADOR && niv[0] == 5);
    CHECK(fam[1] == CQ_FAM_DIRETOR && niv[1] == 2 && !niv[2]); }
  key(SDLK_LEFT);
  CHECK(!strcmp(conquistas_foco_chave(), "cristal:explorador:0"));
  for (int i = 0; i < 20; i++) key(SDLK_LEFT);
  CHECK(!strcmp(conquistas_foco_chave(), "cristal:trilhas:0"));     // para na ponta
  gTicks += 400u;
  key(SDLK_ESCAPE);
  CHECK(!conquistas_aberto());
  // O emblema da celebracao abre no cristal dele.
  conquistas_abrir_emblema("trilha:mundo");
  CHECK(!strcmp(conquistas_foco_chave(), "cristal:explorador:1"));
  // Buscar pessoas: digita, apaga e volta fechando.
  conquistas_abrir_pessoas();
  CHECK(view == V_BUSCA && conquistas_editando_pessoa());
  foco = B_TECLA0;
  key(SDLK_RETURN);
  CHECK(!strcmp(consulta, "a"));
  for (int i = 0; i < 40; i++) key(SDLK_RIGHT);
  CHECK(foco == B_TECLA0 + 27);
  key(SDLK_RETURN);
  CHECK(!consulta[0]);
  // Sem rede a sugestao nao morre: nao fica pronta, tenta de novo sozinha e, com OK, na hora.
  memset(pesSug, 0, sizeof pesSug);
  pesN = 2; pesPedida = -1; pesDono = perfis_ativo(); pesGer = diario_geracao(0);
  snprintf(pesSug[0].nome, sizeof pesSug[0].nome, "Christopher Nolan");
  snprintf(pesSug[1].nome, sizeof pesSug[1].nome, "Hans Zimmer");
  gPesRede = 0; gPesPedidos = 0;
  for (int i = 0; i < 100; i++) pessoas_passo(.016f, gTicks += 16);
  CHECK(gPesPedidos == 1 && !pesSug[0].pronto && !pesSug[1].pronto && pesFalhou);
  for (int i = 0; i < 300; i++) pessoas_passo(.016f, gTicks += 16);
  CHECK(gPesPedidos == 2 && !pesSug[0].pronto);
  gPesRede = 1; foco = B_PESSOA0; pesAtual = 0;
  key(SDLK_RETURN);
  CHECK(conquistas_aberto() && view == V_BUSCA);
  for (int i = 0; i < 4; i++) pessoas_passo(.016f, gTicks += 16);
  CHECK(pesSug[0].pronto && pesSug[0].p.tmdb == 525 && pesSug[1].p.tmdb == 525 && !pesFalhou);
  pesN = 0;
  gTicks += 400u;
  key(SDLK_ESCAPE);
  CHECK(!conquistas_aberto());
  conquistas_ocultar();

  // T-04 na Jornada: a chave sobrevive aos dois marcos. Mesmo enquanto
  // opaco, o alvo de origem nao recebe OK nem eventos antigos do ponteiro.
  conquistas_abrir_jornadas(0);
  int revisao = versaoAlvos;
  pt_foco(B_FILME0 + 1, revisao);
  CHECK(view == V_JDET && foco == B_FILME0 + 1 && !pediuTitulo);
  Item itens[MAX_ITENS], alvo = {0};
  int nItens = montar(itens);
  for (int i = 0; i < nItens; i++) if (itens[i].id == foco) alvo = itens[i];
  CHECK(alvo.id && !adiar_foco_trava(alvo));
  for (int etapa = 0; etapa < 3; etapa++) {
    gT4Pergunta = etapa == 1 ? 2 : 1;
    gfx_quadro_n++;
    CHECK(adiar_foco_trava(alvo) == (etapa != 1));
    CHECK((quadroTrava == gfx_quadro_n) == (etapa != 1));
    CHECK(qf(B_FILME0 + 1) == (etapa != 1) && qf(B_SW_HOME) == 0);
    pt_foco(B_JOPC, revisao);
    pt_ativar(B_FILME0 + 1, revisao);
    key(SDLK_RETURN);
    key(SDLK_ESCAPE);
    CHECK(view == V_JDET && !pediuTitulo && versaoAlvos == revisao);
    CHECK(!strcmp(conquistas_foco_chave(), "jornada:saga:119/filme:121"));
  }
  gT4Pergunta = 0;
  // OK: o cartaz afunda, e a pagina abre ao soltar, nunca antes de 130 ms.
  SDL_Event solta = {.type = SDL_KEYUP};
  solta.key.keysym.sym = SDLK_RETURN;
  key(SDLK_RETURN);
  conquistas_evento(&solta);
  conquistas_atualizar(.060f, gTicks += 60);
  CHECK(!pediuTitulo);
  conquistas_atualizar(.080f, gTicks += 80);
  CHECK(conquistas_pediu_titulo(NULL, 0, NULL) && !pediuTitulo);
  // Segurar abre as Opcoes e nao abre o filme; soltar depois nao faz nada.
  key(SDLK_RETURN);
  for (int i = 0; i < 6; i++) conquistas_atualizar(.090f, gTicks += 90);
  CHECK(jorOpcoes && foco == B_SW_HOME && !pediuTitulo);
  conquistas_evento(&solta);
  conquistas_atualizar(.200f, gTicks += 200);
  CHECK(jorOpcoes && !pediuTitulo);
  gTicks += 1000;
  key(SDLK_ESCAPE);
  CHECK(!jorOpcoes && foco == B_FILME0 + 1);
  // Mudar de filme com o OK preso desiste do toque.
  key(SDLK_RETURN); key(SDLK_RIGHT); key(SDLK_LEFT);
  key(SDLK_RIGHT); conquistas_atualizar(.050f, gTicks += 50); key(SDLK_LEFT);
  conquistas_evento(&solta);
  conquistas_atualizar(.200f, gTicks += 200);
  CHECK(!pediuTitulo && foco == B_FILME0 + 1);

  // A jornada inteira na tela: filmes, pe e Opcoes, so com o D-pad.
  CHECK(foco == B_FILME0 + 1);
  key(SDLK_RIGHT); CHECK(foco == B_FILME0 + 2);
  key(SDLK_RIGHT); CHECK(foco == B_FILME0 + 2);                 // acabou: nao pula para o cristal
  key(SDLK_UP);    CHECK(foco == B_FILME0 + 2);
  key(SDLK_DOWN);  CHECK(foco == B_JPIL0);
  key(SDLK_UP);    CHECK(foco == B_FILME0 + 2);                 // volta ao mesmo filme
  key(SDLK_DOWN); key(SDLK_RIGHT); CHECK(foco == B_JNOVA);
  key(SDLK_RIGHT); CHECK(foco == B_JOPC);
  key(SDLK_RIGHT); CHECK(foco == B_JOPC);
  key(SDLK_RETURN); CHECK(jorOpcoes && foco == B_SW_HOME);
  key(SDLK_UP); CHECK(foco == B_SW_HOME);
  for (int i = 0; i < 9; i++) key(SDLK_DOWN);
  CHECK(foco == B_SW_PARAR);
  gTicks += 1000;
  key(SDLK_ESCAPE); CHECK(!jorOpcoes && view == V_JDET && foco == B_JOPC);
  conquistas_ocultar();

  // ---- Teste #8: A-04 Platina (apice, recuperacao pre-apice, 2x Back 300/950ms, duck=0, sem duplicar)
  gDiskCq.e[1].avisado = 0;
  gDiskGravacoes = 0;
  conquistas_aviso_armar_pronto();
  CHECK(conquistas_aviso_aberto());
  // Decisao #6: em t=0 NAO gravou avisado ainda!
  CHECK(gDiskGravacoes == 0 && gDiskCq.e[1].avisado == 0);
  // Avanca 200 ms (< apice 1000 ms) e interrompe -> NAO grava avisado (preserva recuperacao!)
  for (int i = 0; i < 20; i++) conquistas_atualizar(0.01f, 5000u + (Uint32)(i * 10));
  CHECK(cel.at.ativa && cel.at.nivel == CEL_PLATINA && !cel.at.apiceAtingido);
  CHECK(gDiskCq.e[1].avisado == 0);
  conquistas_aviso_fechar();
  CHECK(fabsf(gUltDuckDb) < 1e-4f);
  CHECK(gDiskCq.e[1].avisado == 0);

  // Rearma (recuperacao real!) e testa Back 2x (300 ms e 950 ms)
  conquistas_aviso_armar_pronto();
  CHECK(conquistas_aviso_aberto());
  for (int i = 0; i < 30; i++) conquistas_atualizar(0.01f, 6000u + (Uint32)(i * 10));
  CHECK(cel.at.ativa && !cel.at.skip);
  // 1o Back aos 300 ms: Platina captura (retorna 1) e salta ao assentamento
  CHECK(avKey(SDLK_ESCAPE) == 1);
  CHECK(cel.at.skip == 1);
  // Avanca ate ~950 ms (mais 650 ms -> assentou, atingiu apice e gravou avisado uma vez!)
  for (int i = 0; i < 65; i++) conquistas_atualizar(0.01f, 6300u + (Uint32)(i * 10));
  CHECK(gDiskCq.e[1].avisado == 5);
  // 2o Back passa ao player (retorna 0) e inicia saida / libera ganho
  CHECK(avKey(SDLK_ESCAPE) == 0);
  for (int i = 0; i < 60; i++) conquistas_atualizar(0.01f, 7000u + (Uint32)(i * 10));
  CHECK(!conquistas_aviso_aberto());
  CHECK(fabsf(gUltDuckDb) < 1e-4f);
  // Rearmar nao duplica (ja avisado no disco)
  conquistas_aviso_armar_pronto();
  CHECK(!conquistas_aviso_aberto());

  // Fallback fora do video (semVideo=1) nao escurece o video
  gDiskCq.e[1].avisado = 0;
  conquistas_aviso_armar();
  conquistas_atualizar(0.016f, 8000u);
  CHECK(cel.at.ativa && cel.at.semVideo == 1);
  // R10: no fallback ha som de UI sem tocar no ganho de qualquer player.
  gSomPlatinaChamadas = gDuckChamadas = 0;
  for (int i = 0; i < 110; i++) conquistas_atualizar(0.01f, 8020u + (Uint32)(i * 10));
  CHECK(gSomPlatinaChamadas == 1 && gDuckChamadas == 0 && gUltDuckDb == 0.0f);
  conquistas_aviso_fechar();

  // Retomada antes da rampa, com o dispositivo anterior em fechamento.
  // Verifica os três resultados possíveis sem esperar por tempo de parede.
  for (int caso = 0; caso < 3; ++caso) {
    gDiskCq.e[1].avisado = 0;
    gSomPlatinaChamadas = 0;
    conquistas_aviso_armar_pronto();
    conquistas_atualizar(0, 8000u);
    CHECK(cel.at.somPreparado);
    conquistas_aviso_suspender(1);
    CHECK(!cel.at.somPreparado);
    gFechando = caso == 0 ? 2 : caso == 1 ? 100 : -1;
    conquistas_aviso_suspender(0);
    for (int i = 1; i <= 110; ++i) {
      conquistas_atualizar(.01f, 8000u + (Uint32)(i * 10));
      if (i <= 2) CHECK(!cel.at.somPreparado);
      if (i == 3) CHECK(cel.at.somPreparado == (caso == 0));
      if (caso != 0) CHECK(gUltDuckDb == 0);
      if (caso == 2 || (caso == 1 && i >= 88)) CHECK(cel.at.somFalhou);
      if (i == 90) gFechando = 0; // Uma saída tardia nunca dispara o som.
    }
    CHECK(gSomPlatinaChamadas == (caso == 0));
    CHECK(cel.at.somFalhou == (caso != 0));
    conquistas_aviso_fechar();
  }

  // Falha de saída antes, durante o ataque e depois do início do som.
  // O ganho volta no mesmo quadro e a recuperação não dispara som atrasado.
  for (int falha = 0; falha < 3; ++falha) {
    gDiskCq.e[1].avisado = 0;
    gSomPlatinaChamadas = 0;
    conquistas_aviso_armar_pronto();
    for (int i = 0; i < 160; ++i) {
      gSemSom = i == (falha == 0 ? 88 : falha == 1 ? 95 : 131);
      conquistas_atualizar(.01f, 8010u + (Uint32)(i * 10));
      if (gSemSom || cel.at.somFalhou) CHECK(gUltDuckDb == 0);
    }
    CHECK(cel.at.somFalhou && gSomPlatinaChamadas == (falha == 2));
    CHECK(!cel.at.somTocado || cel.at.somCortado);
    conquistas_aviso_fechar();
  }

  // R01/R04: com video, aos 1000 ms toca som e reduz o ganho a -12 dB.
  gDiskCq.e[1].avisado = 0;
  conquistas_aviso_armar_pronto();
  conquistas_atualizar(0.016f, 8000u);
  CHECK(cel.at.ativa && !cel.at.semVideo);
  gSomPlatinaChamadas = 0;
  for (int i = 0; i < 110; i++) conquistas_atualizar(0.01f, 8020u + (Uint32)(i * 10));
  CHECK(gSomPlatinaChamadas == 1 && gUltDuckDb < -11.0f);
  CHECK(fabsf(gUltDuckDb + 12.0f) < 1e-4f);
  for (int i = 0; i < 20; i++) conquistas_atualizar(0.01f, 9120u + (Uint32)(i * 10));
  CHECK(avKey(SDLK_RETURN) == 1 && gFadePlatina == 150);
  for (int i = 0; i < 15; i++) conquistas_atualizar(0.01f, 9320u + (Uint32)(i * 10));
  CHECK(fabsf(gUltDuckDb + 6.0f) < 1e-4f);
  for (int i = 0; i < 15; i++) conquistas_atualizar(0.01f, 9470u + (Uint32)(i * 10));
  CHECK(fabsf(gUltDuckDb) < 1e-4f);
  conquistas_aviso_fechar();
  CHECK(fabsf(gUltDuckDb) < 1e-4f);

  // R13: auto-next durante o som. Solta o ganho no mesmo quadro,
  // preserva a pose ate o fade e nao duplica o credito ao rearmar.
  gDiskCq.e[1].avisado = 0;
  gFadePlatina = -1;
  conquistas_aviso_armar_pronto();
  conquistas_atualizar(0.0f, 10000u);
  for (int i = 1; i <= 130; i++) conquistas_atualizar(0.01f, 10000u + (Uint32)(i * 10));
  CHECK(cel.at.somTocado && gUltDuckDb == -12.0f && gDiskCq.e[1].avisado == 5);
  conquistas_aviso_player_saiu();
  CHECK(cel.at.saindo && cel.at.somCortado && gFadePlatina == 0 && gUltDuckDb == 0);
  conquistas_aviso_armar_pronto();
  CHECK(!cel.n);
  for (int i = 1; i <= 18; i++) {
    conquistas_atualizar(0.01f, 11300u + (Uint32)(i * 10));
    CHECK(!gUltDuckDb && cel.at.ativa == (i < 18));
  }
  CHECK(!conquistas_aviso_aberto());

  // Mais de tres membros no agregado, seguidos de outro evento. O apice
  // deve confirmar o grupo inteiro sem consumir o proximo aviso.
  memset(&gDiskCq, 0, sizeof gDiskCq);
  for (int i = 0; i < 7; i++) {
    char chave[32];
    snprintf(chave, sizeof chave, "trilha:grupo-%d", i);
    CHECK(cqregra_registrar(&gDiskCq, chave, CQ_FAM_TRILHA, "Trilha", 2, 5, 10, 100 + i) == 2);
  }
  conquistas_aviso_armar_pronto();
  CHECK(cel.n == 1 && cel.q[0].n == 7 && cel.q[0].nE == 3);
  CHECK(cqregra_registrar(&gDiskCq, "trilha:seguinte", CQ_FAM_TRILHA, "Trilha", 1, 1, 10, 110) == 1);
  conquistas_aviso_armar_pronto();
  conquistas_aviso_armar_pronto();
  CHECK(cel.n == 2 && cel.q[1].n == 1 && cqregra_pendentes(&gDiskCq) == 8);
  conquistas_atualizar(0.0f, 12000u);
  for (int i = 1; i <= 32; i++) conquistas_atualizar(.01f, 12000u + (Uint32)(i * 10));
  CHECK(cqregra_pendentes(&gDiskCq) == 1 && gDiskCq.e[7].avisado == 0);
  conquistas_aviso_fechar();
  conquistas_aviso_armar_pronto();
  CHECK(cel.n == 1 && !strcmp(cel.q[0].chave, "trilha:seguinte"));
  conquistas_aviso_fechar();

  // A Caca chegou antes do apice da primeira, com a segunda aguardando.
  // Somente a chave realmente mostrada pela Caca pode ser deduplicada.
  memset(&gDiskCq, 0, sizeof gDiskCq);
  gDiskGravacoes = 0;
  CHECK(cqregra_registrar(&gDiskCq, "trilha:ativa", CQ_FAM_TRILHA, "Ativa", 1, 1, 4, 1) == 1);
  conquistas_aviso_armar_pronto();
  conquistas_atualizar(0, 12000u);
  CHECK(cqregra_registrar(&gDiskCq, "trilha:fila", CQ_FAM_TRILHA, "Fila", 1, 1, 4, 2) == 1);
  conquistas_aviso_armar_pronto();
  CHECK(cel.at.ativa && !cel.at.apiceAtingido && cel.n == 1 && !gDiskGravacoes);
  CHECK(cqregra_registrar(&gDiskCq, "trilha:caca", CQ_FAM_TRILHA, "Caca", 1, 1, 4, 3) == 1);
  CHECK(cqregra_registrar(&gDiskCq, "trilha:outra", CQ_FAM_TRILHA, "Outra", 1, 1, 4, 4) == 1);
  gCacaChave = "trilha:fora";
  gCacaIdade = 50;
  conquistas_aviso_armar_pronto();
  CHECK(!gDiskGravacoes && cqregra_pendentes(&gDiskCq) == 4 && cel.n == 1);
  gCacaChave = "trilha:fila";
  conquistas_aviso_armar_pronto();
  gCacaChave = "trilha:ativa";
  conquistas_aviso_armar_pronto();
  CHECK(!gDiskGravacoes && cqregra_pendentes(&gDiskCq) == 4 && cel.n == 1);
  gCacaChave = "trilha:caca";
  conquistas_aviso_armar_pronto();
  CHECK(gDiskGravacoes == 1 && gDiskCq.e[2].avisado == 1);
  CHECK(!gDiskCq.e[0].avisado && !gDiskCq.e[1].avisado && !gDiskCq.e[3].avisado);
  CHECK(cel.n == 1 && !cel.at.apiceAtingido);
  gCacaIdade = 1600;
  conquistas_aviso_armar_pronto();
  CHECK(cel.n == 2 && !strcmp(cel.q[1].chave, "trilha:outra"));
  gCacaChave = NULL;
  CHECK(cqregra_registrar(&gDiskCq, "trilha:fila", CQ_FAM_TRILHA, "Fila", 2, 2, 4, 5) == 2);
  conquistas_aviso_armar_pronto();
  CHECK(cel.n == 2 && cel.q[0].e[0].nivel == 2);
  CHECK(gDiskGravacoes == 1 && !gDiskCq.e[1].avisado);
  for (int i = 1; i <= 32; i++) conquistas_atualizar(.01f, 12000u + i * 10);
  CHECK(gDiskGravacoes == 2 && gDiskCq.e[0].avisado == 1 && !gDiskCq.e[1].avisado);
  CHECK(!avKey(SDLK_ESCAPE));
  for (int i = 1; i <= 51; i++) conquistas_atualizar(.01f, 12320u + i * 10);
  CHECK(gDiskGravacoes == 3 && gDiskCq.e[1].avisado == 2 && !gDiskCq.e[3].avisado);
  conquistas_aviso_fechar();

  // Perfil/Home recupera apenas o disco do perfil atual. Simula uma saida
  // antes do apice e a marca silenciosa da importacao de filmodados.
  CHECK(cqregra_registrar(&gDiskCq, "dir:123", CQ_FAM_DIRETOR, "Importada", 4, 4, 4, 6) == 4);
  gDiskCq.e[4].avisado = 4;
  int atualizacoes = gCqdAtualizacoes;
  conquistas_aviso_recuperar();
  conquistas_aviso_recuperar();
  CHECK(cel.n == 1 && cel.q[0].semVideo && !strcmp(cel.q[0].chave, "trilha:outra"));
  conquistas_atualizar(0, 13000u);
  conquistas_atualizar(.05f, 13050u);
  conquistas_aviso_fechar();
  CHECK(!gDiskCq.e[3].avisado && gDiskGravacoes == 3);
  conquistas_aviso_recuperar();
  conquistas_atualizar(0, 13100u);
  conquistas_aviso_recuperar();
  CHECK(cel.at.ativa && !cel.n);
  for (int i = 1; i <= 32; i++) conquistas_atualizar(.01f, 13100u + i * 10);
  CHECK(gDiskGravacoes == 4 && gDiskCq.e[3].avisado == 1 && !cqregra_pendentes(&gDiskCq));
  conquistas_aviso_fechar();
  conquistas_aviso_recuperar();
  CHECK(!conquistas_aviso_aberto() && gCqdAtualizacoes == atualizacoes);

  // O retarget de um agregado confirma a evolucao e os demais membros
  // (inclusive os ocultos) juntos, e so no apice da Platina.
  memset(&gDiskCq, 0, sizeof gDiskCq);
  for (int i = 0; i < 6; i++) {
    char chave[32];
    snprintf(chave, sizeof chave, "dir:%d", 11 + i);
    CHECK(cqregra_registrar(&gDiskCq, chave, CQ_FAM_DIRETOR, "Diretor", 3, 8, 10, 100 + i) == 3);
  }
  conquistas_aviso_armar_pronto();
  CHECK(cqregra_registrar(&gDiskCq, "dir:16", CQ_FAM_DIRETOR, NULL, 4, 10, 10, 110) == 4);
  conquistas_aviso_armar_pronto();
  CHECK(cel.n == 1 && cel.q[0].n == 6 && cel.q[0].nivel == CEL_ALTO);
  conquistas_atualizar(0, 14000u);
  CHECK(cqregra_registrar(&gDiskCq, "dir:11", CQ_FAM_DIRETOR, NULL, 5, 10, 10, 120) == 5);
  conquistas_aviso_armar_pronto();
  CHECK(!cel.n && cel.at.retarget && cel.at.it.n == 6 && cel.at.it.nDemais == 3);
  for (int i = 1; i < 100; i++) conquistas_atualizar(.01f, 14000u + i * 10);
  CHECK(cqregra_pendentes(&gDiskCq) == 6 && gDiskGravacoes == 4);
  conquistas_atualizar(.01f, 15000u);
  CHECK(!cqregra_pendentes(&gDiskCq) && gDiskGravacoes == 5);
  CHECK(gDiskCq.e[0].avisado == 5 && gDiskCq.e[5].avisado == 4);
  conquistas_aviso_fechar();

  // Uma coleta da origem: tres niveis, um grupo por nivel. A mais
  // rara representa o grupo, e no empate a mais recente.
  memset(&gDiskCq, 0, sizeof gDiskCq);
  CHECK(cqregra_registrar(&gDiskCq, "trilha:comum", CQ_FAM_TRILHA, "Comum", 2, 2, 4, 110) == 2);
  CHECK(cqregra_registrar(&gDiskCq, "dir:antiga", CQ_FAM_DIRETOR, "Antiga", 4, 4, 4, 123) == 4);
  CHECK(cqregra_registrar(&gDiskCq, "dir:rara", CQ_FAM_DIRETOR, "Rara", 4, 4, 4, 128) == 4);
  CHECK(cqregra_registrar(&gDiskCq, "dir:recente", CQ_FAM_DIRETOR, "Recente", 4, 4, 4, 130) == 4);
  CHECK(cqregra_registrar(&gDiskCq, "trilha:p", CQ_FAM_TRILHA, "Platina", 5, 4, 4, 100) == 5);
  gDiskGravacoes = 0;
  conquistas_aviso_armar_pronto();
  conquistas_aviso_armar_pronto();
  CHECK(cel.n == 3 && !cel.at.ativa && !gDiskGravacoes);
  CHECK(cel.q[0].nivel == CEL_PLATINA && cel.q[1].nivel == CEL_ALTO && cel.q[2].nivel == CEL_COMUM);
  CHECK(cel.q[1].n == 3 && cel.q[1].faixa == CEL_FX_RARA);
  CHECK(!strcmp(cel.q[1].chave, "dir:rara") && !strcmp(cel.q[1].e[0].chave, "dir:rara"));
  CHECK(!strncmp(cel.q[1].sub, "Rara", 4));
  // Fila e animação escondidas: nao andam, nao tocam, nao recebem OK.
  gSomPlatinaChamadas = 0;
  gFadePlatina = -1;
  conquistas_aviso_suspender(1);
  for (int i = 0; i < 120; i++) conquistas_atualizar(.01f, 16000u + i * 10);
  CHECK(!cel.at.ativa && cel.n == 3 && !gDiskGravacoes && !gSomPlatinaChamadas);
  conquistas_aviso_suspender(0);
  conquistas_atualizar(0, 17200u);
  for (int i = 1; i <= 95; i++) conquistas_atualizar(.01f, 17200u + i * 10);
  CHECK(fabsf(gUltDuckDb + 7) < .001f);
  conquistas_aviso_suspender(1);
  CHECK(!gUltDuckDb && !avKey(SDLK_DELETE) && !avKey(SDLK_SPACE));
  for (int i = 1; i <= 120; i++) conquistas_atualizar(.01f, 18150u + i * 10);
  CHECK(cel.at.ms == 950 && !cel.at.skip && !gSomPlatinaChamadas && !gDiskGravacoes);
  conquistas_aviso_suspender(0);
  gTravaCq = -1;
  for (int i = 1; i <= 5; i++) conquistas_atualizar(.01f, 19350u + i * 10);
  CHECK(!gDiskGravacoes && !celApiceGravado && gSomPlatinaChamadas == 1);
  gTravaCq = 1;
  conquistas_atualizar(.01f, 19410u);
  CHECK(gDiskGravacoes == 1 && gDiskCq.e[4].avisado == 5 && cqregra_pendentes(&gDiskCq) == 4);
  CHECK(gUltDuckDb == -12 && gSomPlatinaChamadas == 1);
  conquistas_aviso_suspender(1);
  CHECK(!gUltDuckDb && !gFadePlatina && cel.at.somCortado);
  conquistas_aviso_suspender(0);
  conquistas_atualizar(.01f, 19420u);
  CHECK(!gUltDuckDb && gSomPlatinaChamadas == 1 && cel.at.ms == 1020);
  // Uma nova visita, ate ao mesmo perfil, invalida tambem a fila anterior.
  gSessaoCq++;
  CHECK(!conquistas_aviso_aberto() && !avKey(SDLK_DELETE));
  conquistas_atualizar(.01f, 19430u);
  CHECK(!cel.at.ativa && !cel.n && gDiskGravacoes == 1);
  conquistas_aviso_recuperar();
  conquistas_atualizar(.0f, 19440u);
  CHECK(cel.at.nivel == CEL_ALTO && cel.at.semVideo && cel.n == 1);
  gPerfilAtivo++;
  for (int i = 1; i <= 70; i++) conquistas_atualizar(.01f, 19440u + i * 10);
  CHECK(!cel.at.ativa && !cel.n && gDiskGravacoes == 1 && cqregra_pendentes(&gDiskCq) == 4);
  gPerfilAtivo--;

  // O OK fisico da Platina continua retido ate seu KEYUP apesar de
  // repeticoes sem repeat, troca da superficie e fim do aviso.
  memset(&gDiskCq, 0, sizeof gDiskCq);
  CHECK(cqregra_registrar(&gDiskCq, "trilha:p", CQ_FAM_TRILHA, "Platina", 5, 4, 4, 1) == 5);
  SDL_Event press = {.type = SDL_WINDOWEVENT};
  press.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  CHECK(!conquistas_aviso_ok_retido(&press));
  conquistas_aviso_armar_pronto();
  conquistas_atualizar(0, 20400u);
  press.type = SDL_KEYDOWN;
  press.key.repeat = 0;
  press.key.keysym.sym = SDLK_RETURN;
  press.key.keysym.scancode = SDL_SCANCODE_RETURN;
  CHECK(!conquistas_aviso_ok_retido(&press) && conquistas_aviso_evento(&press));
  CHECK(conquistas_aviso_ok_retido(&press) && cel.at.skip && !cel.at.saindo);
  CHECK(conquistas_aviso_evento(&press) && !cel.at.saindo);
  press.key.keysym.scancode = SDL_SCANCODE_KP_ENTER;
  CHECK(!conquistas_aviso_ok_retido(&press) && !conquistas_aviso_evento(&press));
  CHECK(cel.at.saindo);
  conquistas_aviso_fechar();
  press.key.keysym.scancode = SDL_SCANCODE_RETURN;
  CHECK(conquistas_aviso_ok_retido(&press));
  press.type = SDL_KEYUP;
  CHECK(conquistas_aviso_ok_retido(&press));
  press.type = SDL_KEYDOWN;
  CHECK(!conquistas_aviso_ok_retido(&press));
  conquistas_aviso_recuperar();
  conquistas_atualizar(0, 20500u);
  CHECK(avKey(SDLK_DELETE) == 1 && cel.at.skip);
  CHECK(avKey(SDLK_DELETE) == 0 && cel.at.saindo);
  conquistas_aviso_fechar();
  conquistas_aviso_recuperar();
  conquistas_atualizar(0, 20600u);
  CHECK(conquistas_aviso_evento(&press));
  SDL_Event perdeu = {.type = SDL_WINDOWEVENT};
  perdeu.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
  CHECK(!conquistas_aviso_ok_retido(&perdeu) && !conquistas_aviso_ok_retido(&press));
  conquistas_aviso_fechar();

  // A saida real com o aviso escondido nao o traz de volta no
  // destino. As outras vagas ficam intactas, agora sem video.
  CHECK(cqregra_registrar(&gDiskCq, "trilha:aguarda", CQ_FAM_TRILHA, "Aguarda", 2, 2, 4, 2) == 2);
  conquistas_aviso_armar_pronto();
  conquistas_atualizar(0, 21000u);
  CHECK(cel.at.nivel == CEL_PLATINA && cel.n == 1 && !cel.q[0].semVideo);
  conquistas_aviso_suspender(1);
  conquistas_aviso_player_saiu();
  CHECK(!cel.at.ativa && cel.n == 1 && cel.q[0].semVideo && cqregra_pendentes(&gDiskCq) == 2);
  conquistas_aviso_suspender(0);
  conquistas_atualizar(0, 21100u);
  CHECK(cel.at.nivel == CEL_COMUM && cel.at.semVideo && !cel.n);
  conquistas_aviso_fechar();

  // Fila cheia (6 vagas + 7o item): funde sem perder Platina
  CelEstado fq; memset(&fq, 0, sizeof fq);
  for (int i = 0; i < 6; i++) {
    CelItem it; memset(&it, 0, sizeof it);
    snprintf(it.chave, sizeof it.chave, "k%d", i);
    it.nivel = (i == 5) ? CEL_PLATINA : CEL_COMUM;
    it.n = 1; it.nE = 1;
    cel_armar(&fq, &it, 0, 0, 1u);
  }
  CHECK(fq.n == 6);
  {
    CelItem extra; memset(&extra, 0, sizeof extra);
    snprintf(extra.chave, sizeof extra.chave, "k6");
    extra.nivel = CEL_COMUM; extra.n = 1; extra.nE = 1;
    cel_armar(&fq, &extra, 0, 0, 1u);
  }
  CHECK(fq.n == 6);
  CHECK(fq.q[cel_fila_proximo(&fq)].nivel == CEL_PLATINA);

  puts("[PASS] Testes #4 e #8 (Cristais + Jornada + Celebracao Platina + apice + duck)");
  return 0;
}

// ===================================================================== PARTE 4
// Teste #5: S-05 normal OK@143 ms (1x) vs Back@150 ms pre-M (0x) + S-33 sem rede
#elif F07_INTEG_PARTE == 4
#include "../src/travaui.c"
#include "../src/dados.h"

const char *i18n(const char *s) { return s ? s : ""; }
static int stubPinEsperado = 2222, stubSemRede = 0;
static CatItem stubItens[1];

SDL_mutex *SDL_CreateMutex(void) { return (SDL_mutex *)(uintptr_t)1; }
int SDL_LockMutex(SDL_mutex *m) { (void)m; return 0; }
int SDL_UnlockMutex(SDL_mutex *m) { (void)m; return 0; }
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction fn, const char *n, void *d) {
  (void)n; if (fn) fn(d); return (SDL_Thread *)(uintptr_t)1;
}
void SDL_DetachThread(SDL_Thread *t) { (void)t; }
int perfil_infantil_ativo(void) { return 0; }
int perfis_verificar_pin(int p, const char *v) {
  (void)p;
  if (stubSemRede) return -1;
  return v && atoi(v) == stubPinEsperado;
}
int detail_aberto(void) { return 0; }
int detail_indice(void) { return 0; }
unsigned detail_ciclo(void) { return 1u; }
int detail_ep_foco(int *t, int *e) { if (t) *t = 1; if (e) *e = 1; return 0; }
void detail_pedir_reproduzir(void) {}
int player_aberto(void) { return 0; }
const CatItem *cat_item(int i) { return i == 0 ? &stubItens[0] : NULL; }
int cat_indice_por_imdb(const char *id) { (void)id; return 0; }
int cat_n_episodios(int i) { (void)i; return 0; }
const CatEp *cat_episodio(int i, int e) { (void)i; (void)e; return NULL; }
int vistoep_estado(const char *id, int t, int e) { (void)id; (void)t; (void)e; return -1; }
int vistoep_ate_aqui(const char *id, int t, int e, VistoPar *o, int m) {
  (void)id; (void)t; (void)e; (void)o; (void)m; return 0;
}
void travarede_atualizar_ja(void) {}
void travarede_posicao_local(const char *s) { (void)s; }
void ilha_avisar(const char *c, int t, const char *i, const char *x, unsigned m, int k) {
  (void)c; (void)t; (void)i; (void)x; (void)m; (void)k;
}
const char *ilha_forte(char *d, size_t n, const char *s) { snprintf(d, n, "%s", s ? s : ""); return d; }
float gfx_tex_aspect_atual;
void gfx_cor(GfxRect r, float ra, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r;(void)n;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float px, float py, float ra, float cr, float cg, float cb, float ca) { (void)r;(void)t;(void)m;(void)f;(void)px;(void)py;(void)ra;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_anel(GfxRect r, float ra, float esp, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)esp;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_anel_fora(GfxRect r, float ra, float fo, float esp, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)fo;(void)esp;(void)cr;(void)cg;(void)cb;(void)ca; }
void gfx_luz_canto(GfxRect r, float ra, float cx, float cy, float al, float cr, float cg, float cb, float ca) { (void)r;(void)ra;(void)cx;(void)cy;(void)al;(void)cr;(void)cg;(void)cb;(void)ca; }
GLuint gfx_desfocado(GLuint s, const char *c) { (void)s;(void)c; return 0; }
void gfx_recorte(float x, float y, float w, float h) { (void)x;(void)y;(void)w;(void)h; }
void gfx_sem_recorte(void) {}
float gfx_escala(void) { return 1.0f; }
float gfx_escala_ui(void) { return 1.0f; }
float gfx_escala_txt(void) { return 1.0f; }
float gfx_escala_tela_txt(void) { return 1.0f; }
void gfx_escala_sair(float ant) { (void)ant; }
void ajustes_acento(float *r, float *g, float *b) { *r = 0.2f; *g = 0.6f; *b = 1.0f; }
int ajustes_animacoes_reduzidas(void) { return 0; }
int ajustes_vidro(void) { return 1; }
GLuint tex_obter_larg(const char *c, float w) { (void)c;(void)w; return 0; }
float tex_aspecto(const char *c) { (void)c; return 1.77f; }
void rec_avatar_estilo(GfxRect a, const char *u, const char *n, const char *id, float al, int es) { (void)a;(void)u;(void)n;(void)id;(void)al;(void)es; }
int txt_largura(TxtEstilo es, const char *s) { (void)es; return s ? (int)strlen(s) * 10 : 0; }
TxtLinha txt_linha(TxtEstilo es, const char *s, int r, int g, int b, int a) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = 80, .h = 22 }; }
TxtLinha txt_linha_corta(TxtEstilo es, const char *s, int r, int g, int b, int a, float max) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)a; return (TxtLinha){ .w = (int)max, .h = 22 }; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l;(void)x;(void)y;(void)a; }
float txt_bloco_corta(TxtEstilo es, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int ml) { (void)es;(void)s;(void)r;(void)g;(void)b;(void)x;(void)y;(void)w;(void)ld;(void)a;(void)ml; return 28.0f; }
void plrui_material(GfxRect r, float ra, int m, float a) { (void)r;(void)ra;(void)m;(void)a; }
void plrui_linha_foco(GfxRect r, float ra, float a) { (void)r;(void)ra;(void)a; }
float plrui_botao(float x, float y, const char *ro, const char *ic, float fo, float a) { (void)x;(void)y;(void)ro;(void)ic;(void)fo;(void)a; return 160.0f; }
void plrui_anel_solto(float cx, float cy, float d, Uint32 ag, float a) { (void)cx;(void)cy;(void)d;(void)ag;(void)a; }
int plrui_tinta(void) { return 0; }
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn fo, PonteiroFn at, int a, int b) { (void)x;(void)y;(void)w;(void)h;(void)fo;(void)at;(void)a;(void)b; }
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn fo, PonteiroFn at, int a, int b) { (void)x;(void)y;(void)w;(void)h;(void)y0;(void)y1;(void)fo;(void)at;(void)a;(void)b; }

static void key(SDL_Keycode sym) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = sym;
  travaui_evento(&ev);
}

int main(void) {
  TravaPerfil tp[3] = {0};
  int p2[2] = { 1, 2 };
  char dir[512];
  const char *base = getenv("TMPDIR") ? getenv("TMPDIR") : "/tmp";
  snprintf(dir, sizeof dir, "%s/nv-f07-int-trava-XXXXXX", base);
  CHECK(mkdtemp(dir) != NULL);
  setenv("NUVIO_DADOS", dir, 1);
  dados_iniciar(dir);
  memset(stubItens, 0, sizeof stubItens);
  snprintf(stubItens[0].imdb, sizeof stubItens[0].imdb, "tt9999001");
  snprintf(stubItens[0].titulo, sizeof stubItens[0].titulo, "Serie Teste");
  snprintf(stubItens[0].tipo, sizeof stubItens[0].tipo, "series");
  trava_esquecer();
  trava_definir_conta("f07-int");
  for (int i = 0; i < 3; i++) { tp[i].indice = i + 1; snprintf(tp[i].nome, sizeof tp[i].nome, "P%d", i + 1); }
  trava_definir_perfis(tp, 3, 1);
  CHECK(trava_criar("tt9999001", "Serie Teste", "", TRAVA_SEPARADOS, 0, p2, 2) >= 0);
  trava_passo("tt9999001", 1, 1, 1, 0);
  trava_passo("tt9999001", 2, 1, 1, 0);

  // S-05 normal: OK@143 ms (pre-M 160 ms) -> enfileira e executa 1x ao cruzar M+1
  CHECK(travaui_abrir_espera_ep(0, 1, 3) && travaui_aberta());
  travaui_atualizar(0.080f, 80u);
  travaui_atualizar(0.063f, 143u); // t = 143 ms (< M=160)
  CHECK(!esp.mFeito);
  key(SDLK_RETURN);
  CHECK(esp.temFila && esp.fila == SDLK_RETURN);
  travaui_atualizar(0.025f, 168u); // cruza M=160 ms
  CHECK(esp.mFeito && esp.temFila);
  travaui_atualizar(0.016f, 184u); // M+1: fila executa exatamente 1x
  CHECK(!esp.temFila);

  // S-05 normal: OK@143 ms + Back@150 ms pre-M -> cancela fila, fecha sem enviar!
  CHECK(travaui_abrir_espera_ep(0, 1, 4) && travaui_aberta());
  travaui_atualizar(0.080f, 300u);
  travaui_atualizar(0.063f, 363u); // t = 143 ms
  key(SDLK_RETURN);
  CHECK(esp.temFila);
  travaui_atualizar(0.007f, 370u); // t = 150 ms (< M=160)
  key(SDLK_ESCAPE);
  CHECK(!esp.temFila && esp.fechando);
  travaui_atualizar(0.200f, 570u);
  travaui_atualizar(0.200f, 770u);
  CHECK(!travaui_aberta());
  // Como Back cancelou pre-M, T1E4 continua bloqueado (0 envios)
  CHECK(travaui_abrir_espera_ep(0, 1, 4) && travaui_aberta());

  // S-33 PIN sem rede: nunca libera reproducao
  stubSemRede = 1;
  CHECK(perfis_verificar_pin(1, "2222") < 0);
  puts("[PASS] Teste #5 (S-05 OK@143 ms vs Back@150 ms pre-M + S-33 sem rede)");
  return 0;
}

// ===================================================================== PARTE 5
// Teste #6: Companion S-18 expirado -> renovar -> confirmacao atrasada ignorada
#elif F07_INTEG_PARTE == 5
#include "companion.h"

int main(void) {
  CompMotor m;
  comp_motor_iniciar(&m, 1u);
  // Sessao de pareamento #1: codigo OLD111 expira em t=10000 ms
  m.parReqId = 1u;
  m.par.estado = COMP_PAR_PRONTO;
  snprintf(m.par.codigo, sizeof m.par.codigo, "OLD111");
  m.parExpiraMs = 10000u;

  // Vence em t=11000 ms (S-18 expirado)
  comp_motor_tick_pareamento(&m, 11000u);
  CHECK(m.par.estado == COMP_PAR_EXPIRADO);
  // Confirmacao atrasada enquanto expirado -> ignorada (nao promove S-38!)
  CHECK(comp_motor_receber_ws(&m,
      "{\"t\":\"parear_pendente\",\"celId\":\"celOld\",\"nome\":\"OldPhone\",\"codigo\":\"OLD111\",\"parReqId\":1}",
      95) == 0);
  CHECK(m.par.estado == COMP_PAR_EXPIRADO && m.confN == 0);

  // Usuario renova -> COMP_PAR_CRIANDO, parReqId = 2
  memset(&m.par, 0, sizeof m.par);
  m.par.estado = COMP_PAR_CRIANDO;
  m.parReqId = 2u;
  // Confirmacao atrasada durante renovacao (CRIANDO) -> ignorada!
  CHECK(comp_motor_receber_ws(&m,
      "{\"t\":\"parear_pendente\",\"celId\":\"celOld\",\"nome\":\"OldPhone\",\"escopo\":\"perfil\"}",
      81) == 0);
  CHECK(m.par.estado == COMP_PAR_CRIANDO && m.confN == 0);

  // Novo codigo NEW222 chega -> COMP_PAR_PRONTO
  m.par.estado = COMP_PAR_PRONTO;
  snprintf(m.par.codigo, sizeof m.par.codigo, "NEW222");
  m.parExpiraMs = 311000u;

  // Confirmacao atrasada com codigo antigo OLD111 -> ignorada!
  CHECK(comp_motor_receber_ws(&m,
      "{\"t\":\"parear_pendente\",\"celId\":\"celOld\",\"nome\":\"OldPhone\",\"codigo\":\"OLD111\"}",
      82) == 0);
  CHECK(m.par.estado == COMP_PAR_PRONTO && m.confN == 0);

  // Confirmacao atrasada com parReqId antigo 1 -> ignorada!
  CHECK(comp_motor_receber_ws(&m,
      "{\"t\":\"parear_pendente\",\"celId\":\"celOld\",\"nome\":\"OldPhone\",\"parReqId\":1}",
      77) == 0);
  CHECK(m.par.estado == COMP_PAR_PRONTO && m.confN == 0);

  // Confirmacao valida do codigo NEW222 / parReqId 2 -> aceita e abre S-38!
  CHECK(comp_motor_receber_ws(&m,
      "{\"t\":\"parear_pendente\",\"celId\":\"celNew\",\"nome\":\"NewPhone\",\"codigo\":\"NEW222\",\"parReqId\":2}",
      95) == 1);
  CHECK(m.par.estado == COMP_PAR_PENDENTE && m.confN == 1);
  CHECK(!strcmp(m.par.celId, "celNew") && m.confs[0].parReqId == 2u);

  puts("[PASS] Teste #6 (S-18 vencido -> renovar -> confirmacao atrasada ignorada)");
  return 0;
}

// ===================================================================== PARTE 6
// Teste #7: G-03 PIN errado/sem rede; G-12 foco inicial Manter; G-02 vs G-05 Back
#elif F07_INTEG_PARTE == 6
#include "../src/perfilsel.c"
#include "../src/perfis8.c"

static ContaPerfil gPs[8] = {
  { .indice = 1, .nome = "Henrique" },
  { .indice = 2, .nome = "Clara", .temPin = 1 },
  { .indice = 3, .nome = "P3" }, { .indice = 4, .nome = "P4" },
  { .indice = 5, .nome = "P5" }, { .indice = 6, .nome = "P6" },
  { .indice = 7, .nome = "P7" }, { .indice = 8, .nome = "P8" }
};
static int gTotal = 2, gAtivo = 1, gPinConfirmado = 1, gLogado = 1, gPinRet = 0;
static int gArranquePronto, gArranqueManter, gRegistrosParede;
static SyncEstado gSyncSt = SYNC_RODANDO;

const ContaPerfil *perfis_item(int i) { return i >= 0 && i < gTotal ? &gPs[i] : NULL; }
int perfis_n(void) { return gTotal; }
int perfis_pin_snapshot_confirmado(void) { return gPinConfirmado; }
uint64_t perfis_identidade_geracao(void) { return 1u; }
int perfis_identidade_atual(uint64_t g) { return g == 1u; }
uint64_t perfis_sessao_geracao(void) { return 1u; }
int perfis_sessao_atual(uint64_t g) { return g == 1u; }
int perfis_arranque_automatico_pronto(void) { return gArranquePronto; }
void perfis_arranque_automatico_manter(void) { gArranqueManter++; }
void psparede_registrar(void) { gRegistrosParede++; }
int perfis_indice_livre(void) { return gTotal < CONTA_PERFIL_MAX ? gTotal + 1 : 0; }
int sessao_logada(void) { return gLogado; }
SyncEstado sync_estado(void) { return gSyncSt; }
void perfisedit_abrir(int add) { (void)add; }
int perfisedit_aberto(void) { return 0; }
void perfisedit_fechar(void) {}
void psestilos_iniciar(void) {}
void p8_veu_desenhar(const P8 *c, int r, float a) { (void)c; (void)r; (void)a; }
const ContaPerfil *perfis_item_ativo(void) { for (int i = 0; i < gTotal; i++) if (gPs[i].indice == gAtivo) return &gPs[i]; return NULL; }
void perfisedit_atualizar(float dt, Uint32 ag) { (void)dt; (void)ag; }
int perfisedit_veu(void) { return PERFISEDIT_VEU_GERENCIAR; }
void gfx_modal_blur_invalidar(void) {}
PerfilAcao perfis_acao(int i) {
  if (i < 0 || i >= gTotal) return PERFIL_ACAO_NADA;
  if (gPs[i].temPin) return PERFIL_ACAO_PIN;
  return gPinConfirmado ? PERFIL_ACAO_ENTRAR : PERFIL_ACAO_BLOQUEADA;
}
int perfis_acesso_protegido(const ContaPerfil *p) { return !p || !gPinConfirmado || p->temPin; }
// Nesta conta de teste não há limite de tempo nem perfil gravado removido.
void perfis_sem_escolha_manter(void) {}
int perfis_sem_escolha(void) {
  if (!gTotal) return gPinConfirmado;
  return gTotal == 1 && !perfis_acesso_protegido(&gPs[0]);
}
int perfis_entrada_autorizada(int i, int pinOk) {
  return i >= 0 && i < gTotal && (pinOk || perfis_acao(i) == PERFIL_ACAO_ENTRAR);
}
void perfis_definir_ativo(int i) { gAtivo = i; }
int perfis_verificar_pin(int i, const char *p) { (void)i; (void)p; return gPinRet; }
int perfis_indice_sugerido(void) { return 0; }
void gif_parar(void) {}
int ajustes_animacoes_reduzidas(void) { return 0; }
int ajustes_ps_fundo(void) { return 0; }
int ajustes_ps_continuar(void) { return 0; }
int ajustes_ps_tamanho(void) { return 1; }
GLuint tex_obter_larg_qualquer(const char *c, float l) { (void)c; (void)l; return 0; }
void tex_cache_marcar_larg(int g, const char *u, float l, int e, int em) { (void)g;(void)u;(void)l;(void)e;(void)em; }
void cachearte_limpar_referencias_grupo(int g) { (void)g; }
unsigned cat_revisao(void) { return 0u; }
int cat_n(void) { return 0; }
const CatItem *cat_item(int i) { (void)i; return NULL; }
void perfilcont_registrar(void) {}
int perfilcont_de(const ContaPerfil *p, PerfilCont *s) { (void)p; (void)s; return 0; }
void psestilos_atualizar(float dt, const PSCena *c, int m) { (void)dt; (void)c; (void)m; }
const char *i18n(const char *s) { return s ? s : ""; }

static void key(SDL_Keycode sym) {
  SDL_Event ev; memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = sym;
  perfilsel_evento(&ev);
}

int main(void) {
  // 1. G-03: PIN errado e sem rede nao autorizam entrada
  foco = 1; pinDe = -1; preparando = verificando = concluido = 0;
  perfilAtivar(1, 2);
  CHECK(pinDe == 1 && !concluido);
  gPinRet = 0; // PIN errado
  eventoPin(SDLK_1); eventoPin(SDLK_2); eventoPin(SDLK_3); eventoPin(SDLK_4);
  for (int i = 0; i < 2000 && !atomic_load(&resultadoPin); i++) usleep(1000);
  CHECK(atomic_load(&resultadoPin) < 0 && !concluido);
  perfilsel_atualizar(0.016f, 200u);     // colhe erro do PIN errado e limpa verificando
  CHECK(pinDe == 1 && !concluido);
  // Sem rede (retorno -1)
  gPinRet = -1;
  eventoPin(SDLK_9); eventoPin(SDLK_9); eventoPin(SDLK_9); eventoPin(SDLK_9);
  for (int i = 0; i < 2000 && !atomic_load(&resultadoPin); i++) usleep(1000);
  CHECK(atomic_load(&resultadoPin) < 0 && !concluido);
  perfilsel_atualizar(0.016f, 400u);     // colhe erro de rede
  eventoPin(SDLK_ESCAPE);
  CHECK(pinDe == -1);

  // 2. G-02 (com conta, carga >= 8000 ms): Back foca Login (nao sai), OK confirma saida!
  gTotal = 0; gLogado = 1; gSyncSt = SYNC_RODANDO;
  sair = 0; aguardandoLista = cargaDemorada = loginFocado = 0;
  perfilsel_atualizar(0.016f, 1000u);
  CHECK(!cargaDemorada);
  perfilsel_atualizar(0.016f, 1000u + PS_CARGA_SAIDA_MS);
  CHECK(cargaDemorada);
  key(SDLK_ESCAPE);
  CHECK(sair == 0 && loginFocado == 1);  // G-02: Back so foca Login
  key(SDLK_RETURN);
  CHECK(sair == -1);                     // OK confirma volta ao Login

  // 3. G-05 (semConta): Back sai direto ao Login sem exigir OK
  gTotal = 0; gLogado = 0; gSyncSt = SYNC_PARADO;
  sair = 0; aguardandoLista = cargaDemorada = loginFocado = 0;
  perfilsel_atualizar(0.016f, 20000u);
  key(SDLK_ESCAPE);
  CHECK(sair == -1);                     // G-05: Back direto

  // Só dispensar a escolha com a lista confirmada e um perfil sem PIN.
  gTotal = 1; gLogado = 1; gSyncSt = SYNC_PRONTO;
  sair = concluido = 0;
  gRegistrosParede = gPinConfirmado = 0;
  perfilsel_atualizar(0.016f, 20100u);
  CHECK(!concluido && !gRegistrosParede);
  gPinConfirmado = 1; gPs[0].temPin = 1;
  perfilsel_atualizar(0.016f, 20200u);
  CHECK(!concluido && gRegistrosParede == 1);
  gPs[0].temPin = 0;
  perfilsel_atualizar(0.016f, 20300u);
  CHECK(concluido && gRegistrosParede == 1);

  // Regressão Devin Review: o arranque automático confirmado também conclui
  // no ramo Perfis 8/8, atravessando pela transição p8_enter em vez de ficar
  // parado esperando um OK manual.
  gTotal = CONTA_PERFIL_MAX; gLogado = 1; gSyncSt = SYNC_PRONTO;
  pinDe = -1; preparando = verificando = concluido = 0;
  arranqueAutomatico = 1;
  gArranquePronto = 1; gArranqueManter = 0;
  p8Ativo = 0;
  memset(&p8Cena, 0, sizeof p8Cena);
  foco = 3;
  p8Cena.slot = 3;
  gAtivo = 1;
  perfilsel_atualizar(0.016f, 21000u);
  CHECK(p8Cena.entering && !concluido);
  for (Uint32 t = 21016u; !concluido && t < 26000u; t += 16u) perfilsel_atualizar(0.016f, t);
  CHECK(concluido == 1);
  CHECK(gArranqueManter == 1);
  CHECK(p8EntradaIdentidade != 0 && p8IdentidadeVista == p8EntradaIdentidade);
  CHECK(p8Cena.entering);
  CHECK(foco == 0 && p8Cena.slot == 0);
  arranqueAutomatico = 0;
  p8Ativo = 0;

  puts("[PASS] Teste #7 (G-03 PIN errado/sem rede + G-02 8s Back->Login+OK vs G-05 Back direto + arranque P8)");
  return 0;
}
#endif
