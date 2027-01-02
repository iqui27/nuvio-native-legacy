// Sem janela, rede ou TV: valida composição editorial e foco sobre dados reais
// de catálogo (fixtures), usando a implementação da Home e do catálogo.
#include <assert.h>
#include <string.h>
// Antes do home.c: os dois acessores viram os do teste (ver homeCom).
#define ajustes_posteres_deitados teste_posteres_deitados
static int testeDeitados;
static int teste_posteres_deitados(void) { return testeDeitados; }
#define ajustes_home_layout teste_home_layout
#define ajustes_hero_ligado teste_hero_ligado
#define ajustes_hero_cheio teste_hero_cheio
static int testeCheio = 1;
static int teste_hero_cheio(void) { return testeCheio; }
#define ajustes_espaco_titulos teste_espaco_titulos
#define ajustes_hero_genero teste_hero_genero
#define txt_desenhar teste_txt_desenhar
static int testeGenero = 1, nTxtDesenhado = 0, nBadge = 0, testeImdb = 0;
static int teste_hero_genero(void) { return testeGenero; }
// Os outros ajustes do destaque (Hero M6): ligados por padrao, como de fabrica.
#define ajustes_hero_ano teste_hero_ano
#define ajustes_hero_duracao teste_hero_duracao
#define ajustes_hero_notas teste_hero_notas
#define ajustes_hero_sinopse teste_hero_sinopse
static int testeAno = 1, testeDuracao = 1, testeNotas = 1, testeSinopse = 1;
static int teste_hero_ano(void) { return testeAno; }
static int teste_hero_duracao(void) { return testeDuracao; }
static int teste_hero_notas(void) { return testeNotas; }
static int teste_hero_sinopse(void) { return testeSinopse; }
#define ajustes_espaco_fileiras teste_espaco_fileiras
#define ajustes_ocultar_filmes_vistos teste_ocultar_vistos
#define ajustes_social teste_social
#define amigosfil_n_colunas teste_colunas_amigos
static int colunasAmigos = 1;
static int teste_colunas_amigos(void) { return colunasAmigos; }
static int testeSocial = 1;
static int teste_social(void) { return testeSocial; }
static int ocultarVistos;
static int teste_ocultar_vistos(void) { return ocultarVistos; }
static float espacoTit = 1.0f, espacoFil = 1.0f;
static float teste_espaco_titulos(void) { return espacoTit; }
static float teste_espaco_fileiras(void) { return espacoFil; }
// Fundo da Dinamica (#205): o modo e a cor fixa vem das variaveis abaixo.
#define ajustes_fundo_din teste_fundo_din
#define ajustes_fundo_din_cor teste_fundo_din_cor
static int testeFundoDin = 0;
static float testeFundoCor[3] = { 0.07f, 0.46f, 0.81f };
static int teste_fundo_din(void) { return testeFundoDin; }
static void teste_fundo_din_cor(float rgb[3]) { memcpy(rgb, testeFundoCor, sizeof(float) * 3); }
// FLUXO 01 · M6 (homem6.c, linkado de verdade): desligado por padrao, o
// fixture mede a composicao de sempre, a que o desktop, o telefone e a
// Dinamica seguem usando. testeM6 liga a familia de hero fixo nos blocos que
// provam o M6 (Moderna e Padrao na TV).
#define m6_ativo teste_m6_ativo
#define m6_padrao teste_m6_padrao
static int testeM6;
static int teste_m6_ativo(void);
static int teste_m6_padrao(void);
#define NV_TESTE_HOME 1
#include "../src/home.c"
void desc_sinopse_hero(const int *idx, int n) { (void)idx; (void)n; }
void desc_ocultar_vistos_atualizar(void) {}

void cachearte_marcar_grupo(int grupo, const char *url, int variante, int essencial, int emUso) {
  (void)grupo; (void)url; (void)variante; (void)essencial; (void)emUso;
}
void cachearte_limpar_referencias_grupo(int grupo) { (void)grupo; }
void cachearte_estatisticas_pedir(void) {}
void tex_cache_marcar_larg(int grupo, const char *url, float larg, int essencial, int emUso) {
  (void)grupo; (void)url; (void)larg; (void)essencial; (void)emUso;
}
int tex_falhou(const char *url) { (void)url; return 0; }
int tex_largura_fonte(const char *url) { (void)url; return 0; }
float tex_aspecto(const char *c) { (void)c; return 0.0f; }
Uint32 SDL_GetTicks(void) { return 0; }

// catalogo.c agora le o progresso de progresso.c, que fala com dados.c e
// perfis.c. Aqui nao ha disco nem conta: dublês vazios bastam.
#ifndef NV_TEST_DADOS_REAL
char *dados_ler(const char *nome) { (void)nome; return NULL; }
int   dados_gravar(const char *nome, const char *c) { (void)nome; (void)c; return 1; }
// NULL de proposito: fileiras.c sai cedo em carregar() e a lista nasce vazia,
// que e o estado de quem nunca abriu o app. O teste de layout nao tem opiniao
// sobre escolha local de fileiras.
char *dados_caminho(char *dst, unsigned tam, const char *nome) {
  (void)dst; (void)tam; (void)nome; return NULL;
}
int   dados_apagar(const char *nome) { (void)nome; return 1; }
void  dados_marcar_sujo(int leve) { (void)leve; }
#endif
void  sync_proteger_ajustes_locais(void) {}
int   perfis_ativo(void) { return 1; }
int   contalib_tem_conta(void) { return 0; }
int   trakt_ativo(void) { return 0; }
int   simkl_ativo(void) { return 0; }
const char *addons_base_por_id(const char *id) { (void)id; return ""; }
const char *addons_nome_por_id(const char *id) { (void)id; return ""; }
// fileiras.c declara estas como NV_PERFIL_OPCIONAL (weak_import); sem
// definicao, o ld do Mach-O falha no link do fixture. Zeradas, o teste fica
// no caminho "sem conta vinculada" que ja era o dele.
unsigned addons_versao(void) { return 0; }
int     addons_perfil_da_lista(void) { return 0; }
int     addons_travar_lista(unsigned v, int p) { (void)v; (void)p; return 0; }
void    addons_destravar_lista(void) {}

// LAYOUT E DESTAQUE DO TESTE. home.c le os dois por estes acessores; trocados
// aqui por variaveis, sem arrastar o disco e os idiomas de ajustes.c para o
// link. O padrao e o da TV que nunca mexeu: Moderna, destaque ligado.
static int testeLayout = HOME_LAYOUT_MODERNA, testeHero = 1;
int teste_home_layout(void) { return testeLayout; }
int teste_hero_ligado(void) { return testeHero; }
static int teste_m6_ativo(void) {
  return testeM6 && (testeLayout == HOME_LAYOUT_MODERNA || testeLayout == HOME_LAYOUT_PADRAO);
}
static int teste_m6_padrao(void) { return testeLayout == HOME_LAYOUT_PADRAO; }
void teste_txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; nTxtDesenhado++; }
// Escala de texto e componentes (gfx.c): a mesma conta, sem GL. testeTxt e o
// fator da camada; o padrao 1 deixa tudo como era.
static float testeTxt = 1.0f, testeAtiva = 1.0f;
float gfx_escala(void) { return testeAtiva; }
float gfx_escala_txt(void) { return testeTxt; }
float gfx_escala_tela_txt(void) { return (testeTxt != 1.0f && testeAtiva == testeTxt) ? testeTxt : 1.0f; }
float gfx_poster_k(void) { return testeAtiva != 1.0f ? 1.0f / testeTxt : 1.0f; }
float gfx_escala_txt_entrar(void) { float a = testeAtiva; testeAtiva = testeTxt; return a; }
void gfx_escala_sair(float a) { testeAtiva = a; }
// Duble do desenho do card editorial: sem GL, so o que o teste do genero conta.
float gfx_tex_aspect_atual;
void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
void gfx_sem_recorte(void) {}
void gfx_veu_base(GfxRect c, float r, float f, float a) { (void)c; (void)r; (void)f; (void)a; }
static int nSinopse;
static int nHolofote, stageTitleDraws, stageTextDraws;
static GfxRect stageTitleRect, stageGenreRect;
int logotitulo_desenhar(const CatItem *ci, const char *nome, TxtEstilo e,
                        float x, float y, float w, float h, float larg, float a) {
  (void)ci; (void)nome; (void)larg;
  if (e == TXT_TITULO3 && a > 0) {
    stageTitleDraws++;
    stageTitleRect = (GfxRect){x, y, w, h};
  }
  return 1;
}
static float stageBadgeWidth;
// Registro dos retangulos do gfx (so com testeGrava): o teste da dica do
// Farol no M6 prova que nada do cartao M6 cai na coluna 0.
static int testeGrava, nTesteRects;
static GfxRect testeRects[512];
static void testeRegistra(GfxRect r) { if (testeGrava && nTesteRects < 512) testeRects[nTesteRects++] = r; }
void gfx_rect(GfxRect r, GLuint t, GfxModo m, float f, float a, float b, float c, float d, float e, float g, float h) {
  if (m == GFX_HOLOFOTE || m == GFX_PALCO_CHAO) nHolofote++;
  testeRegistra(r);
  if (m == GFX_COR && d > 0.9f && e > 0.7f && g < 0.2f) stageBadgeWidth = r.w;
  (void)r; (void)t; (void)m; (void)f; (void)a; (void)b; (void)c; (void)d; (void)e; (void)g; (void)h; }
// O desenho do cartao M6 (homem6.c) sem GL: cada peca registra onde caiu.
float gfx_opacidade_grupo = 1.0f;
static float arteOpacidade = -1.0f;   // gfx_opacidade_grupo na ultima arte
void gfx_arte_cover(GfxRect r, GLuint t, float asp, float raio, int soTopo, float a) {
  (void)t; (void)asp; (void)raio; (void)soTopo; (void)a; testeRegistra(r);
  arteOpacidade = gfx_opacidade_grupo; }
void gfx_degrade(GfxRect r, float raio, int hor, int n, const float *pos, const unsigned *cor) {
  (void)raio; (void)hor; (void)n; (void)pos; (void)cor; testeRegistra(r); }
// Arte e veu juntos valem os dois desenhos separados, como em gfx.c.
void gfx_arte_cover_veu(GfxRect r, GLuint t, float asp, float raio, float a,
                        float y0, float h, int n, const float *pos, const unsigned *cor) {
  gfx_arte_cover(r, t, asp, raio, 0, a);
  gfx_degrade((GfxRect){ r.x, r.y + y0, r.w, h }, raio, 0, n, pos, cor); }
void gfx_sombra_caixa(GfxRect r, float raio, float dx, float dy, float blur, unsigned cor) {
  (void)raio; (void)dx; (void)dy; (void)blur; (void)cor; testeRegistra(r); }
void gfx_sombra_caixa_sob(GfxRect r, float raio, float dx, float dy, float blur, unsigned cor, float alfaCartao) {
  (void)alfaCartao; gfx_sombra_caixa(r, raio, dx, dy, blur, cor); }
void gfx_anel(GfxRect r, float raio, float esp, float cr, float cg, float cb, float ca) {
  (void)raio; (void)esp; (void)cr; (void)cg; (void)cb; (void)ca; testeRegistra(r); }
void gfx_logo(GfxRect r, GLuint t, float a) { (void)t; (void)a; testeRegistra(r); }
int gfx_brilho_gerar(GLuint t, float asp, float w, float h, float blur) {
  (void)t; (void)asp; (void)w; (void)h; (void)blur; return 1; }
void gfx_brilho_desenhar(int vaga, GfxRect r, float blur, float a) {
  (void)vaga; (void)blur; (void)a; testeRegistra(r); }
GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  (void)x; (void)y; (void)w; (void)h; return (GfxRecorteAnt){ 0 }; }
void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; }
// Trailer no cartao M6: o passo do trailer e o furo, sem video nem GL.
static int nFuro, nFuroReto, nFuroArredondado, nFundoPreto;
static GfxRect furoRect;
void gfx_furo(GfxRect r) { nFuroReto++; nFuro++; furoRect = r; }
void gfx_furo_raio(GfxRect r, float raio) { (void)raio; nFuroArredondado++; nFuro++; furoRect = r; }
int memlog_android_fraco(void) { return 0; }
int trailer_dono(void) { return TRAILER_DONO_HOME; }
int trailer_mostra_video(void) { return 1; }
GLuint tex_obter_larg(const char *c, float l) { (void)c; (void)l; return 1; }
#undef ponteiro_alvo   // home.c o troca por navigationTarget, que chama este
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  (void)x; (void)y; (void)w; (void)h; (void)focar; (void)ativar; (void)a; (void)b; }
int txt_largura(TxtEstilo e, const char *s) { (void)e; return s ? (int)strlen(s) * 16 : 0; }
float txt_tracking(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float a, float tr) {
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a; (void)tr; return s ? (float)strlen(s) * 16.0f : 0.0f; }
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lead, float a, int max) {
  (void)e; (void)s; (void)r; (void)g; (void)b; (void)x; (void)y; (void)w; (void)a; return lead * (float)max; }
void gfx_icone(GfxRect r, const char *nome, float cr, float cg, float cb, float ca) {
  (void)r; (void)nome; (void)cr; (void)cg; (void)cb; (void)ca; }
// O hero M6 usa vidro e superfície de botão. Este teste coleta a geometria
// sem iniciar a GPU. A cor do texto não interfere nessas medidas.
void gfx_vidro_folha(GfxRect r, float raio, float a) {
  gfx_rect(r, 0, GFX_COR, 0, 0, 0, raio, 1, 1, 1, a);
}
int botao_superficie(GfxRect r, float foco, float a) {
  gfx_rect(r, 0, GFX_COR, foco, 0, 0, 0.5f, 1, 1, 1, a);
  return 0;
}
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float a) {
  if (cr == 0.0f && cg == 0.0f && cb == 0.0f && a == 1.0f) nFundoPreto++;
  gfx_rect(r, 0, GFX_COR, 0, 0, 0, raio, cr, cg, cb, a);
}
GLuint tex_obter_logo_larg(const char *c, float l) { (void)c; (void)l; return 0; }
GLuint tex_obter_logo_larg_qualquer(const char *c, float l) { (void)c; (void)l; return 0; }
void tex_publicar_paleta(const char *c) { (void)c; }
const char *logotitulo_url(const CatItem *ci, float w) { (void)ci; (void)w; return NULL; }
int  tex_marca_escura(const char *c) { (void)c; return 0; }
// Altura medida por estilo (0 = a do duble): o bloco do M6 prova a margem
// segura com as caixas reais das fontes (Inter 34 e Atkinson 36 no cabecalho,
// 20 no caminho do aviso de fim).
static int testeTxtH[TXT_NFONTES];
// Caixa a mais quando a escala ativa nao e 1: o arredondamento da camada
// reduzida do texto (text.c, ESC_T), que mede o caminho do aviso com 26 px.
static int testeTxtDhCamada;
// Grade de rasterizacao do texto (text.c, ESC_T): 1 a 1080p, 1280/1920 a
// 720p, 2 no Retina. O canto da linha encaixa nela como em txt_desenhar_tom.
static float testeRaster = 1.0f, testeBaseMax;
static float testeEncaixa(float v) {
  return (float)((int)(v * testeRaster + (v < 0.0f ? -0.5f : 0.5f))) / testeRaster;
}
float txt_base_desenhada(TxtLinha l, float y) { return testeEncaixa(y) + (float)l.h; }
// Dica do Farol (issue 48) desenhada pela Home: quantas vezes, onde e com que foco.
static int nDicaDesenhada;
static GfxRect dicaRect;
static float dicaFoco;
void faroldica_desenhar(const FarolDica *d, GfxRect r, float raio,
                        float foco, float alpha, int reduzido, int salvo) {
  (void)d; (void)raio; (void)alpha; (void)reduzido; (void)salvo;
  nDicaDesenhada++; dicaRect = r; dicaFoco = foco;
}
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  (void)s; (void)r; (void)g; (void)b; (void)a; (void)w;
  return (TxtLinha){ 1, 10, testeTxtH[e] ? testeTxtH[e] : 10, 0, 0 }; }
float badge_desenhar(float x, float y, const char *t, BadgeEstilo e, float a) { nBadge++; (void)x; (void)y; (void)t; (void)e; (void)a; return 0; }
// Exercise the real IMDb measurement/drawing code in this scene.
#define badge_desenhar stage_real_badge_desenhar
#define badge_imdb stage_real_badge_imdb
#include "../src/badges.c"
#undef badge_desenhar
#undef badge_imdb
float badge_imdb(float x, float y, int n, int e, float a) {
  nBadge++; return stage_real_badge_imdb(x, y, n, e, a);
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  (void)r; (void)g; (void)b; (void)a;
  int h = testeTxtH[e] ? testeTxtH[e] : 24;
  if (testeAtiva != 1.0f) h += testeTxtDhCamada;
  return (TxtLinha){1, (int)strlen(s) * 16, h, 0, 0};
}
float txt_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b,
                       float x, float y, float w, float leading, float a, int max) {
  (void)s; (void)r; (void)g; (void)b;
  if (e == TXT_M6_CORPO && a > 0) nSinopse++;
  if (e == TXT_TITULO3 && a > 0) {
    stageTitleDraws++;
    stageTitleRect = (GfxRect){x, y, w, leading * max};
  }
  return leading * max;
}
float sinopse_bloco_corta(TxtEstilo e, const char *s, int r, int g, int b,
                          float x, float y, float w, float leading, float a, int max) {
  assert(max <= 3);
  return txt_bloco_corta(e, s, r, g, b, x, y, w, leading, a, max);
}
int  imdbnota_obter(const char *i, int c, int s) { (void)i; (void)c; (void)s; return testeImdb; }
const char *i18n(const char *s) { return s; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) {
  if (a > 0 && stageTextDraws++ == 0) stageGenreRect = (GfxRect){x, y, l.w, l.h};
  if (a > 0) testeBaseMax = fmaxf(testeBaseMax, testeEncaixa(y) + (float)l.h);
}
float sinopse_bloco(TxtEstilo o, const char *t, int r, int g, int b, float x, float y, float l, float d, float a, int m) {
  (void)o; (void)t; (void)r; (void)g; (void)b; (void)x; (void)y; (void)l; (void)d; (void)a; (void)m; return 90.0f; }
static void homeCom(int layout, int heroLigado) { testeLayout = layout; testeHero = heroLigado; }

// BUG 0004: o Back so pertence a fileira do ranking, mesmo apos a troca de slot.
static void testarM6GrupoRepublicado(const CatItem *itens, int n) {
  CatFileira linhas[] = {
    {.chave = "ranking_m6", .titulo = "Top 100 - Filme", .ini = 0, .n = 9,
     .base = "https://example.invalid/addon", .catId = "ranking", .tipo = "movie"},
    {.chave = "catalogo_9", .titulo = "Catalogo", .ini = 9, .n = 3}
  };
  cat_definir_tudo(itens, n, linhas, 2);
  sincronizarFileiras();
  assert(fileiras[0].tipo == FILEIRA_TOP10 && fileiras[0].stackN == 9);
  assert(!strcmp(fileiras[1].chave, "catalogo_9") && fileiras[1].tipo == FILEIRA_NORMAL);
  m6AbrirGrupo(&fileiras[0], 3);
  assert(fileiras[0].grupoAberto == 4);
  const CatFileira ranking = linhas[0];
  linhas[0] = linhas[1];
  linhas[1] = ranking;
  cat_definir_tudo(itens, n, linhas, 2);
  sincronizarFileiras();
  assert(!strcmp(fileiras[0].chave, "catalogo_9") && fileiras[0].tipo == FILEIRA_NORMAL);
  assert(!fileiras[0].grupoAberto && !fileiras[0].pilhaStackN && !fileiras[0].stackN &&
         fileiras[0].n == 3 && !fileiras[0].usaItens);
  focoHero = 0; foco.fileira = 0; foco.coluna = 0;
  assert(!m6VoltarGrupo() && fileiras[0].n == 3 && !fileiras[0].stackN);
  assert(!strcmp(fileiras[1].chave, "ranking_m6") && fileiras[1].grupoAberto == 4 &&
         fileiras[1].pilhaStackN == 9 && !fileiras[1].stackN && fileiraItemIndice(&fileiras[1], 0) == 3);
  foco.fileira = 1; foco.coluna = 0;
  assert(m6VoltarGrupo());
  assert(foco.coluna == 1 && fileiras[1].stackN == 9 && fileiras[1].n == 3 && !fileiras[1].grupoAberto);
  for (int c = 0; c < 9; c++) assert(fileiraItemIndice(&fileiras[1], c) == c);
}

// BUG 0001: uma intersecao vazia deixa o desenho da capa opaco.
static void testarM6FuroTrailer(void) {
  const GfxRect capa = {120, 614, 480, 270};
  const GfxRect videos[] = {{0, 0, 0, 270}, {0, 0, 0, 0}, {140, 614, 440, 270}, capa};
  for (int i = 0; i < 4; i++) {
    const M6Cartao k = {.estilo = M6_PAIS_M, .r = capa, .alfa = 1.0f,
                       .arte = 1, .trailer = 1.0f, .video = videos[i]};
    nFuroReto = nFuroArredondado = nFundoPreto = 0;
    arteOpacidade = -1.0f;
    m6_cartao(&k);
    assert(nFuroReto == (i == 2) && nFuroArredondado == (i == 3) && nFundoPreto == (i == 2));
    assert(gfx_opacidade_grupo == 1.0f && arteOpacidade == (i < 2 ? 1.0f : 0.0f));
    if (i >= 2) assert(!memcmp(&furoRect, &videos[i], sizeof furoRect));
  }
}

// Exercita a mesma mutacao de tamanho usada pela tela de Ajustes.
static void definirTamanhoM6(const char *chave, FilTam tam) {
  for (int i = 0; i < fil_n(); i++) {
    if (strcmp(fil_chave(i), chave)) continue;
    for (int j = 0; j < FIL_TAM_N && fil_linha_tam(i) != tam; j++) fil_ciclar_tam(i);
    assert(fil_linha_tam(i) == tam);
    return;
  }
  assert(0 && "fileira de teste ausente em Ajustes");
}

// BUG 0005: o ajuste governa o desenho e a rolagem da Home, com margem segura.
static void testarM6Tamanhos(const CatItem *itens, int n) {
  const CatFileira linha = {.chave = "tamanho_m6", .titulo = "Catalogo", .n = 9,
                           .base = "https://example.invalid/addon", .catId = "tamanho", .tipo = "movie"};
  const struct { int tipo; M6Estilo estilo; } formas[] = {
    {FIL_TIPO_CARTAZ, M6_POSTER}, {FIL_TIPO_DESTAQUE, M6_PAIS_M},
    {FIL_TIPO_SERVICO, M6_PAIS_P}, {FIL_TIPO_RICO, M6_RICO},
    {FIL_TIPO_RANKING, M6_TOP10}, {FIL_TIPO_LINHA_TEMPO, M6_LINHA},
    {FIL_TIPO_POSTER_GRANDE_P, M6_PG_P}, {FIL_TIPO_DESTAQUE_QUADRADO_M, M6_Q43_P},
    {FIL_TIPO_TOP10, M6_EMPILHADO}
  };
  const float y = M6_CAB_Y + M6_CARTAO_DY;
  assert(m6_colunas_antes_de_rolar_escala(M6_PAIS_M, 1.2f) == 0);
  assert(m6_colunas_antes_de_rolar_escala(M6_PAIS_M, 1.0f) == 1);
  assert(m6_colunas_antes_de_rolar_escala(M6_Q43_P, 1.0f) == 1);
  cat_definir_tudo(itens, n, &linha, 1);
  sincronizarFileiras();
  for (unsigned i = 0; i < sizeof formas / sizeof formas[0]; i++) {
    const M6Estilo e = formas[i].estilo;
    const M6Medida *base = m6_medida(e);
    assert(fil_definir_tipo(linha.chave, formas[i].tipo));
    for (int tam = FIL_TAM_COMPACTO; tam < FIL_TAM_N; tam++) {
      definirTamanhoM6(linha.chave, tam);
      sincronizarFileiras();
      assert(nFileiras == 1 && !strcmp(fileiras[0].chave, linha.chave) && m6EstiloFil(0) == e);
      focoHero = 0; foco.fileira = 0; foco.coluna = 0;
      scrollX[0] = 0.0f; animFoco[0][0] = 1.0f;
      M6Cartao k, vizinho;
      assert(m6Montar(0, 0, y, e, &k, NULL) && m6Montar(0, 1, y, e, &vizinho, NULL));
      if (e == M6_POSTER) {
        const int slots[] = {5, 4, 3};
        assert(alvoScrollFil(0, slots[tam], 0.0f, 0.0f) == 0.0f);
        assert(alvoScrollFil(0, slots[tam] + 1, 0.0f, 0.0f) == passoFil(0));
      }
      if (tam == FIL_TAM_PADRAO) {
        const M6Medida m = m6MedFil(0);
        const float yc = (e == M6_LINHA ? base->artH - base->fArtH : base->h - base->fh) * 0.5f;
        const GfxRect esperado = {M6_X + (base->w - base->fw) * 0.5f, y + yc, base->fw, base->fh};
        assert(m6EscalaFil(0) == 1.0f && !memcmp(&m, base, sizeof m));
        assert(!memcmp(&k.r, &esperado, sizeof esperado));
        assert(larguraFil(0) == base->w && alturaFil(0) == base->h &&
               passoFil(0) == base->passo && m6VaoFil(0) == base->vaoV);
      } else {
        if (tam == FIL_TAM_COMPACTO) {
          assert(larguraFil(0) < base->w && alturaFil(0) < base->h && passoFil(0) < base->passo);
          assert(k.r.w < base->fw && k.r.h < base->fh && m6VaoFil(0) == base->vaoV);
        } else {
          assert(larguraFil(0) > base->w && alturaFil(0) > base->h && passoFil(0) > base->passo);
          assert(k.r.w > base->fw && k.r.h > base->fh && k.r.y + k.r.h <= M6_SEGURO_Y + M6_MARGEM_EPS);
          cortadasPeloLimite = 1;
          char aviso[160];
          assert(m6_aviso_base(y + alturaFil(0) + M6_AVISO_DY - m6SobeFim(),
                               m6AvisoFimTexto(aviso, sizeof aviso, 1),
                               M6_AVISO_CAMINHO) <= M6_SEGURO_Y);
          cortadasPeloLimite = 0;
        }
        assert(vizinho.r.x - (k.r.x + k.r.w) >= 24.0f);
        nTesteRects = 0; testeGrava = 1;
        m6_cartao(&k);
        testeGrava = 0;
        assert(nTesteRects > 0 && gfx_opacidade_grupo == 1.0f);
      }
      foco.coluna = 1;
      scrollX[0] = alvoScrollFil(0, 1, 0.0f, 0.0f);
      if (e == M6_PAIS_M && tam == FIL_TAM_GRANDE)
        assert(scrollX[0] == passoFil(0));
      if (fileiras[0].n >= 3) {
        M6Cartao prox;
        assert(m6Montar(0, 2, y, e, &prox, NULL));
        assert(prox.r.x + prox.r.w <= NV_TELA_W);
      }
    }
  }
}

static void testarM6RolagemPaisagemGrande(void) {
  const int layouts[] = {HOME_LAYOUT_MODERNA, HOME_LAYOUT_PADRAO};
  const struct { int n, verTudo, coluna, passos; } casos[] = {
    {2, 0, 1, 0},
    {1, 1, 1, 0},
    {3, 0, 1, 1},
    {3, 0, 2, 1},
    {40, 0, 39, 38}
  };
  const float y = M6_CAB_Y + M6_CARTAO_DY;
  for (unsigned l = 0; l < sizeof layouts / sizeof layouts[0]; l++) {
    homeCom(layouts[l], 1);
    nFileiras = 1;
    focoHero = 0;
    bordaFil[0].x = 0.0f;
    for (unsigned i = 0; i < sizeof casos / sizeof casos[0]; i++) {
      const int col = casos[i].coluna;
      const int ultima = casos[i].n + casos[i].verTudo - 1;
      fileiras[0] = (Fileira){.tipo = FILEIRA_DESTAQUE, .escalaTam = 1.2f,
                              .n = casos[i].n, .verTudo = casos[i].verTudo};
      const M6Estilo e = m6EstiloFil(0);
      const float passo = passoFil(0);
      assert(e == M6_PAIS_M && passo == 624.0f);
      foco.fileira = 0; foco.coluna = col;
      memset(animFoco[0], 0, sizeof animFoco[0]);
      animFoco[0][col] = 1.0f;
      scrollX[0] = alvoScrollFil(0, col, scrollX[0], 0.0f);
      assert(scrollX[0] == casos[i].passos * passo);

      M6Cartao fim;
      assert(m6Montar(0, ultima, y, e, &fim, NULL));
      assert(fim.verTudo == casos[i].verTudo && fim.r.x + fim.r.w <= NV_TELA_W);
      if (col == ultima) {
        M6Cartao anterior;
        assert(m6Montar(0, col - 1, y, e, &anterior, NULL));
        assert(anterior.r.x == M6_X && anterior.r.x + anterior.r.w == 696.0f);
      }
    }
  }
  homeCom(HOME_LAYOUT_MODERNA, 1);
}

// O teto do Destaque 4:3 G nao deve anular o tamanho Grande da pasta M6.
static void testarM6TamanhoColecao(void) {
  const char *json = "{\"collections\":[{\"id\":\"tamanho\",\"title\":\"Tamanho M6\",\"folders\":["
                     "{\"id\":\"a\",\"title\":\"A\",\"sources\":[{\"addonBaseUrl\":\"https://example.invalid/addon\","
                     "\"type\":\"movie\",\"catalogId\":\"a\"}]},"
                     "{\"id\":\"b\",\"title\":\"B\",\"sources\":[{\"addonBaseUrl\":\"https://example.invalid/addon\","
                     "\"type\":\"movie\",\"catalogId\":\"b\"}]}]}]}";
  char chave[FIL_CHAVE];
  assert(col_definir_json(json) == 2);
  col_chave_pasta(col_folder(0), chave, sizeof chave);
  sincronizarFileiras();
  int r = 0;
  while (r < nFileiras && strcmp(fileiras[r].chave, chave)) r++;
  assert(r < nFileiras && fileiras[r].n == 2);
  assert(fil_definir_tipo(chave, FIL_TIPO_DESTAQUE_QUADRADO_G));

  const M6Medida *base = m6_medida(M6_PASTA);
  const FilTam tamanhos[] = {FIL_TAM_PADRAO, FIL_TAM_GRANDE, FIL_TAM_COMPACTO};
  for (unsigned i = 0; i < sizeof tamanhos / sizeof tamanhos[0]; i++) {
    const FilTam tam = tamanhos[i];
    definirTamanhoM6(chave, tam);
    sincronizarFileiras();
    assert(r < nFileiras && !strcmp(fileiras[r].chave, chave));
    assert(fileiras[r].tipo == FILEIRA_CATALOGOS && m6EstiloFil(r) == M6_PASTA);
    assert(fileiras[r].fator == 1.5f);
    if (tam == FIL_TAM_COMPACTO) {
      assert(m6EscalaFil(r) == 0.85f && larguraFil(r) < base->w);
    } else if (tam == FIL_TAM_PADRAO) {
      assert(m6EscalaFil(r) == 1.0f && larguraFil(r) == base->w);
    } else {
      assert(m6EscalaFil(r) == 1.2f && larguraFil(r) > base->w && alturaFil(r) > base->h);
      focoHero = 0; foco.fileira = r; foco.coluna = 0;
      scrollX[r] = 0.0f; animFoco[r][0] = 1.0f; animFoco[r][1] = 0.0f;
      const float y = M6_CAB_Y + M6_CARTAO_DY;
      M6Cartao cartao, vizinho;
      assert(m6Montar(r, 0, y, M6_PASTA, &cartao, NULL));
      assert(m6Montar(r, 1, y, M6_PASTA, &vizinho, NULL));
      assert(cartao.r.y + cartao.r.h <= M6_SEGURO_Y + M6_MARGEM_EPS);
      assert(vizinho.r.x - (cartao.r.x + cartao.r.w) >= 24.0f);
    }
  }
}

int main(void) {
  // Ficha reserves only a poster at rest. Expansion pushes neighbours and
  // scroll keeps the entire selected card visible, including the last item.
  {
    homeCom(HOME_LAYOUT_MODERNA, 1);
    fileiras[0] = (Fileira){.tipo = FILEIRA_FICHA, .n = 12, .escala = 1.0f};
    memset(animFoco[0], 0, sizeof animFoco[0]);
    assert(fabsf(larguraFil(0) - alturaFil(0) * 2.0f / 3.0f) < .01f);
    float extra = fichaExtraW(0);
    assert(extra > 400.0f);
    for (int c = 0; c < 12; c++) {
      memset(animFoco[0], 0, sizeof animFoco[0]);
      animFoco[0][c] = 1;
      scrollX[0] = alvoScrollFil(0, c, 0, 0);
      float x = homeFileiraX(0, c);
      assert(x >= homeConteudoX() - .01f);
      assert(x + larguraFil(0) + extra <= homeConteudoDireita() + .01f);
    }
    // Interrupted transfer: both springs keep their current width.
    animFoco[0][11] = .6f; animFoco[0][10] = .4f;
    assert(fabsf(fichaOffset(0, 12) - extra) < .01f);
    assert(fabsf(fichaOffset(0, 11) - extra * .4f) < .01f);
    memset(animFoco[0], 0, sizeof animFoco[0]);
    scrollX[0] = 0;
  }
  // HEROI DIVIDIDO: painel deitado a esquerda (~45% da largura util), a fila de
  // cartazes a direita dele, e o painel segue o foco da fileira.
  {
    int cols[] = {12, 12};
    fileiras[0] = (Fileira){.tipo = FILEIRA_NORMAL, .n = 12, .escala = 1.0f};
    fileiras[1] = (Fileira){.tipo = FILEIRA_HEROI_DIVIDIDO, .n = 12, .ini = 40, .escala = 1.0f};
    focus_iniciar(&foco, 2, cols);
    assert(focus_mover(&foco, 0, 1) && foco.fileira == 1);
    GfxRect p = divididoPainel(1, 100.0f);
    assert(fabsf(p.w - homeLarguraUtil() * 0.45f) < 0.5f);
    assert(p.x == homeConteudoX() && p.y == 100.0f && p.h > 0.0f && p.h <= p.w * 9.0f / 16.0f + 0.5f);
    // A fila comeca a direita do painel, e o PROXIMO titulo e o primeiro dela:
    // o card em foco e o proprio painel, nunca repetido na fila.
    for (int c = 0; c < 6; c++) {
      if (c) assert(focus_mover(&foco, 1, 0));
      scrollX[1] = alvoScrollFil(1, c, scrollX[1], 0.0f);
      float x = homeFileiraX(1, c + 1) + xOffTipo(FILEIRA_HEROI_DIVIDIDO);
      assert(x >= p.x + p.w + 20.0f && x < p.x + p.w + 80.0f);
      assert(divididoItem(1) == 40 + c);   // o painel acompanha o foco
    }
    // O passo e o de um cartaz, nao o do painel; a altura reserva a ficha.
    assert(passoFil(1) < larguraFil(1) + 60.0f);
    assert(alturaTotalFil(1) >= alturaFil(1) + 150.0f);
    // sa7Fh reserva a altura da ficha, sem legenda abaixo de cada pôster.
    assert(!temRotulo(FILEIRA_HEROI_DIVIDIDO));
    assert(alturaTotalFil(1) == alturaFil(1) + NV_DIV_META_H);
    memset(scrollX, 0, sizeof scrollX);
  }
  // HEROI DIVIDIDO sem repeticao: com 5 itens, em CADA foco o titulo do painel
  // nao aparece na fila, e a fila e exatamente os itens foco+1.. (inclusive nos
  // ultimos, onde a fila esvazia).
  {
    int cols[] = {5};
    fileiras[0] = (Fileira){.tipo = FILEIRA_HEROI_DIVIDIDO, .n = 5, .ini = 40, .escala = 1.0f};
    focus_iniciar(&foco, 1, cols);
    memset(scrollX, 0, sizeof scrollX);
    for (int f = 0; f < 5; f++) {
      int visiveis[5], nv = 0, hero;
      if (f) assert(focus_mover(&foco, 1, 0));
      scrollX[0] = alvoScrollFil(0, f, scrollX[0], 0.0f);
      hero = divididoItem(0);
      assert(hero == 40 + f);
      for (int c = 0; c < 5; c++) {
        float cx = homeFileiraX(0, c) + xOffTipo(FILEIRA_HEROI_DIVIDIDO) + larguraFil(0) * 0.5f;
        if (divididoCartazVisivel(0, cx, larguraFil(0))) visiveis[nv++] = 40 + c;
      }
      for (int k = 0; k < nv; k++) assert(visiveis[k] != hero);
      assert(nv == 4 - f);
      for (int k = 0; k < nv; k++) assert(visiveis[k] == 40 + f + 1 + k);
    }
    memset(scrollX, 0, sizeof scrollX);
  }
  // Palco percorre as mesmas vagas e usa a mesma borda das fileiras comuns.
  // Igualar a largura isola a regra de ancoragem do tamanho de cada forma.
  {
    int cols[] = {12, 12};
    fileiras[0] = (Fileira){.tipo = FILEIRA_NORMAL, .n = 12, .escala = 1.0f};
    fileiras[1] = (Fileira){.tipo = FILEIRA_PALCO, .n = 12, .escala = 1.0f};
    float lw = larguraFil(1), anterior = 0.0f, altura = alturaTotalFil(1), passo = passoFil(1);
    focus_iniciar(&foco, 2, cols);
    for (int c = 0; c < 12; c++) {
      if (c) assert(focus_mover(&foco, 1, 0));
      palcoPos[1] = (float)foco.coluna; // animacao em repouso
      scrollX[1] = alvoScrollFil(1, c, scrollX[1], 0.0f);
      float cx, s, vizX, vizS;
      palcoGeo(1, c, lw, &cx, &s);
      assert(fabsf(cx - (homeFileiraX(1, c) + lw * 0.5f)) < 0.01f);
      assert(s == 1.0f);
      // A altura reservada nao muda com o foco: as outras fileiras nao andam.
      assert(alturaTotalFil(1) == altura);
      // As vagas ficam paradas: so o foco e os dois vizinhos se movem quando
      // o foco anda uma coluna; o resto da fileira nao se mexe (dono, 14/10).
      if (c) {
        float antes[12];
        palcoPos[1] = (float)(c - 1);
        for (int k = 0; k < 12; k++) { float sk; palcoGeo(1, k, lw, &antes[k], &sk); }
        palcoPos[1] = (float)c;
        for (int k = 0; k < 12; k++) {
          float xk, sk;
          palcoGeo(1, k, lw, &xk, &sk);
          if (k < c - 1 || k > c) assert(fabsf(xk - antes[k]) < 0.01f);
        }
      }
      if (c == 1) assert(cx > anterior && scrollX[1] == 0.0f);
      if (c == 11) assert(scrollX[1] > 0.0f);
      palcoGeo(1, c + 1, lw, &vizX, &vizS);
      assert(fabsf(vizS - NV_PALCO_VIZ) < 0.01f);
      assert(vizX - lw * vizS * 0.5f > cx + lw * s * 0.5f);
      // #205: os vizinhos encolhem E se chegam. O passo entre vizinhos segue
      // a largura escalada — o gap e o da fileira comum (±2 px) — e o foco so
      // empurra o PRIMEIRO vizinho pelo que cresceu.
      { float vizX2, vizS2, gap = gapDe(FILEIRA_PALCO);
        palcoGeo(1, c + 2, lw, &vizX2, &vizS2);
        assert(fabsf((vizX2 - vizX) - (lw * vizS + gap)) < 2.0f);
        assert(fabsf((vizX - cx) - (lw * (1.0f + NV_PALCO_VIZ) * 0.5f + gap
                                    + NV_PALCO_INFO_VAO + NV_PALCO_INFO_W)) < 2.0f); }
      anterior = cx;
    }
    focoHero = 1;
    memset(scrollX, 0, sizeof scrollX);
    // REVISAO #205: o alcance do toque na Palco e a extensao COMPRIMIDA do
    // palcoGeo (o passo de vagas sobrava um vao morto no fim da rolagem); a
    // coluna retomada inverte o palcoGeo (a conta de vagas caia num card ao
    // lado do que a pessoa tinha centrado).
    {
      fileiras[1] = (Fileira){.tipo = FILEIRA_PALCO, .n = 12, .escala = 1.0f};
      float lw = larguraFil(1), passo = passoFil(1);
      float cx, s;
      scrollX[1] = 0.0f;
      // Foco na primeira coluna: o fim da fileira e a borda do ULTIMO card
      // comprimido, bem atras da vaga dele — e o vao morto some do maxX.
      palcoPos[1] = 0.0f;
      palcoGeo(1, 11, lw, &cx, &s);
      assert(fabsf(palcoExtent(1, 12) - (cx + lw * s * 0.5f - homeFileiraX(1, 0))) < 0.01f);
      assert(palcoExtent(1, 12) < (12 - 1) * (lw + gapDe(FILEIRA_PALCO)) + lw - 100.0f);
      // Foco na ultima: o card cresce NA vaga, a extensao volta a ser a de
      // vagas — igual a fileira comum no fim da rolagem.
      palcoPos[1] = 11.0f;
      palcoGeo(1, 11, lw, &cx, &s);
      assert(fabsf(palcoExtent(1, 12) - (cx + lw * s * 0.5f - homeFileiraX(1, 0))) < 0.01f);
      assert(fabsf(palcoExtent(1, 12) - ((12 - 1) * passo + lw)) < 0.01f);
      // A coluna retomada e a do card na ancora — inteira e em plena mola.
      palcoPos[1] = 0.0f;
      for (int k = 0; k < 12; k++) {
        palcoGeo(1, k, lw, &cx, &s);
        assert(palcoColunaEm(1, cx - homeFileiraX(1, 0)) == k);
      }
      palcoPos[1] = 3.5f;
      for (int k = 2; k < 7; k++) {
        palcoGeo(1, k, lw, &cx, &s);
        assert(palcoColunaEm(1, cx - homeFileiraX(1, 0)) == k);
      }
      palcoPos[1] = 0.0f;
    }
    // PALCO, 17/10: a ficha a direita do foco cabe na tela em TODO foco, na
    // escala de texto 80/100/130%, e o vizinho da direita fica depois dela.
    {
      const float escalas[] = {0.8f, 1.0f, 1.3f};
      for (int e = 0; e < 3; e++) {
        int cols[] = {12, 12};
        testeTxt = testeAtiva = escalas[e];
        fileiras[0] = (Fileira){.tipo = FILEIRA_NORMAL, .n = 12, .escala = 1.0f};
        fileiras[1] = (Fileira){.tipo = FILEIRA_PALCO, .n = 12, .escala = 1.0f};
        focoHero = 0;
        focus_iniciar(&foco, 2, cols);
        assert(focus_mover(&foco, 0, 1) && foco.fileira == 1);
        memset(scrollX, 0, sizeof scrollX);
        float lw = larguraFil(1), artH = alturaFil(1);
        for (int c = 0; c < 12; c++) {
          if (c) assert(focus_mover(&foco, 1, 0));
          palcoPos[1] = (float)c;
          scrollX[1] = alvoScrollFil(1, c, scrollX[1], 0.0f);
          GfxRect info = palcoInfoRect(1, 100.0f, lw, artH);
          float cx, s, vx, vs;
          palcoGeo(1, c, lw, &cx, &s);
          assert(cx - lw * 0.5f >= 0.0f);
          assert(info.x >= cx + lw * 0.5f && info.x + info.w <= NV_TELA_W);
          assert(info.y == 100.0f && info.h == artH);
          palcoGeo(1, c + 1, lw, &vx, &vs);
          assert(c == 11 || vx - lw * vs * 0.5f > info.x + info.w);
        }
      }
      testeTxt = testeAtiva = 1.0f;
    }
    // HOLOFOTE: um quad so com o foco NA fileira Palco; nada fora dela.
    {
      int cols[] = {12, 12};
      float lw = larguraFil(1), artH = alturaFil(1);
      anim_politica_reduzida = 1;
      focoHero = 0;
      focus_iniciar(&foco, 2, cols);
      assert(focus_mover(&foco, 0, 1) && foco.fileira == 1);
      nHolofote = 0; palcoFicha(1, 100.0f, lw, artH); holofote(1000);
      assert(nHolofote == 1);
      assert(focus_mover(&foco, 0, -1) && foco.fileira == 0);
      nHolofote = 0; palcoFicha(1, 100.0f, lw, artH); holofote(1016);
      assert(nHolofote == 0);
      assert(focus_mover(&foco, 0, 1) && foco.fileira == 1);
      focoHero = 1;
      nHolofote = 0; palcoFicha(1, 100.0f, lw, artH); holofote(1032);
      assert(nHolofote == 0);
      anim_politica_reduzida = 0;
      focoHero = 1;
    }
  }
  // Stage B scene: inspect actual draw coordinates at every supported anchor.
  {
    CatItem item = {0};
    CatFileira row = {.ini = 0, .n = 1};
    snprintf(item.titulo, sizeof item.titulo, "Teenage Sex and Death at Camp Miasma");
    snprintf(item.genero, sizeof item.genero, "Movie · Comedy · Horror");
    snprintf(item.meta, sizeof item.meta, "2026 · 112 min");
    snprintf(item.sinopse, sizeof item.sinopse, "A director revives a faded slasher franchise.");
    testeImdb = 65;
    cat_definir_tudo(&item, 1, &row, 1);
    fileiras[0] = (Fileira){.tipo = FILEIRA_PALCO, .ini = 0, .n = 1, .escala = 1};
    foco.fileira = foco.coluna = focoHero = 0;
    palcoPos[0] = 0;
    const float scales[] = {.80f, .85f, 1, 1.15f};
    for (int i = 0; i < 4; i++) {
      testeTxt = testeAtiva = scales[i];
      float w = larguraFil(0), h = alturaFil(0);
      GfxRect p = palcoInfoRect(0, 100, w, h);
      stageTitleDraws = stageTextDraws = 0;
      palcoFicha(0, 100, w, h);
      assert(stageTitleDraws == 1);
      float cx, scale;
      palcoGeo(0, 0, w, &cx, &scale);
      assert(stageGenreRect.y >= stageTitleRect.y + stageTitleRect.h);
      assert(p.y == 100 + h * (1 - scale) * .5f);
      assert(fabsf(p.x - cx - w * scale * .5f - 36) < .01f);
      assert(stageTitleRect.x >= p.x && stageTitleRect.y >= p.y);
      assert(stageTitleRect.x + stageTitleRect.w <= p.x + p.w);
      assert(stageTitleRect.y + stageTitleRect.h <= p.y + p.h);
      stageBadgeWidth = 0;
      float used = badge_imdb(0, 0, 65, 0, 1);
      assert(stageBadgeWidth >= txt_linha(TXT_MINI, "IMDb", 0, 0, 0, 255).w + 16);
      assert(used == badge_imdb_largura(65));
    }
    testeTxt = testeAtiva = 1;
#ifndef NV_STAGE_BASELINE
    // Same elapsed time at 30/60 fps; repeat retargets without a position jump.
    fileiras[0].n = 12;
    for (int fps = 30; fps <= 60; fps += 30) {
      foco.coluna = 0;
      palcoUlt[0] = 0;
      scrollX[0] = 0;
      palcoPasso(0, 1000);
      assert(palcoMov[0].texto == 1);
      foco.coluna = 1;
      palcoPasso(0, 1100);
      for (int frame = 1; frame * 1000 / fps < 160; frame++)
        palcoPasso(0, 1100 + frame * 1000 / fps);
      palcoPasso(0, 1260);
      assert(palcoPos[0] > .5f && palcoPos[0] < .9f);
      assert(fabsf(palcoMov[0].texto - .4f) < .001f);
      palcoPasso(0, 1500);
      assert(palcoPos[0] == 1 && palcoMov[0].texto == 1);
      foco.coluna = 2;
      palcoPasso(0, 1600);
      palcoPasso(0, 1760);
      float position = palcoPos[0], scroll = scrollX[0];
      foco.coluna = 8;
      palcoPasso(0, 1760);
      assert(palcoPos[0] == position && scrollX[0] == scroll);
      palcoPasso(0, 2160);
      assert(palcoPos[0] == 8 && scrollX[0] == palcoMov[0].scrollAlvo);
      foco.coluna = 7;
      palcoPasso(0, 2200);
      palcoPasso(0, 2360);
      assert(8 - palcoPos[0] > .5f && 8 - palcoPos[0] < .9f);
      palcoPasso(0, 2600);
      assert(palcoPos[0] == 7);
      anim_politica_reduzida = 1;
      foco.coluna = 0;
      palcoPasso(0, 2700);
      assert(palcoPos[0] == 0 && palcoMov[0].texto == 1);
      anim_politica_reduzida = 0;
    }
#endif
    // Changing text scale must keep the last poster's panel and See all visible.
    fileiras[0].n = 4;
    fileiras[0].verTudo = 1;
    foco.fileira = focoHero = 0;
    foco.coluna = 3;
    palcoUlt[0] = 0;
    testeTxt = testeAtiva = .85f;
    scrollX[0] = alvoScrollFil(0, 3, 0, 0);
    palcoPasso(0, 3000);
    testeTxt = testeAtiva = 1.15f;
    palcoPasso(0, 4000);
    GfxRect panel = palcoInfoRect(0, 100, larguraFil(0), alturaFil(0));
    assert(panel.x + panel.w <= NV_TELA_W);
    assert(fabsf(scrollX[0] - alvoScrollFil(0, 3, scrollX[0], 0)) < .01f);
    testeTxt = testeAtiva = 1;
    testeImdb = 0;
  }
  // A composicao abaixo e a da home SEM o destaque no topo: e nela que a
  // primeira fileira de catalogo vira a vitrine (vitrineNaPrimeira). O #201
  // (com destaque) tem bloco proprio no fim.
  homeCom(HOME_LAYOUT_MODERNA, 0);
  // O TETO DE FILEIRAS NO MAXIMO, porque este teste e sobre COMPOSICAO e FOCO.
  //
  // O limite legado é 16 linhas visíveis. O fixture valida a composição dentro
  // desse teto, incluindo as linhas fixas.
  fil_definir_limite(FIL_LIMITE_MAX);
  assert(MAX_FIL <= FOCUS_MAX_FILEIRAS);
  assert(perfilCatalogo("Oscars 2026 - Filme") == FILEIRA_COLECAO);
  assert(perfilCatalogo("NETFLIX - Série") == FILEIRA_SERVICO);
  assert(perfilCatalogo("For You - Filme") == FILEIRA_NORMAL);
  assert(fabsf(larguraDe(FILEIRA_DESTAQUE) /
               alturaDe(FILEIRA_DESTAQUE) - 16.0f / 9.0f) < 0.01f);
  assert(alturaDe(FILEIRA_DESTAQUE) > alturaDe(FILEIRA_COLECAO));
  assert(fabsf(larguraDe(FILEIRA_DESTAQUE_QUADRADO) /
               alturaDe(FILEIRA_DESTAQUE_QUADRADO) - 4.0f / 3.0f) < 0.01f);
  assert(alturaDe(FILEIRA_DESTAQUE_QUADRADO) > alturaDe(FILEIRA_DESTAQUE));
  assert(larguraDe(FILEIRA_DESTAQUE_QUADRADO) * alturaDe(FILEIRA_DESTAQUE_QUADRADO) >
         larguraDe(FILEIRA_DESTAQUE) * alturaDe(FILEIRA_DESTAQUE));
  assert(tipoDaEscolha(FIL_TIPO_DESTAQUE) == FILEIRA_DESTAQUE);
  assert(tipoDaEscolha(FIL_TIPO_DESTAQUE_QUADRADO) == FILEIRA_DESTAQUE_QUADRADO);
  assert(!strcmp(fil_tipo_rotulo(FIL_TIPO_DESTAQUE_QUADRADO), "Destaque 4:3"));
  // Os 4:3 maiores sao a mesma forma; o tamanho vem do fator (fil_escala).
  assert(tipoDaEscolha(FIL_TIPO_DESTAQUE_QUADRADO_M) == FILEIRA_DESTAQUE_QUADRADO);
  assert(tipoDaEscolha(FIL_TIPO_DESTAQUE_QUADRADO_G) == FILEIRA_DESTAQUE_QUADRADO);
  assert(gapDe(FILEIRA_DESTAQUE) == NV_CARD_GAP_GRANDE);
  assert(gapDe(FILEIRA_DESTAQUE_QUADRADO) == NV_CARD_GAP_GRANDE);
  assert(gapDe(FILEIRA_NORMAL) == NV_CARD_GAP);
  // Espaco entre titulos/fileiras (Ajustes): 100 % e o de sempre; o resto escala
  // so o vao medido, e o vao dos cards grandes nunca desce do comum.
  { float f; int l;
    for (f = 0.5f; f <= 1.51f; f += 0.25f) {
      espacoTit = f; espacoFil = f;
      assert(fabsf(gapDe(FILEIRA_NORMAL) - (NV_CARD_GAP * f + xOffTipo(FILEIRA_NORMAL))) < 0.01f);
      assert(gapDe(FILEIRA_DESTAQUE) >= NV_CARD_GAP);
      assert(gapDe(FILEIRA_DESTAQUE_QUADRADO) >= NV_CARD_GAP);
      for (l = 0; l < 3; l++) {
        float base;
        espacoFil = 1.0f; homeCom(l, 0); base = fileiraGap();
        espacoFil = f; assert(fabsf(fileiraGap() - base * f) < 0.01f);
      }
    }
    espacoTit = 1.0f; espacoFil = 1.0f; homeCom(HOME_LAYOUT_MODERNA, 0); }
  // Row headings and neighbouring shelves retain their breathing room.
  assert(NV_LEGACY_ROW_HEAD_H >= 64.0f);
  assert(NV_FILEIRA_GAP >= 80.0f);
  assert(NV_FICHA_INFO_W == 470.0f);
  // PÔSTER GRANDE P/M/G (dono: "esse estilo de fileira pode ter 3 tamanhos
  // tb"): a mesma forma em tres tamanhos, crescendo sem tirar o card da tela.
  // O M e o de sempre (fator 1, 3:4); no menor a altura cai, e o maior nunca
  // fica mais baixo que o M — na Moderna/Padrao o teto de altura vale para ele
  // tambem, entao la ele cresce na LARGURA (alargaPosterG); na Dinamica, nos dois.
  { static const int T3[3] = { FIL_TIPO_POSTER_GRANDE_P, FIL_TIPO_POSTER_GRANDE, FIL_TIPO_POSTER_GRANDE_G };
    static const int LAY[2] = { HOME_LAYOUT_MODERNA, HOME_LAYOUT_DINAMICA };
    for (int li = 0; li < 2; li++) {
      float w[3], h[3], wc[3];
      homeCom(LAY[li], 0);
      for (int k = 0; k < 3; k++) {
        assert(tipoDaEscolha(T3[k]) == FILEIRA_POSTER_GRANDE);
        fileiras[0] = (Fileira){.tipo = FILEIRA_POSTER_GRANDE, .n = 3,
                                .escala = fil_tipo_fator(T3[k]), .fator = fil_tipo_fator(T3[k])};
        w[k] = larguraFil(0); h[k] = alturaFil(0);
        fileiras[0] = (Fileira){.tipo = FILEIRA_CATALOGOS, .n = 3, .estiloCol = FILEIRA_POSTER_GRANDE,
                                .escala = fil_tipo_fator(T3[k]), .fator = fil_tipo_fator(T3[k])};
        wc[k] = larguraFil(0);
        assert(h[k] > 0.0f && h[k] <= NV_TELA_H - 64.0f);   // cabe na tela
      }
      assert(w[0] < w[1] && w[1] < w[2]);                    // largura cresce
      assert(h[0] < h[1] && h[1] <= h[2] + 0.01f);           // altura nunca encolhe
      assert(w[0] * h[0] < w[1] * h[1] && w[1] * h[1] < w[2] * h[2]);   // area cresce
      assert(wc[0] < wc[1] && wc[1] < wc[2]);                // a pasta (colecao) tambem
      if (LAY[li] == HOME_LAYOUT_DINAMICA) assert(h[1] < h[2]);          // sem teto: mais alto
      // O M e o de antes dos tres tamanhos: 3:4 cheio ou preso so pelo teto.
      fileiras[0] = (Fileira){.tipo = FILEIRA_POSTER_GRANDE, .n = 3, .escala = 1.0f, .fator = 1.0f};
      assert(fabsf(larguraFil(0) / alturaFil(0) - 0.75f) < 0.001f);
    }
    homeCom(HOME_LAYOUT_MODERNA, 0);
    memset(&fileiras[0], 0, sizeof fileiras[0]); }
  assert(larguraDe(FILEIRA_COLECAO) > larguraDe(FILEIRA_SERVICO));
  assert(!temRotulo(FILEIRA_DESTAQUE));
  assert(!temRotulo(FILEIRA_CATALOGOS));

  CatItem *itensTeste = calloc(48, sizeof *itensTeste);
  CatFileira fils[16] = {0};
  assert(itensTeste);
  for (int i = 0; i < 16; i++) {
    snprintf(fils[i].chave, sizeof fils[i].chave, "catalogo_%d", i);
    snprintf(fils[i].titulo, sizeof fils[i].titulo, "Lista %d", i);
    snprintf(fils[i].base, sizeof fils[i].base, "https://example.invalid/addon");
    snprintf(fils[i].tipo, sizeof fils[i].tipo, "movie");
    snprintf(fils[i].catId, sizeof fils[i].catId, "id%d", i);
    fils[i].ini = i*3; fils[i].n = 3;
  }
  snprintf(fils[0].chave, sizeof fils[0].chave, "continue_watching");
  fils[0].base[0] = fils[0].catId[0] = 0;
  snprintf(fils[14].titulo, sizeof fils[14].titulo, "Netflix - Filme");
  snprintf(fils[15].titulo, sizeof fils[15].titulo, "Oscar - Filme");
  cat_definir_tudo(itensTeste, 48, fils, 16);
  sincronizarFileiras();
  // A INTENCAO ORIGINAL, mantida de proposito: 16 catalogos entram, mais
  // "Amigos assistindo" e o destaque, e NENHUM catalogo se perde (o laco logo
  // abaixo cobra isso).
  //
  // ESTA ASSERCAO FALHA HOJE, e a falha e informacao, nao ruido. O teto de
  // fileiras (FIL_LIMITE_MAX, 16) conta as fileiras INSERIDAS junto com as de
  // catalogo, entao a composicao de 18 vagas e cortada em 16 e dois catalogos
  // somem. E exatamente a contabilidade que o relator do issue #18 descreve:
  // "they still take up the 16-row limit and push other collections".
  //
  // NAO AJUSTE O NUMERO PARA FICAR VERDE. Trocar 17 por 16 aqui gravaria como
  // correto o comportamento que o #18 questiona, e o laco de "nenhum catalogo
  // removido" teria de ser afrouxado junto — que e a asserção que da valor ao
  // arquivo. Quando o #18 for decidido, esta linha vira a prova da decisao.
  assert(nFileiras == 17);
  assert(foco.nFileiras == 17);
  assert(fileiras[1].tipo == FILEIRA_SOCIAL && fileiras[1].ini == -1 && fileiras[1].n == 1);
  assert(fileiras[2].tipo == FILEIRA_DESTAQUE);
  for (int i = 0; i < 16; i++) {
    int achou = 0;
    for (int r = 0; r < nFileiras; r++)
      if (!strcmp(fileiras[r].chave, fils[i].chave)) achou++;
    assert(achou == 1); // nenhum catálogo removido ou duplicado
  }
  // #201 (mackojanko): COM o destaque no topo, a primeira fileira de catalogo
  // sai em Automatico como as outras — o destaque ja e a vitrine e percorre
  // os mesmos titulos. Na Dinamica a vitrine continua (e regra dela).
  { int lay, r, destaques;
    for (lay = 0; lay < HOME_LAYOUT_N; lay++) {
      homeCom(lay, 1);
      sincronizarFileiras();
      assert(!strcmp(fileiras[2].chave, "catalogo_1"));
      for (r = 0, destaques = 0; r < nFileiras; r++)
        destaques += fileiras[r].tipo == FILEIRA_DESTAQUE;
      if (lay == HOME_LAYOUT_DINAMICA) {
        assert(fileiras[2].tipo == FILEIRA_DESTAQUE && destaques == 1);
      } else {
        assert(fileiras[2].tipo == FILEIRA_NORMAL && destaques == 0);
        assert(fileiras[2].tipo == fileiras[3].tipo);   // igual a seguinte
      }
    }
    homeCom(HOME_LAYOUT_MODERNA, 0);
    sincronizarFileiras();
    assert(fileiras[2].tipo == FILEIRA_DESTAQUE);
  }
  foco.fileira = 0; foco.coluna = 0;
  for (int i = 0; i < 16; i++) assert(focus_mover(&foco, 0, 1));
  assert(foco.fileira == 16);
  assert(!focus_mover(&foco, 0, 1));
  // Mesma contagem, ordem diferente: manter chave, coluna e scroll.
  foco.fileira = 5; foco.coluna = 2; scrollX[5] = 123;
  char chave[192]; snprintf(chave, sizeof chave, "%s", fileiras[5].chave);
  CatFileira troca = fils[4]; fils[4] = fils[8]; fils[8] = troca;
  cat_definir_tudo(itensTeste, 48, fils, 16);
  sincronizarFileiras();
  assert(!strcmp(fileiras[foco.fileira].chave, chave));
  assert(foco.coluna == 2);
  assert(scrollX[foco.fileira] == 123);
  assert(col_carregar("tests/fixtures/collections") == 2);
  assert(col_folder(0)->nSources==2);
  assert(col_folder(0)->frames==0);
  assert(col_folder(-1)==NULL);
  const char *ids[]={"", "now_playing_movies","trending_movies","trending_series",
    "ai_movies_for_you","ai_series_for_you","snoak_top100_movies","snoak_top100_series"};
  for(int i=1;i<8;i++)snprintf(fils[i].catId,sizeof fils[i].catId,"%s",ids[i]);
  // TOP10 sai do TITULO que o catalogo trouxe (perfilCatalogo), nao do catId —
  // o id e do addon e pode ser qualquer coisa.
  snprintf(fils[6].titulo,sizeof fils[6].titulo,"Top 100 - Filme");
  snprintf(fils[7].titulo,sizeof fils[7].titulo,"Top 100 - Serie");
  cat_definir_tudo(itensTeste,48,fils,16);filsAplicadas=-1;sincronizarFileiras();
  // SEM TABELA DE CURADORIA: a ordem e a da conta (catordem) ou a local
  // (fil_unir) — a montagem nao renomeia nem reordena por cima da escolha.
  // O que a home acrescenta sozinha entra nos lugares fixos dela: "Entre
  // amigos" em segundo, grupos de colecao no FIM, na ordem declarada.
  assert(nFileiras>=11);
  assert(fileiras[1].tipo==FILEIRA_SOCIAL);
  // O primeiro catalogo com conteudo vira o destaque (destaque desligado, ver
  // homeCom); o resto segue a ordem. "Continuar assistindo" fica em [0] e
  // "Entre amigos" em [1], entao o destaque e o [2] — a assercao antiga pedia
  // o [0] e abortava aqui antes do #201 tambem.
  assert(fileiras[2].tipo==FILEIRA_DESTAQUE);
  assert(!strcmp(fileiras[2].chave,"catalogo_1"));
  assert(fileiras[nFileiras-2].tipo==FILEIRA_CATALOGOS);
  assert(!strcmp(fileiras[nFileiras-2].titulo,"Streaming"));
  assert(!strcmp(col_folder(fileiras[nFileiras-2].folders[0])->title,"Netflix"));
  assert(!strcmp(fileiras[nFileiras-1].titulo,"Themes"));
  { int tops=0;
    for (int r=0; r<nFileiras; r++)
      if (fileiras[r].tipo==FILEIRA_TOP10) {
        tops++;
        assert(fileiras[r].stackN==3 && fileiras[r].n==1);
      }
    assert(tops==2); }
  // R7 · BUG 0004 (M6): a sincronizacao reabre o grupo que esta aberto (o
  // Back ainda devolve a pilha inteira), mas nunca o que o Back ja fechou.
  { char ch[192] = "";
    int rt = -1;
    testeM6 = 1; filsAplicadas = -1; sincronizarFileiras();
    for (int r = 0; r < nFileiras && rt < 0; r++)
      if (fileiras[r].tipo == FILEIRA_TOP10 && fileiras[r].stackN) rt = r;
    assert(rt >= 0 && fileiras[rt].stackN == 3 && fileiras[rt].n == 1);
    snprintf(ch, sizeof ch, "%s", fileiras[rt].chave);
    focoHero = 0; foco.fileira = rt; foco.coluna = 0;
    m6AbrirGrupo(&fileiras[rt], 0);
    filsAplicadas = -1; sincronizarFileiras();
    rt = -1;
    for (int r = 0; r < nFileiras; r++) if (!strcmp(fileiras[r].chave, ch)) rt = r;
    assert(rt >= 0 && fileiras[rt].grupoAberto == 1 && !fileiras[rt].stackN && fileiras[rt].verTudo);
    focoHero = 0; foco.fileira = rt; foco.coluna = 2;
    assert(m6VoltarGrupo());
    assert(foco.coluna == 0 && fileiras[rt].stackN == 3 && fileiras[rt].n == 1 &&
           !fileiras[rt].grupoAberto && !fileiras[rt].verTudo);
    filsAplicadas = -1; sincronizarFileiras();
    rt = -1;
    for (int r = 0; r < nFileiras; r++) if (!strcmp(fileiras[r].chave, ch)) rt = r;
    assert(rt >= 0 && fileiras[rt].stackN == 3 && fileiras[rt].n == 1 &&
           !fileiras[rt].grupoAberto && !fileiras[rt].verTudo);
    testeM6 = 0; filsAplicadas = -1; sincronizarFileiras(); }
  // #366: o primeiro do Top 10 visto. desenhaPilha andava em ini+k.
  { int r, k; Fileira *top = NULL;
    for (int i = 0; i < 48; i++) {
      snprintf(itensTeste[i].imdb, sizeof itensTeste[i].imdb, "tt%07d", i);
      snprintf(itensTeste[i].tipo, sizeof itensTeste[i].tipo, "movie");
    }
    cat_historico_definir_id(itensTeste[fils[6].ini + 1].imdb, "movie", 1);
    for (int i = 0; i < fils[8].n; i++)
      cat_historico_definir_id(itensTeste[fils[8].ini + i].imdb, "movie", 1);
    ocultarVistos = 1;
    cat_definir_tudo(itensTeste, 48, fils, 16); filsAplicadas = -1; sincronizarFileiras();
    for (r = 0; r < nFileiras; r++)
      if (fileiras[r].tipo == FILEIRA_TOP10 && !strcmp(fileiras[r].chave, fils[6].chave)) top = &fileiras[r];
    assert(top && top->stackN == 2 && top->usaItens);
    assert(cat_visto(cat_item(top->ini + 1)));
    { Fileira numerals = *top;
      numerals.tipo = FILEIRA_TOP10_NUM; numerals.n = top->stackN;
      assert(fileiraRanking(&numerals, 0) == 1);
      assert(fileiraRanking(&numerals, 1) == 3);
    }
    for (k = 0; k < top->stackN && k < 6; k++) assert(!cat_visto(cat_item(fileiraItemIndice(top, k))));
    for (r = 0; r < nFileiras; r++)
      if (!strcmp(fileiras[r].chave, fils[8].chave))
        assert(!fileiras[r].n && !fileiras[r].verTudo);
    for (int i = 0; i < fils[6].n; i++)
      cat_historico_definir_id(itensTeste[fils[6].ini + i].imdb, "movie", 1);
    filsAplicadas = -1; sincronizarFileiras();
    top = NULL;
    for (r = 0; r < nFileiras; r++)
      if (!strcmp(fileiras[r].chave, fils[6].chave)) top = &fileiras[r];
    assert(top && !top->n && !top->stackN && !top->verTudo); }
  for (int i=8; i<16; i++) {
    int encontrado=0;
    for (int r=0; r<nFileiras; r++)
      if (!strcmp(fileiras[r].chave, fils[i].chave)) encontrado=1;
    assert(encontrado);
  }
  fileiras[9].n=3;fileiras[9].stackN=0;fileiras[9].verTudo=1;
  for(int i=0;i<nFileiras;i++)assert(strcmp(fileiras[i].titulo,"Seus catálogos"));
  snprintf(fils[15].chave,sizeof fils[15].chave,"social_activity");
  colunasAmigos = 3;
  fils[15].base[0]=fils[15].catId[0]=0;
  cat_definir_tudo(itensTeste,48,fils,16);sincronizarFileiras();
  int sociais=0;
  for(int i=0;i<nFileiras;i++)if(fileiras[i].tipo==FILEIRA_SOCIAL){
    sociais++;assert(fileiras[i].ini==45 && fileiras[i].n==3);
  }
  assert(sociais==1); // dados reais substituem vazio, nunca duplicam a fileira
  colunasAmigos = 1;
  assert(fileiras[9].stackN==0 && fileiras[9].n==3 && fileiras[9].verTudo);

  // O destaque continua mostrando uma terceira alternativa quando a primeira
  // fonte entrega só dois títulos: o item extra vem de um catálogo já carregado
  // e mantém seu índice real, sem fallback de arte de outro título.
  { CatFileira curtas[2] = {0};
    snprintf(curtas[0].chave, sizeof curtas[0].chave, "curated_movies");
    snprintf(curtas[0].titulo, sizeof curtas[0].titulo, "Destaques");
    snprintf(curtas[0].base, sizeof curtas[0].base, "https://example.invalid/addon");
    snprintf(curtas[0].tipo, sizeof curtas[0].tipo, "movie");
    snprintf(curtas[0].catId, sizeof curtas[0].catId, "curated");
    curtas[0].ini = 0; curtas[0].n = 2;
    snprintf(curtas[1].chave, sizeof curtas[1].chave, "more_movies");
    snprintf(curtas[1].titulo, sizeof curtas[1].titulo, "Mais filmes");
    snprintf(curtas[1].base, sizeof curtas[1].base, "https://example.invalid/addon");
    snprintf(curtas[1].tipo, sizeof curtas[1].tipo, "movie");
    snprintf(curtas[1].catId, sizeof curtas[1].catId, "more");
    curtas[1].ini = 2; curtas[1].n = 2;
    cat_definir_tudo(itensTeste, 4, curtas, 2);
    sincronizarFileiras();
    { int destaque = -1;
      for (int r = 0; r < nFileiras; r++)
        if (fileiras[r].tipo == FILEIRA_DESTAQUE) { destaque = r; break; }
      assert(destaque >= 0);
      assert(fileiras[destaque].n == 3);
      assert(fileiraItemIndice(&fileiras[destaque], 0) == 0);
      assert(fileiraItemIndice(&fileiras[destaque], 1) == 1);
      assert(fileiraItemIndice(&fileiras[destaque], 2) == 2);
    }
  }

  // Arte de outro titulo nunca e fallback silencioso, mesmo quando o indice
  // esta alem do acervo local. Sem catalogo, os vetores locais continuam
  // disponiveis apenas na mesma posicao.
  snprintf(itensTeste[0].poster,sizeof itensTeste[0].poster,"own-poster.jpg");
  snprintf(itensTeste[0].backdrop,sizeof itensTeste[0].backdrop,"own-backdrop.jpg");
  snprintf(itensTeste[1].poster,sizeof itensTeste[1].poster,"other-poster.jpg");
  nBd=2; nPst=1;
  snprintf(bd[0],sizeof bd[0],"fallback-0.jpg");
  snprintf(bd[1],sizeof bd[1],"fallback-1.jpg");
  snprintf(pst[0],sizeof pst[0],"fallback-poster-0.jpg");
  cat_definir_tudo(itensTeste,48,NULL,0);
  assert(!strcmp(arte_por_identidade(0,0),"own-poster.jpg"));
  assert(!strcmp(arte_por_identidade(0,1),"own-backdrop.jpg"));
  assert(!strcmp(arte_por_identidade(1,0),"other-poster.jpg"));
  assert(arte_por_identidade(999,0)==NULL);

  // Ranked rows keep portrait artwork and geometry with landscape posters on.
  {
    Fileira saved = fileiras[0];
    int savedRows = nFileiras, savedFocus = foco.fileira;
    int savedHero = testeHero;
    nFileiras = 1; foco.fileira = 0; testeHero = 0;
    for (int t = 0; t < 2; t++) {
      fileiras[0] = (Fileira){.tipo = t ? FILEIRA_TOP10 : FILEIRA_TOP10_NUM,
                              .ini = 0, .n = 1, .escala = 1.0f};
      float w = larguraFil(0), h = alturaFil(0);
      for (testeDeitados = 0; testeDeitados <= 1; testeDeitados++) {
        assert(!strcmp(dinArteDaCor(), "own-poster.jpg"));
        assert(larguraFil(0) == w && alturaFil(0) == h);
      }
    }
    testeDeitados = 0;
    fileiras[0] = saved; nFileiras = savedRows;
    foco.fileira = savedFocus; testeHero = savedHero;
  }

  // A integracao de segunda ordem retargeta sem overshoot, e reduced motion
  // pode saltar ao destino sem deixar velocidade residual.
  { float x=0, v=0;
    for (int i=0; i<60; i++) {
      x=anim_mola2(&v,x,1.0f,0.016f,NV_MOLA2_SCROLL);
      assert(x>=0.0f && x<=1.0f);
    }
    x=anim_mola2(&v,x,0.0f,0.016f,NV_MOLA2_SCROLL);
    assert(x>=0.0f && x<=1.0f);
    x=anim_mola2_reduzida(&v,x,0.35f,0.016f,NV_MOLA2_SCROLL,1);
    assert(x==0.35f && v==0.0f);
  }
  assert(NV_HERO_FADE_MS>=180.0f && NV_HERO_FADE_MS<=250.0f);

  // --- #103: o cartaz EM FOCO cabe inteiro, tambem no fim da fileira -------
  //
  // O relato veio com foto: fileira de 12 titulos, foco no 11o, e o cartao
  // aberto passando por baixo da borda direita da tela ("part of the focused
  // tile is cut off"). A causa estava no alvo da rolagem — ele media o cartao
  // EM REPOUSO e somava so metade da escala de foco, entao nem a abertura 16:9
  // nem o anel de 4 px entravam na conta.
  //
  // A asserção refaz, a partir do alvo, a MESMA conta que o desenho faz para
  // achar a borda direita do cartao focado; e a unica forma de o teste falhar
  // pelo motivo certo se alguem mexer num dos dois lados sozinho.
  {
    fileiras[0].tipo = FILEIRA_NORMAL;
    fileiras[0].n = 12;
    fileiras[0].stackN = 0;
    fileiras[0].verTudo = 0;
    fileiras[0].escala = 1.0f;
    if (nFileiras < 1) nFileiras = 1;

    const float lw    = larguraFil(0);
    const float passo = passoFil(0);
    const float esc   = 1.0f + escalaDe(FILEIRA_NORMAL);
    // Desde 585a043b5 (foco unico da 2.1) o cartao da Home nao tem anel por
    // fora: a sobra e so a escala e a abertura.
    const float anel  = 0.0f;
    const float limite = NV_TELA_W - NV_HOME_SAFE_RIGHT;

    // As duas maneiras de o cartao ficar maior que a caixa em repouso: so a
    // escala de foco (abre 0) e a abertura em repouso ja completa (abre 1).
    for (int k = 0; k < 2; k++) {
      float abre = (float)k;
      for (int col = 0; col < fileiras[0].n; col++) {
        float sx = alvoScrollFil(0, col, 0.0f, abre);
        float w  = lw * esc
                 + (alturaFil(0) * esc * NV_EXP_ASPECTO - lw * esc) * abre;
        float cx = ajustes_conteudo_x() + (float)col * passo - sx
                 + lw * 0.5f + (w - lw * esc) * 0.5f;
        // Meio pixel de tolerancia: o alvo e float e o corte e visual.
        assert(cx + w * 0.5f + anel <= limite + 0.5f);
        // E nada some pela esquerda: a caixa em repouso do cartao focado nunca
        // comeca antes da margem de conteudo.
        assert(ajustes_conteudo_x() + (float)col * passo - sx >= -0.5f);
      }
    }
    // A primeira coluna nao rola: a fileira comeca onde sempre comecou.
    assert(alvoScrollFil(0, 0, 0.0f, 0.0f) == 0.0f);
    assert(alvoScrollFil(0, 0, 0.0f, 1.0f) == 0.0f);
    // E o ULTIMO cartaz, que e o da foto, exige rolagem MAIOR que a que a
    // conta antiga (so meia escala de foco) produzia.
    { int ult = fileiras[0].n - 1;
      float antigo = (float)ult * passo + lw
                   + lw * escalaDe(FILEIRA_NORMAL) * 0.5f
                   - (NV_TELA_W - ajustes_conteudo_x() - NV_HOME_SAFE_RIGHT);
      assert(alvoScrollFil(0, ult, 0.0f, 1.0f) > antigo + 1.0f); }

    // AS TRES PARCELAS, cada uma cobrada sozinha — sem isto, uma delas pode
    // sumir e o teste acima continuar verde porque as outras duas sobram.
    //
    // A parcela da ABERTURA e a que mais cresce e a que menos aparece nesta
    // execucao: com os ajustes de fabrica "Pôsteres horizontais" esta LIGADO,
    // o cartaz ja mede 16:9 (318x183 medidos aqui) e abrir quase nao o
    // aumenta. Quem relatou o #103 tem a opcao desligada — cartaz 2:3 — e ai
    // o aberto mede altura*16/9 contra a largura em pe: o pulo e de centenas
    // de pixels, e era ele que faltava. A asserção compara com a formula do
    // desenho para valer nas duas configuracoes.
    assert(sobraDireitaFoco(0, 1.0f) > sobraDireitaFoco(0, 0.0f));
    { float e = 1.0f + escalaDe(FILEIRA_NORMAL);
      float abertura = alturaFil(0) * e * NV_EXP_ASPECTO - lw * e;
      assert(fabsf(sobraDireitaFoco(0, 1.0f) - sobraDireitaFoco(0, 0.0f)
                   - abertura) < 0.01f); }
    // Sem a abertura, a sobra e so meia escala de foco (sem anel desde 585a043b5).
    assert(fabsf(sobraDireitaFoco(0, 0.0f) - lw * escalaDe(FILEIRA_NORMAL) * 0.5f) < 0.01f);
  }

  // "Mostrar genero no destaque": o card editorial sem logo desenha nome +
  // genero; desligado, so o nome (a arte e o logo ficam, o genero sai).
  { CatItem it = {0}; int ligado, desligado;
    snprintf(it.titulo, sizeof it.titulo, "Titulo");
    snprintf(it.genero, sizeof it.genero, "Terror");
    snprintf(it.tipo, sizeof it.tipo, "movie");
    nTxtDesenhado = 0; testeGenero = 1;
    desenhaEditorialCard(&it, FILEIRA_DESTAQUE, 0, 0, 640, 360, 8);
    ligado = nTxtDesenhado;
    nTxtDesenhado = 0; testeGenero = 0;
    desenhaEditorialCard(&it, FILEIRA_DESTAQUE, 0, 0, 640, 360, 8);
    desligado = nTxtDesenhado;
    assert(ligado == desligado + 1);
    // Sem gênero, a linha de baixo inteira sai. XbYhu não usa selo IMDb
    // e BdW3F/gsxtH também dispensam a classificação na Dinâmica.
    snprintf(it.classificacao, sizeof it.classificacao, "16");
    nBadge = 0; desenhaEditorialCard(&it, FILEIRA_DESTAQUE, 0, 0, 640, 360, 8);
    assert(nBadge == 0);
    testeImdb = 75;
    for (int lay = HOME_LAYOUT_PADRAO; lay <= HOME_LAYOUT_DINAMICA; lay++) {
      homeCom(lay, 1);
      nBadge = 0; desenhaEditorialCard(&it, FILEIRA_DESTAQUE, 0, 0, 640, 360, 8);
      assert(nBadge == 0);
      testeGenero = 1;
      nBadge = 0; desenhaEditorialCard(&it, FILEIRA_DESTAQUE, 0, 0, 640, 360, 8);
      assert(nBadge == (lay == HOME_LAYOUT_DINAMICA ? 0 : 1));
      testeGenero = 0;
    }
    testeImdb = 0; homeCom(HOME_LAYOUT_MODERNA, 1);
    // So o destaque: COLECAO/SERVICO/SOCIAL mantem genero e selo.
    TipoFileira outras[] = { FILEIRA_COLECAO, FILEIRA_SERVICO, FILEIRA_SOCIAL };
    for (int k = 0; k < 3; k++) {
      int on, onB, off, offB;
      testeGenero = 1; nTxtDesenhado = 0; nBadge = 0;
      desenhaEditorialCard(&it, outras[k], 0, 0, 640, 360, 8);
      on = nTxtDesenhado; onB = nBadge;
      testeGenero = 0; nTxtDesenhado = 0; nBadge = 0;
      desenhaEditorialCard(&it, outras[k], 0, 0, 640, 360, 8);
      off = nTxtDesenhado; offB = nBadge;
      assert(on == off && onB == offB && onB == 1);
    }
    testeGenero = 1; }

  // O mesmo ajuste no POSTER P/M/G: desligado, sem sinopse nem linha de
  // genero (so arte e logo/nome); ligado, tudo como sempre.
  { CatItem it = {0}; float fatores[3] = { 0.8f, 1.0f, 1.25f };
    snprintf(it.titulo, sizeof it.titulo, "Titulo");
    snprintf(it.genero, sizeof it.genero, "Terror");
    snprintf(it.sinopse, sizeof it.sinopse, "Uma sinopse.");
    for (int k = 0; k < 3; k++) {
      int on, onS, off, offS;
      testeGenero = 1; stageTextDraws = 0; nSinopse = 0;
      desenhaPosterGrande(&it, NULL, 0, 0, 480, 640, 8, 1.0f, fatores[k]);
      on = stageTextDraws; onS = nSinopse;
      testeGenero = 0; stageTextDraws = 0; nSinopse = 0;
      desenhaPosterGrande(&it, NULL, 0, 0, 480, 640, 8, 1.0f, fatores[k]);
      off = stageTextDraws; offS = nSinopse;
      assert(onS == 1 && offS == 0 && on == off + 1);
    }
    testeGenero = 1; }

  // FUNDO DA DINAMICA (#205): cinza e cor fixa nao mudam com o foco; o
  // imersivo fica numa faixa estreita de L e nao retinge a cada passo.
  {
    struct { const char *url; float rgb[3]; } arte[5] = {
      { "t://amarelo", { 1.00f, 0.90f, 0.10f } },   // amarelo vivo
      { "t://escuro",  { 0.05f, 0.05f, 0.12f } },   // capa escura
      { "t://vermelho",{ 0.90f, 0.08f, 0.10f } },
      { "t://azul",    { 0.10f, 0.25f, 0.95f } },
      { "t://branco",  { 0.97f, 0.97f, 0.95f } },   // cartaz branco
    };
    float maxD[3] = { 0, 0, 0 };
    for (int i = 0; i < 5; i++) {
      CorvivaPaleta pal; memset(&pal, 0, sizeof pal);
      pal.ok = 1; memcpy(pal.acento, arte[i].rgb, sizeof pal.acento);
      corviva_anotar(arte[i].url, &pal);
    }
    for (int modo = 0; modo < 3; modo++) {
      float cor[5][3], ls[5], lmin = 9, lmax = -9, spread = 0;
      testeFundoDin = modo;
      dinUlt = 0; dinArteVista[0] = dinArteAssentada[0] = 0; dinVistaDesde = 0;
      memcpy(dinCor, DIN_CINZA, sizeof dinCor); memcpy(dinAlvo, DIN_CINZA, sizeof dinAlvo);
      dinQueda = dinQuedaAlvo = 1.0f;
      Uint32 t = 1000;
      for (int i = 0; i < 5; i++) {
        for (int f = 0; f < 240; f++) { t += 16; dinPasso(t, arte[i].url); }   // ~3,8 s: assenta
        memcpy(cor[i], dinCor, sizeof cor[i]);
        float lab[3]; corviva_srgb_para_oklab(cor[i], lab); ls[i] = lab[0];
        if (ls[i] < lmin) lmin = ls[i];
        if (ls[i] > lmax) lmax = ls[i];
        for (int k = 0; k < 3; k++) {
          float d = fabsf(cor[i][k] - cor[0][k]);
          if (d > spread) spread = d;
        }
      }
      printf("fundo din modo %d: dL=%.4f spread_rgb=%.4f\n", modo, lmax - lmin, spread);
      if (modo != DIN_FUNDO_IMERSIVO) {
        assert(spread < 1e-4f);            // identico em todos os titulos
        if (modo == DIN_FUNDO_CINZA)
          assert(fabsf(cor[0][0] - 28 / 255.0f) < 1e-3f && fabsf(cor[0][2] - 30 / 255.0f) < 1e-3f);
        assert(dinQueda > 0.999f);          // liso, sem degrade
      } else {
        assert(spread > 0.002f);            // acompanha a arte (controle: o teste enxerga cor)
        assert(lmax - lmin < 0.06f);        // faixa estreita de brilho
        assert(lmax < 0.30f && lmin > 0.14f);
        for (int i = 0; i < 5; i++) {       // croma com teto
          float lab[3]; corviva_srgb_para_oklab(cor[i], lab);
          assert(sqrtf(lab[1] * lab[1] + lab[2] * lab[2]) < 0.05f);
        }
        (void)maxD;
      }
    }
    // ROLAGEM RAPIDA no imersivo: a cada 100 ms outro titulo; ninguem assenta, a cor nao retinge.
    {
      testeFundoDin = DIN_FUNDO_IMERSIVO;
      dinUlt = 0; dinArteVista[0] = dinArteAssentada[0] = 0; dinVistaDesde = 0;
      Uint32 t = 1000;
      for (int f = 0; f < 120; f++) { t += 16; dinPasso(t, arte[0].url); }
      char primeira[512]; snprintf(primeira, sizeof primeira, "%s", dinArteAssentada);
      assert(!strcmp(primeira, arte[0].url));
      int retintou = 0;
      for (int passo = 0; passo < 30; passo++) {          // 3 s, um titulo a cada ~100 ms
        for (int f = 0; f < 6; f++) { t += 16; dinPasso(t, arte[1 + passo % 4].url); }
        if (strcmp(dinArteAssentada, primeira)) retintou++;
      }
      printf("fundo din rolagem rapida: retingiu %d vezes em 30 passos\n", retintou);
      assert(retintou == 0);
      for (int f = 0; f < 40; f++) { t += 16; dinPasso(t, arte[3].url); }   // para: >= 400 ms
      assert(!strcmp(dinArteAssentada, arte[3].url));
    }
    testeFundoDin = 0;
    // CONTRASTE: texto branco sobre o fundo mais claro dos tres modos fica legivel (>= 7:1).
    {
      float pior = 99.0f;
      for (int modo = 0; modo < 3; modo++) {
        testeFundoDin = modo; dinUlt = 0;
        dinArteVista[0] = dinArteAssentada[0] = 0;
        Uint32 t = 1000;
        for (int i = 0; i < 5; i++)
          for (int f = 0; f < 240; f++) {
            t += 16; dinPasso(t, arte[i].url);
            float lin[3];
            for (int k = 0; k < 3; k++) {
              float c = dinCor[k];
              lin[k] = c <= 0.04045f ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
            }
            float y = 0.2126f * lin[0] + 0.7152f * lin[1] + 0.0722f * lin[2];
            float ct = corviva_contraste_y(1.0f, y);
            if (ct < pior) pior = ct;
          }
      }
      printf("fundo din pior contraste do texto branco: %.2f:1\n", pior);
      assert(pior >= 7.0f);
      testeFundoDin = 0;
    }
  }

  // FLUXO 01 · M6 (Moderna/Padrao na TV): tipo efetivo, grupo do ranking e
  // aviso de fim dentro da margem segura.
  {
    testeM6 = 1; testeLayout = HOME_LAYOUT_MODERNA;
    assert(m6_ativo());
    assert(m6TipoEfetivo(FILEIRA_PALCO) == FILEIRA_POSTER);
    assert(m6TipoEfetivo(FILEIRA_FICHA) == FILEIRA_POSTER);
    assert(m6TipoEfetivo(FILEIRA_HEROI) == FILEIRA_POSTER);
    assert(m6TipoEfetivo(FILEIRA_HEROI_DIVIDIDO) == FILEIRA_POSTER);
    assert(m6TipoEfetivo(FILEIRA_TOP10) == FILEIRA_TOP10);
    assert(m6TipoEfetivo(FILEIRA_DESTAQUE_QUADRADO) == FILEIRA_DESTAQUE_QUADRADO);

    // hSVrI: o OK no grupo "4–6" abre so os titulos 4, 5 e 6, numerados.
    for (int usa = 0; usa <= 1; usa++) {
      Fileira g = {.tipo = FILEIRA_TOP10, .ini = 0, .stackN = 9, .n = 3, .escala = 1.0f};
      g.usaItens = usa;
      for (int c = 0; c < 9; c++) g.itens[c] = c;
      m6AbrirGrupo(&g, 3);
      assert(g.n == 3 && !g.stackN && g.verTudo && g.grupoAberto == 4 && g.usaItens);
      for (int c = 0; c < 3; c++) {
        assert(fileiraItemIndice(&g, c) == 3 + c);
        const CatItem *it = cat_item(3 + c);
        assert(fileiraRanking(&g, c) == (it && it->ranking > 0 ? it->ranking : 4 + c));
      }
      Fileira u = {.tipo = FILEIRA_TOP10, .ini = 0, .stackN = 10, .n = 4, .usaItens = 1};
      for (int c = 0; c < 10; c++) u.itens[c] = c;
      m6AbrirGrupo(&u, 9);
      assert(u.n == 1 && u.itens[0] == 9 && u.grupoAberto == 10);
    }

    // Aviso de fim: com o foco na ultima fileira, o caminho termina em y <= 1032.
    static const TipoFileira tipos[] = {
      FILEIRA_NORMAL, FILEIRA_POSTER, FILEIRA_POSTER_GRANDE, FILEIRA_TOP10_NUM,
      FILEIRA_DESTAQUE, FILEIRA_DESTAQUE_QUADRADO, FILEIRA_LARGA, FILEIRA_REDONDA,
    };
    nFileiras = 2; focoHero = 0; cortadasPeloLimite = 1;
    foco.fileira = 1;
    fileiras[0] = (Fileira){.tipo = FILEIRA_POSTER, .n = 6, .escala = 1.0f};
    int subiu = 0;
    for (size_t k = 0; k < sizeof tipos / sizeof tipos[0]; k++) {
      fileiras[1] = (Fileira){.tipo = tipos[k], .n = 6, .escala = 1.0f};
      const M6Medida *m = m6_medida(m6EstiloFil(1));
      float sobe = m6SobeFim();
      m6SubidaAviso = sobe;
      char aviso[160];
      float hAviso = m6_aviso_altura(m6AvisoFimTexto(aviso, sizeof aviso, 1), M6_AVISO_CAMINHO);
      float fim = M6_CAB_Y + M6_CARTAO_DY + m->h + M6_AVISO_DY + hAviso - sobe;
      assert(sobe >= 0.0f && fim <= M6_SEGURO_Y + 0.01f);
      assert(fabsf(corteFileiras() - (M6_CORTE_Y - sobe)) < 0.01f);
      // A fileira em foco, subida, continua inteira (alfaFileiraHome com o
      // topo deslocado pelo mesmo m6SobeFim).
      float yFoco = topoFileiras() - sobe;
      assert(alfaFileiraHome(1, yFoco, topoFileiras(), corteFileiras()) == 1.0f);
      if (tipos[k] == FILEIRA_DESTAQUE_QUADRADO) {
        assert(sobe > 0.0f && yFoco < M6_CAB_Y - 80.0f);
        float normal = HOME_CAB_H + alturaTotalFil(0) + fileiraGap();
        int colunas[] = {6, 6};
        focus_iniciar(&foco, 2, colunas);
        scrollY = velY = m6SubidaAviso = 0;
        for (int volta = 0; volta <= 1; volta++) {
          assert(focus_mover(&foco, 0, volta ? -1 : 1));
          assert(foco.fileira == (volta ? 0 : 1));
          float alvo = (volta ? 0 : normal) + m6SobeFim();
          int intermediario = 0;
          for (int q = 0; q < 180; q++) {
            scrollY = homeScrollYPasso(alvo, 1.0f / 120, 0, m6SobeFim());
            float extra = fmaxf(0, scrollY - normal);
            if (extra > 1 && extra < sobe - 1) intermediario++;
            float base = m6BaseCopia(topoFileiras(), 0, 0);
            assert(fabsf(base + NV_SP_BLOCKS - (M6_CAB_Y - extra)) < .01f);
            assert(fabsf(corteFileiras() - (M6_CORTE_Y - extra)) < .01f);
            assert(m6BaseCopia(M6_DIN_TOPO_HERO, -30, 1) == M6_DIN_TOPO_HERO - 30 - NV_SP_BLOCKS);
          }
          assert(intermediario && fabsf(scrollY - alvo) < .01f);
        }
        foco.fileira = 1;
        scrollY = velY = 0;
        subiu = 1;
      }
    }
    assert(subiu);
    m6SubidaAviso = 0;

    // Margem segura com a ALTURA MEDIDA e sem folga. O caminho do aviso em
    // Inter Display Medium 16 tem caixa de 20 px: com o Poster na ultima
    // fileira o aviso comecava em y 977 e terminava em 1033; a pilha sobe 1.
    testeTxtH[TXT_M6_CAP] = 20; testeTxtH[TXT_M6_CORPO] = 26;
    {
      char aviso[160];
      float hA = m6_aviso_altura(m6AvisoFimTexto(aviso, sizeof aviso, 1), M6_AVISO_CAMINHO);
      assert(hA == 56.0f);
      assert(m6_aviso_altura(NULL, NULL) == M6_AVISO_H);   // nada medido: o piso nominal
      // O passo da rolagem chama com a escala da interface ativa (0,85 na TV):
      // a medida e a da camada 1:1 em que o aviso se desenha, e a escala de
      // quem chamou volta intacta.
      testeTxtDhCamada = 6;
      gfx_escala_sair(0.85f);
      assert(m6_aviso_altura(m6AvisoFimTexto(aviso, sizeof aviso, 1), M6_AVISO_CAMINHO) == hA);
      assert(gfx_escala() == 0.85f);
      gfx_escala_sair(1.0f);
      testeTxtDhCamada = 0;
      fileiras[1] = (Fileira){.tipo = FILEIRA_POSTER, .n = 6, .escala = 1.0f};
      const M6Medida *m = m6_medida(m6EstiloFil(1));
      float yAviso = M6_CAB_Y + M6_CARTAO_DY + m->h + M6_AVISO_DY - m6SobeFim();
      assert(m6SobeFim() > 0.0f && yAviso + hA <= M6_SEGURO_Y);
      // O desenho: base em 1032 desenha; 1032,2 (antes aceito pela folga) nao.
      stageTextDraws = 0; m6_aviso_fim(M6_SEGURO_Y - hA, aviso, M6_AVISO_CAMINHO, 1.0f);
      assert(stageTextDraws == 2);
      // A mola assenta a 1e-4 px do alvo (976,000122 no p4v0gL): ainda desenha.
      stageTextDraws = 0; m6_aviso_fim(M6_SEGURO_Y - hA + 0.000122f, aviso, M6_AVISO_CAMINHO, 1.0f);
      assert(stageTextDraws == 2);
      stageTextDraws = 0; m6_aviso_fim(M6_SEGURO_Y - hA + 0.2f, aviso, M6_AVISO_CAMINHO, 1.0f);
      assert(stageTextDraws == 0);
      // Escala de rasterizacao 720p (1280/1920): o canto do texto encaixa numa
      // grade de 1,5. Com o aviso em 976 a base de layout e 1032, mas o caminho
      // em 1012 encaixa em 1012,5 e o texto iria a 1032,5: nao desenha.
      testeRaster = 1280.0f / 1920.0f;
      stageTextDraws = 0; m6_aviso_fim(M6_SEGURO_Y - hA, aviso, M6_AVISO_CAMINHO, 1.0f);
      assert(stageTextDraws == 0);
      // A pilha sobe ate a base DESENHADA caber, e o aviso desenha em repouso.
      float sobe720 = m6SobeFim(), yA720 = M6_CAB_Y + M6_CARTAO_DY + m->h + M6_AVISO_DY - sobe720;
      assert(m6SobeFim() == sobe720 && sobe720 > 1.0f && sobe720 < 3.0f);
      assert(m6_aviso_base(yA720, aviso, M6_AVISO_CAMINHO) <= M6_SEGURO_Y);
      stageTextDraws = 0; testeBaseMax = 0.0f;
      m6_aviso_fim(yA720, aviso, M6_AVISO_CAMINHO, 1.0f);
      assert(stageTextDraws == 2 && testeBaseMax <= M6_SEGURO_Y);
      // Em qualquer quadro da rolagem, em 1080p, 720p e Retina: se desenhou,
      // nenhum texto passa de y 1032.
      static const float grades[] = { 1.0f, 1280.0f / 1920.0f, 2.0f };
      for (size_t gi = 0; gi < sizeof grades / sizeof grades[0]; gi++) {
        testeRaster = grades[gi];
        int desenhou = 0;
        for (int i = 0; i <= 1000; i++) {
          stageTextDraws = 0; testeBaseMax = 0.0f;
          m6_aviso_fim(970.0f + (float)i * 0.01f, aviso, M6_AVISO_CAMINHO, 1.0f);
          if (stageTextDraws) { desenhou = 1; assert(testeBaseMax <= M6_SEGURO_Y + M6_MARGEM_EPS); }
        }
        assert(desenhou);
      }
      testeRaster = 1.0f;
    }
    // Cabecalho seguinte em y 1030 (Tetvd, A3hG4P, bjoPF). O titulo fica 1 px
    // acima do centro da caixa de 34: ty = y + (34 - h)/2 - 1. Uma caixa mais
    // alta que a do Pencil (Atkinson mede 37 em 1080p e 38 em 720p) sobe o
    // minimo para a base DESENHADA caber em 1064, em 1080p, 720p e Retina; com
    // e sem contador, cinza e em pilula. So a caixa do cabecalho fora (y
    // 1030,2: 1064,2) recusa.
    {
      static const float grades[] = { 1.0f, 1280.0f / 1920.0f, 2.0f };
      static const float ys[] = { 1030.0f, 1029.5f, 1030.000122f };
      for (size_t gi = 0; gi < sizeof grades / sizeof grades[0]; gi++)
        for (size_t yi = 0; yi < sizeof ys / sizeof ys[0]; yi++)
          for (int h = 34; h <= 40; h++)
            for (int foc = 0; foc <= 1; foc++)
              for (int cont = 0; cont <= 1; cont++) {
                testeRaster = grades[gi];
                testeTxtH[TXT_M6_TITULO] = h;
                stageTextDraws = 0; testeBaseMax = 0.0f;
                m6_cabecalho(ys[yi], "Top Rated", cont ? "20" : NULL, foc, NULL, 1.0f);
                assert(stageTextDraws == 1 + cont);
                assert(testeBaseMax <= NV_TELA_H - M6_CAB_BORDA + M6_MARGEM_EPS);
                stageTextDraws = 0;
                m6_cabecalho(1030.2f, "Top Rated", cont ? "20" : NULL, foc, NULL, 1.0f);
                assert(stageTextDraws == 0);
              }
      // Quem ja cabe nao se move: Inter (34) em y 1030 fica em ty 1029, em
      // 1080p e em 720p (1029 cai na grade de 1,5).
      for (size_t gi = 0; gi < 2; gi++) {
        testeRaster = grades[gi];
        testeTxtH[TXT_M6_TITULO] = 34;
        stageTextDraws = 0; m6_cabecalho(1030.0f, "Top Rated", NULL, 0, NULL, 1.0f);
        assert(stageTextDraws == 1 && stageGenreRect.y == 1029.0f);
      }
      // Atkinson 38 em 720p: o titulo centrado (1027) encaixaria em 1027,5 e
      // iria a 1065,5; ele sobe para caber e termina ate 1064.
      testeRaster = 1280.0f / 1920.0f;
      testeTxtH[TXT_M6_TITULO] = 38;
      stageTextDraws = 0; testeBaseMax = 0.0f;
      m6_cabecalho(1030.0f, "Top Rated", NULL, 0, NULL, 1.0f);
      assert(stageTextDraws == 1 && stageGenreRect.y < 1027.0f && testeBaseMax <= 1064.0f);
      // A subida tem teto (cabSobe: 8). Uma caixa de 50 a partir de 1021 sobe
      // 7 e cabe; uma de 60 (de 1016, base 1076) precisaria de 12: recusada.
      for (size_t gi = 0; gi < sizeof grades / sizeof grades[0]; gi++) {
        testeRaster = grades[gi];
        testeTxtH[TXT_M6_TITULO] = 50;
        stageTextDraws = 0; testeBaseMax = 0.0f;
        m6_cabecalho(1030.0f, "Top Rated", NULL, 0, NULL, 1.0f);
        assert(stageTextDraws == 1 && testeBaseMax <= 1064.0f + M6_MARGEM_EPS);
        testeTxtH[TXT_M6_TITULO] = 60;
        stageTextDraws = 0; m6_cabecalho(1030.0f, "Top Rated", NULL, 0, NULL, 1.0f);
        assert(stageTextDraws == 0);
      }
      testeRaster = 1.0f;
    }
    // O ano da Linha do tempo (extra) tambem entra na base, em y - 2.
    testeTxtH[TXT_M6_TITULO] = 34;
    stageTextDraws = 0; m6_cabecalho(1030.0f, "Saga", NULL, 0, "2016", 1.0f);
    assert(stageTextDraws == 2);
    // Contador em foco alto (36): o texto centrado na pilula de 31 comeca em
    // y - 1 e termina em y + 35 = 1065, abaixo da pilula. A pilula nao sobe:
    // nao desenha, em nenhuma grade. Com 20 ele fica dentro dela e desenha.
    for (int gi = 0; gi < 3; gi++) {
      testeRaster = gi == 0 ? 1.0f : gi == 1 ? 1280.0f / 1920.0f : 2.0f;
      testeTxtH[TXT_M6_CAP_FORTE] = 36;
      stageTextDraws = 0; m6_cabecalho(1030.0f, "Top Rated", "3 / 20", 1, NULL, 1.0f);
      assert(stageTextDraws == 0);
      testeTxtH[TXT_M6_CAP_FORTE] = 20;
      stageTextDraws = 0; m6_cabecalho(1030.0f, "Top Rated", "3 / 20", 1, NULL, 1.0f);
      assert(stageTextDraws == 2);
    }
    testeRaster = 1.0f;
    // Varredura: em 1080p, 720p e Retina, titulo Inter/Atkinson, contador
    // cinza, em pilula e alto, e o ano da Linha do tempo: se o cabecalho
    // desenhou, nenhum texto passa de NV_TELA_H - M6_CAB_BORDA.
    {
      static const float grades[] = { 1.0f, 1280.0f / 1920.0f, 2.0f };
      static const int alturas[] = { 34, 36, 37, 38, 40, 60 }, contAlt[] = { 20, 36 };
      int desenhou = 0;
      for (size_t gi = 0; gi < sizeof grades / sizeof grades[0]; gi++)
        for (size_t hi = 0; hi < sizeof alturas / sizeof alturas[0]; hi++)
          for (size_t ci = 0; ci < 2; ci++)
            for (int modo = 0; modo < 4; modo++)
              for (int i = 0; i <= 600; i++) {
                testeRaster = grades[gi];
                testeTxtH[TXT_M6_TITULO] = alturas[hi];
                testeTxtH[TXT_M6_CAP_FORTE] = contAlt[ci];
                stageTextDraws = 0; testeBaseMax = 0.0f;
                m6_cabecalho(1024.0f + (float)i * 0.01f, "Top Rated",
                             modo == 1 || modo == 2 ? "3 / 20" : NULL, modo == 2,
                             modo == 3 ? "2016" : NULL, 1.0f);
                if (stageTextDraws) {
                  desenhou = 1;
                  assert(testeBaseMax <= NV_TELA_H - M6_CAB_BORDA + M6_MARGEM_EPS);
                }
              }
      assert(desenhou);
    }
    testeRaster = 1.0f;
    memset(testeTxtH, 0, sizeof testeTxtH);

    // Dica do Farol (issue 48) no M6: a coluna 0 da fileira com temDica e o
    // cartao da dica (faroldica_desenhar), nunca um cartao M6 vazio — com e
    // sem o foco nela.
    {
      nFileiras = 1; focoHero = 0; cortadasPeloLimite = 0;
      fileiras[0] = (Fileira){.tipo = FILEIRA_POSTER, .n = 4, .escala = 1.0f,
                              .temDica = 1, .dicaFocavel = 1};
      memset(animFoco[0], 0, sizeof animFoco[0]);
      const M6Estilo e0 = m6EstiloFil(0);
      for (int fc = 0; fc <= 2; fc += 2) {
        foco.fileira = 0; foco.coluna = fc;
        animFoco[0][fc] = 1.0f;
        M6Cartao k0;
        assert(m6Montar(0, 0, M6_CAB_Y + M6_CARTAO_DY, e0, &k0, NULL));
        nDicaDesenhada = 0; nTesteRects = 0; testeGrava = 1;
        temAncoraFoco = 0; m6TemFoco = 0;
        m6Fileira(0, M6_CAB_Y, M6_CAB_Y + M6_CARTAO_DY, M6_CORTE_Y, 0);
        testeGrava = 0;
        assert(nDicaDesenhada == 1);
        assert(fabsf(dicaRect.x - k0.r.x) < .01f && fabsf(dicaRect.y - k0.r.y) < .01f &&
               fabsf(dicaRect.w - k0.r.w) < .01f && fabsf(dicaRect.h - k0.r.h) < .01f);
        assert(dicaFoco == (fc == 0 ? 1.0f : 0.0f));
        // Nenhum retangulo do cartao M6 (capa, veu, rotulo) dentro da dica.
        for (int i = 0; i < nTesteRects; i++) {
          float cx = testeRects[i].x + testeRects[i].w * 0.5f, cy = testeRects[i].y + testeRects[i].h * 0.5f;
          assert(!(cx > dicaRect.x && cx < dicaRect.x + dicaRect.w &&
                   cy > dicaRect.y && cy < dicaRect.y + dicaRect.h));
        }
        if (fc == 0) assert(temAncoraFoco && !m6TemFoco);   // o foco na dica nao e um cartao M6
        else assert(m6TemFoco && m6Foco.item == cat_item_exato(fileiraItemIndice(&fileiras[0], 2)));
        animFoco[0][fc] = 0.0f;
      }
      fileiras[0] = (Fileira){.tipo = FILEIRA_POSTER, .n = 6, .escala = 1.0f};
      nFileiras = 2; cortadasPeloLimite = 1; foco.fileira = 1; foco.coluna = 0;
    }

    // R7 · BUG 0001: o cartao M6 em foco publica o destino do trailer no
    // cartao (item, retangulo na camada, Pode/Serve) e, com o trailer
    // tocando, abre o furo na capa e atenua a arte; sem trailer, nada muda.
    {
      nFileiras = 1; focoHero = 0; cortadasPeloLimite = 0;
      fileiras[0] = (Fileira){.tipo = FILEIRA_DESTAQUE, .n = 4, .escala = 1.0f};
      memset(animFoco[0], 0, sizeof animFoco[0]);
      foco.fileira = 0; foco.coluna = 1; animFoco[0][1] = 1.0f;
      const M6Estilo ed = m6EstiloFil(0);
      const float cy = M6_CAB_Y + M6_CARTAO_DY;
      M6Cartao kd;
      assert(m6Montar(0, 1, cy, ed, &kd, NULL));
      const GfxRect capa = m6_capa(ed, kd.r, kd.f);
      const GfxRect camada = m6Camada(capa);
      const int idx = fileiraItemIndice(&fileiras[0], 1);
      assert(idx >= 0 && capa.w / capa.h >= NV_CARTAO_TRAILER_ASP);
      for (int toca = 0; toca <= 1; toca++) {
        heroTrailerNoCartao = toca; heroTrailerItem = idx; heroTrailerFade = toca ? 0.75f : 0.0f;
        cartaoTrailerItem = -1; cartaoTrailerPode = cartaoTrailerServe = 0;
        nFuro = 0; arteOpacidade = -1.0f; gfx_opacidade_grupo = 1.0f;
        m6Fileira(0, M6_CAB_Y, cy, M6_CORTE_Y, 0);
        assert(cartaoTrailerItem == idx && cartaoTrailerPode && cartaoTrailerServe);
        assert(fabsf(cartaoTrailerRect.x - camada.x) < .01f && fabsf(cartaoTrailerRect.y - camada.y) < .01f &&
               fabsf(cartaoTrailerRect.w - camada.w) < .01f && fabsf(cartaoTrailerRect.h - camada.h) < .01f);
        assert(gfx_opacidade_grupo == 1.0f);   // o cartao devolve a opacidade
        if (toca) {
          assert(nFuro == 1 && fabsf(furoRect.x - capa.x) < .01f && fabsf(furoRect.y - capa.y) < .01f &&
                 fabsf(furoRect.w - capa.w) < .01f && fabsf(furoRect.h - capa.h) < .01f);
          assert(fabsf(arteOpacidade - 0.25f) < .01f);
        } else assert(nFuro == 0 && arteOpacidade == 1.0f);
      }
      // A pilha do ranking (sem capa unica) nao recebe trailer.
      fileiras[0] = (Fileira){.tipo = FILEIRA_TOP10, .n = 2, .stackN = 6, .usaItens = 1, .escala = 1.0f};
      for (int c = 0; c < 6; c++) fileiras[0].itens[c] = c;
      foco.coluna = 0; animFoco[0][1] = 0.0f; animFoco[0][0] = 1.0f;
      assert(m6EstiloFil(0) == M6_EMPILHADO);
      cartaoTrailerItem = -1; nFuro = 0;
      m6Fileira(0, M6_CAB_Y, cy, M6_CORTE_Y, 0);
      assert(cartaoTrailerItem == -1 && nFuro == 0);
      heroTrailerNoCartao = 0; heroTrailerItem = -1; heroTrailerFade = 0.0f;
      animFoco[0][0] = 0.0f;
    }

    // R7 · BUG 0004: OK abre o grupo "4–6"; o Back devolve a pilha inteira com
    // o foco no cartao do grupo, e a sincronizacao seguinte nao o reabre.
    {
      nFileiras = 1; focoHero = 0;
      fileiras[0] = (Fileira){.tipo = FILEIRA_TOP10, .n = 3, .stackN = 9, .usaItens = 1, .escala = 1.0f};
      for (int c = 0; c < 9; c++) fileiras[0].itens[c] = 20 + c;
      foco.fileira = 0; foco.coluna = 1; foco.nColunas[0] = 3;
      m6AbrirGrupo(&fileiras[0], foco.coluna * 3);
      foco.coluna = 0; foco.nColunas[0] = fileiras[0].n + 1;
      assert(fileiras[0].grupoAberto == 4 && fileiras[0].n == 3 && fileiras[0].itens[0] == 23);
      assert(m6VoltarGrupo());   // o Back de home_evento_, antes do topo/sair
      assert(!focoHero && foco.fileira == 0 && foco.coluna == 1);
      assert(foco.colunaLembrada[0] == 1 && foco.nColunas[0] == 3);
      assert(fileiras[0].stackN == 9 && fileiras[0].n == 3 && fileiras[0].usaItens &&
             !fileiras[0].verTudo && !fileiras[0].grupoAberto);
      for (int c = 0; c < 9; c++) assert(fileiras[0].itens[c] == 20 + c);
      // Um segundo Back ja nao e do grupo: segue o caminho de sempre.
      assert(!m6VoltarGrupo() && m6FecharGrupo(&fileiras[0]) == -1);
      // A pilha sem itens proprios (ini contiguo) tambem volta inteira.
      fileiras[0] = (Fileira){.tipo = FILEIRA_TOP10, .ini = 5, .n = 4, .stackN = 10, .escala = 1.0f};
      m6AbrirGrupo(&fileiras[0], 9);
      assert(fileiras[0].n == 1 && fileiras[0].itens[0] == 14);
      assert(m6FecharGrupo(&fileiras[0]) == 3);
      assert(fileiras[0].stackN == 10 && fileiras[0].n == 4 && !fileiras[0].usaItens &&
             fileiraItemIndice(&fileiras[0], 9) == 14);
    }

    // R7 · BUG 0002: o Hero M6 obedece a cada ajuste do destaque; com todos
    // ligados (fabrica) a linha e a de sempre, byte a byte.
    {
      CatItem hi;
      memset(&hi, 0, sizeof hi);
      snprintf(hi.genero, sizeof hi.genero, "Movie \xc2\xb7 Drama");
      snprintf(hi.meta, sizeof hi.meta, "2023  \xc2\xb7  1 h 46");
      snprintf(hi.sinopse, sizeof hi.sinopse, "Sinopse.");
      hi.nota = 78;
      char meta[384];
      M6Hero h;
      m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(!strcmp(meta, "Movie \xc2\xb7 Drama \xc2\xb7 2023  \xc2\xb7  1 h 46"));
      assert(h.sinopse == hi.sinopse && !h.semNota && h.item == &hi);
      testeGenero = 0; m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(!strcmp(meta, "2023  \xc2\xb7  1 h 46")); testeGenero = 1;
      testeAno = 0; m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(!strcmp(meta, "Movie \xc2\xb7 Drama \xc2\xb7 1 h 46")); testeAno = 1;
      testeDuracao = 0; m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(!strcmp(meta, "Movie \xc2\xb7 Drama \xc2\xb7 2023")); testeDuracao = 1;
      testeAno = testeDuracao = 0; m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(!strcmp(meta, "Movie \xc2\xb7 Drama")); testeAno = testeDuracao = 1;
      testeSinopse = 0; m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(h.sinopse == NULL && !h.semNota); testeSinopse = 1;
      testeNotas = 0; m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(h.semNota && h.sinopse == hi.sinopse);
      // O selo IMDb (57x23 na linha dele) sai so com as notas ligadas.
      for (int nota = 0; nota <= 1; nota++) {
        testeNotas = nota; m6HeroTextos(&hi, &h, meta, sizeof meta); h.alfa = 1.0f;
        nTesteRects = 0; testeGrava = 1;
        m6_hero_coluna(&h);
        testeGrava = 0;
        int selos = 0;
        for (int i = 0; i < nTesteRects; i++)
          if (testeRects[i].h == 23.0f && testeRects[i].x == M6_X) selos++;
        assert(selos == nota);
      }
      testeNotas = 1;
      // Sem ano no catalogo (so a duracao): desligar o ano nao a apaga.
      snprintf(hi.meta, sizeof hi.meta, "1 h 46");
      testeAno = 0; m6HeroTextos(&hi, &h, meta, sizeof meta);
      assert(!strcmp(meta, "Movie \xc2\xb7 Drama \xc2\xb7 1 h 46")); testeAno = 1;
    }

    // R7 · BUG 0006: o "Espaco entre fileiras" alarga o vao M6 e nunca o
    // aperta abaixo do da spec; no padrao (1,0), o vao do estilo exato.
    {
      nFileiras = 1;
      fileiras[0] = (Fileira){.tipo = FILEIRA_POSTER, .n = 6, .escala = 1.0f};
      const M6Medida *m = m6_medida(m6EstiloFil(0));
      espacoFil = 1.0f; assert(alturaTotalFil(0) == m->h + m->vaoV);
      espacoFil = 2.0f; assert(fabsf(alturaTotalFil(0) - (m->h + 2.0f * m->vaoV)) < .01f);
      espacoFil = 0.5f; assert(alturaTotalFil(0) == m->h + m->vaoV);
      espacoFil = 1.0f;
    }
    fileiras[0] = (Fileira){.tipo = FILEIRA_POSTER, .n = 6, .escala = 1.0f};
    fileiras[1] = (Fileira){.tipo = FILEIRA_POSTER, .n = 6, .escala = 1.0f};
    nFileiras = 2; cortadasPeloLimite = 1; foco.fileira = 1; foco.coluna = 0;

    foco.fileira = 0;
    assert(m6SobeFim() == 0.0f && corteFileiras() == M6_CORTE_Y);
    cortadasPeloLimite = 0; testeM6 = 0;
    puts("home m6: PASS (palco efetivo, grupo 4-6, aviso de fim e cabecalho na margem medida)");
  }

  homeCom(HOME_LAYOUT_MODERNA, 1);
  testeM6 = 1; testeSocial = 0;
  col_definir_json("{\"collections\":[]}");
  testarM6GrupoRepublicado(itensTeste, 48);
  testarM6FuroTrailer();
  testarM6Tamanhos(itensTeste, 48);
  testarM6RolagemPaisagemGrande();
  testarM6TamanhoColecao();
  // Fluxo00: as medidas são da TV moderna em tela cheia, só na primeira
  // fileira de retomada. As opções do usuário alteram a composição.
  homeCom(HOME_LAYOUT_MODERNA, 1);
  testeM6 = 0;
  nFileiras = 1;
  fileiras[0] = (Fileira){ .tipo = FILEIRA_CONTINUE, .n = 6, .escala = 1.0f };
  assert(retomadaInicialTV());
  assert(fabsf(recuoRetomadaTV() + NV_SHELF_TOP - 712.0f) < 0.1f);
  assert(alturaTotalFil(0) >= alturaFil(0) * (1.0f + HOME_CW_FOCO));
  fileiras[0].escala = 1.25f;
  assert(recuoRetomadaTV() + NV_SHELF_TOP + HOME_CAB_H +
         alturaFil(0) * (1.0f + HOME_CW_FOCO) <= NV_TELA_H - NV_SP_TV_SAFE + 0.1f);
  testeCheio = 0;
  assert(!retomadaInicialTV());
  testeCheio = 1;
  homeCom(HOME_LAYOUT_MODERNA, 0);
  assert(!retomadaInicialTV());
  homeCom(HOME_LAYOUT_DINAMICA, 1);
  assert(!retomadaInicialTV());
  homeCom(HOME_LAYOUT_MODERNA, 1);
  testeM6 = 1;
  assert(!retomadaInicialTV());
  testeM6 = 0;
  fileiras[0].tipo = FILEIRA_POSTER;
  assert(!retomadaInicialTV());
  free(itensTeste);
  puts("home layout: PASS (fallback, colecoes, ordem, ranks, foco, rolagem #103)");
  return 0;
}
