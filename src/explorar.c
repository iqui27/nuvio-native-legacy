// Explorar 2.0: climas na entrada, a "toca do coelho" por titulo.
//
// TRES NIVEIS, um por vez na tela:
//   CLIMAS     o portal (grade C do mockup): 11 climas editoriais, na ordem de
//              afinidade com o que a pessoa viu. OK abre o clima.
//   CLIMA      os titulos de um clima em duas fileiras: o que ela ainda nao viu
//              e o que ja viu. OK num cartaz abre a vizinhanca dele.
//   VIZINHANCA (variacao B): o titulo em foco a esquerda e ate quatro grupos de
//              elo a direita — pessoa, tema, recomendados, amigos —, cada cartaz
//              com o seu "porque". OK num cartaz DESCE: ele vira o foco, e o fio
//              pelo qual ela desceu (a mesma pessoa, o mesmo tema) continua
//              sendo o primeiro grupo. A trilha no alto mostra o caminho; Voltar
//              sobe um degrau. O botao "Abrir título" leva a pagina do titulo.
//
// ENTRADA PELO DETALHE: o circular "Explorar" da pagina do titulo chama
// explorar_abrir_titulo e a toca comeca nele; Voltar no primeiro degrau devolve
// a pagina do titulo (com a grade de climas por baixo).
//
// OS DADOS sao de mapa.c: o retrato local sai na hora (catalogo, sem rede), e o
// TMDB, quando ha chave, completa num fio proprio. Esta tela so copia o retrato
// quando a revisao muda; nada aqui faz rede nem disco.
//
// REMOTO: so D-pad. Esquerda na borda esquerda devolve a barra lateral, como
// nas outras telas; Voltar sobe um nivel (e, no topo, sai).
#include "menu.h"
#include "explorar.h"
#include "focovivo.h"
#include "movfoco.h"
#include "paraagora.h"
#include "mapa.h"
#include "posterprov.h"
#include "catalogo.h"
extern __attribute__((weak)) void farolsinal_uso_limpar_alvo(const CatItem *ci);
#include "idbase.h"
#include "descoberta.h"
#include "tex_cache.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "ajustes.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include "focoprof.h"
#include "farolilha.h"
#include "faroltexto.h"
#include "farolacha.h"
#include "sensemix.h"
#include "farol.h"
#include "nv_tokens.h"
#include "artechega.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { EX_FA_CURTO = 0, EX_FA_NAO_VI = 1, EX_FA_RETOMAR = 2, EX_FA_SURPRESA = 3 };

extern int  farolconsent_deve_perguntar(void) __attribute__((weak));
extern int  perfil_infantil_ativo(void) __attribute__((weak));
extern void farolconsentui_abrir(void) __attribute__((weak));
extern int  farolconsentui_aberto(void) __attribute__((weak));
extern int  farolconsentui_visivel(void) __attribute__((weak));
extern void farolconsentui_evento(const SDL_Event *e) __attribute__((weak));
extern void farolconsentui_atualizar(float dt) __attribute__((weak));
extern void farolconsentui_desenhar(float ox, float oy, float a) __attribute__((weak));
extern void farolconsentui_desenhar_tela(float a) __attribute__((weak));
extern void farolachaui_abrir(int tipo, int maxMin, unsigned semente) __attribute__((weak));
extern void farolachaui_definir_expandido(int ativo) __attribute__((weak));
extern int  farolachaui_evento(const SDL_Event *e, int *pediuVoltar, int *pediuAbrir) __attribute__((weak));
extern void farolachaui_atualizar(float dt, Uint32 agora) __attribute__((weak));
extern void farolachaui_desenhar(float ox, float oy, float alpha, Uint32 agora) __attribute__((weak));
extern int  farolachaui_pediu_voz(void) __attribute__((weak));
extern int  farolachaui_pediu_comparar(int *catIndices, int max) __attribute__((weak));
extern int  farolachaui_consumir_escolha(int *catIdxOut, char *imdbOut, size_t imdbCap,
                                         char *tipoOut, size_t tipoCap) __attribute__((weak));
extern void farolachaui_abrir_mix(int mixTipo, unsigned semente) __attribute__((weak));
extern int  farolachaui_consumir_escolha_ep(int *catIdxOut, char *imdbOut, size_t imdbCap,
                                            char *tipoOut, size_t tipoCap,
                                            int *tempOut, int *epOut) __attribute__((weak));
extern void farolescolhaui_abrir(void) __attribute__((weak));
extern void farolescolhaui_fechar(void) __attribute__((weak));
extern int  farolescolhaui_evento(const SDL_Event *e, int *pediuSair, int *pediuAbrir) __attribute__((weak));
extern void farolescolhaui_atualizar(float dt, Uint32 agora) __attribute__((weak));
extern void farolescolhaui_desenhar(float ox, float oy, float alpha, Uint32 agora) __attribute__((weak));
extern int  farolescolhaui_pediu_fechar(void) __attribute__((weak));
extern int  farolescolhaui_foco(void) __attribute__((weak));
extern int  farolescolhaui_resultado_indice(int i) __attribute__((weak));
extern int  farolvozui_disponivel(void) __attribute__((weak));
extern int  farolvozui_abrir(int voltaFase) __attribute__((weak));
extern int  farolvozui_volta_fase(void) __attribute__((weak));
extern void farolvozui_fechar(void) __attribute__((weak));
// Ganchos fracos da visao sense inline (refs/zmqSv, refs/dTDdm): testes sem
// sensemix.c/farol.c ligados continuam compilando e a visao simplesmente
// fica vazia, como o restante do Sense.
extern void sensepolitica_atual(SensePoliticaSnap *snap) __attribute__((weak));
extern const char *sensemix_titulo_pt(SenseMixTipo tipo) __attribute__((weak));
extern const char *sensemix_tag_fileira(SenseMixTipo tipo) __attribute__((weak));
extern int  sensemix_sortear(SenseMixTipo tipo, unsigned semente,
                             const SensePolitica *p, SenseMixResultado *out) __attribute__((weak));
extern int  sensemix_para_usr_itens(const SenseMixResultado *res,
                                    FarolUsrItem *dst, int cap) __attribute__((weak));
extern int  farol_fileira_usuario_criar_estrito(const char *titulo, const char *mixTag,
                                                const FarolUsrItem *itens, int n,
                                                char *chaveOut, size_t chaveCap,
                                                int *jaExistiaOut) __attribute__((weak));
extern int  farolvozui_ativo(void) __attribute__((weak));
extern void farolvozui_evento(const SDL_Event *e, int *pediuVoltar, int *abriuAchados) __attribute__((weak));
extern void farolvozui_atualizar(float dt, Uint32 agora, int *abriuAchados, int *pediuVoltar) __attribute__((weak));
extern void farolvozui_desenhar(float ox, float oy, float alpha, Uint32 agora) __attribute__((weak));
extern void companionui_busca_reset(void) __attribute__((weak));
extern int companionui_busca_folha(void) __attribute__((weak));
extern int companionui_busca_evento(const SDL_Event *e) __attribute__((weak));
extern int companionui_busca_atualizar(float dt, Uint32 agora, int *abriu, int *voltar) __attribute__((weak));
extern void companionui_busca_desenhar(Uint32 agora, float alpha) __attribute__((weak));
extern int  farolcompara_abrir_titulos(const int *catIndices, int n,
                                       const int32_t *pontos, int tempoMin) __attribute__((weak));

#ifdef NV_TOUCH_UI
static float explorarDireita(void) {
  float margem = NV_TELA_H > NV_TELA_W ? ajustes_conteudo_x() : 80.0f;
  return NV_TELA_W - margem;
}
#define EX_DIR          explorarDireita()
#else
#define EX_DIR          1840.0f     // borda direita do conteudo
#endif
#define EX_TOPO         232.0f
#define EX_DICA_Y       1012.0f
#define EX_TEX_LARG     220.0f
#define EX_TRILHA_MAX   12

// Grade de climas e faixa do Nuvio Sense.
#define EX_CL_COLS      4
#define EX_CL_H         226.0f
#define EX_CL_GAP       16.0f
#define EX_CL_TOPO      282.0f
#define EX_DOCK_Y       196.0f
#define EX_DOCK_H       72.0f
#define EX_DOCK_N       6

// Clima aberto: duas fileiras de cartazes.
#define EX_CA_W         200.0f
#define EX_CA_H         300.0f
#define EX_CB_W         140.0f
#define EX_CB_H         210.0f
#define EX_CAR_GAP      26.0f

// Vizinhanca.
#define EX_HERO_W       360.0f
#define EX_VZ_PW        84.0f
#define EX_VZ_PH        126.0f
#define EX_VZ_CARD      246.0f
#define EX_VZ_GAP       12.0f
#define EX_VZ_LINHA     196.0f

enum { MODO_CLIMAS = 0, MODO_CLIMA, MODO_VIZ, MODO_SENSE_ACHAR, MODO_SENSE_ESCOLHA, MODO_SENSE_VOZ };
enum { ORIGEM_NADA = 0, ORIGEM_CLIMA, ORIGEM_DETALHE };

typedef struct {
  MapaObra obra;
  long pessoa;            // o fio pelo qual ela chegou aqui (mapa_vizinhos_pedir)
  char tema[48];
  int  temaEhGenero;      // o fio em tema[] e genero local, nao palavra-chave
  long generoId;          // id TMDB do genero quando veio do selo/grupo
  char via[64];           // o "porque" do passo, para a trilha
  int linha, coluna;      // onde estava o foco QUANDO desceu daqui
#ifdef NV_TOUCH_UI
  float pagina;
#endif
} ExPasso;

static int modo;
static int vozSobreAchados;
static int sair, pediuAbrir, pediuIndice, pediuEpT, pediuEpE, abrindo, pediuRelogio;
static float tempo, entrada;
static int exDockFoco = -1, exSenseConsentPend, exSenseConsentArg;
static float exDockAnim[EX_DOCK_N];

// VISAO SENSE INLINE (PARIDADE PENCIL P0 #11, refs/zmqSv e refs/dTDdm): os
// chips "Curto para hoje", "Ainda não vi", "Me surpreenda" e "Mixes" da dock
// NAO abrem mais a tela cheia do farolachaui — o resultado mora na propria
// tela do Explorar, embaixo da dock: cabecalho curto, chips de acao do mix
// e a grade de cartazes. O modo continua MODO_CLIMAS (a dock segue navegavel
// no topo); esta maquina so decide o que vai no lugar da grade de climas.
enum { EXSV_NADA = 0, EXSV_ACHAR, EXSV_MIX, EXSV_RESPOSTA };   /* RESPOSTA: a resposta pronta da ilha (F-04) */
#define EXSV_MAX 14
static int   exsvAtivo;             // EXSV_*
static int   exsvTipo;              // FA_* no achar, SenseMixTipo no mix
static unsigned exsvSemente;
static unsigned exsvRev;            // cat_revisao() da copia
static int   exsvCarregado;
static FarolAchado exsvAchados[EXSV_MAX];
static int   exsvNAchados;
static SenseMixResultado exsvMix;
static int   exsvFoco = -1;         // >= EXSV_FOCO_GRID: poster; acao: ver abaixo
#define EXSV_FOCO_GRID 10
#define EXSV_FOCO_ACAO 5            // +0 shuffle, +1 pin
static Uint32 exsvTrocaT;
static int exsvVelho[EXSV_MAX], exsvVelhoN;
static unsigned exsvVelhoRev;
static char  exsvResTit[160], exsvResImdb[EXSV_MAX][64];
static int   exsvResIdx[EXSV_MAX], exsvResN;
static GfxRect exIlhaR;          /* F-04M: de onde a resposta veio (pilula da ilha) */
static int   exsvDaIlha;    /* a resposta aberta veio da ilha (F-04): Voltar sai */
static int   exIlhaMorph;   /* F-18M: o conjunto novo dissolve em 200 ms */
static char  exsvFixada[64];        // chave da fileira fixada na Home ("": nao)
static int   exsvN(void);
static int   exsvTemAcoes(void);
static void  exsvDescerDaDock(void);
static void  exsvEvento(SDL_Keycode k);

static MapaClimas climas;
static unsigned climasRev;
static unsigned climasCat;            // cat_revisao() da copia: os catIndice
                                      // guardados so valem nela (CATREV)
static int clFoco;                    // posicao na grade
static int clAberto = -1;             // posicao do clima aberto (climas.c[])
static int caLinha, caCol[2];         // clima aberto: 0 = descobrir, 1 = vistos
static int caIdx[2][MAPA_CLIMA_ITENS], caN[2];
static float caRolar[2];
#ifdef NV_TOUCH_UI
static ToqueRolagem toqueCl;
static float clRolar;
static int climaColunas(void);
static void climasRetomarFoco(void);
static ToqueRolagem toqueCa[2];
static int toqueCaAtiva = -1;
static ToqueRolagem toqueVz[MAPA_VIZ_GRUPOS];
static float toqueVzOffset[MAPA_VIZ_GRUPOS];
static int toqueVzAtiva = -1, toqueVzUltima = -1;
static ToqueRolagem toquePagina;
static float exPagina, caPagina;
static float exPaginaDesejada;
static int exPaginaRestaurar;
static int toquePaginaAtiva, exNavegar;
static float telefoneCardPasso(void);
static float telefoneClimaPasso(void);
static void telefoneRetomarFoco(void);
static void desenharClimaTelefone(void);
static void desenharVizTelefone(void);
static int toqueExplorarRolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) {
    toqueCaAtiva = toqueVzAtiva = -1;
    toquePaginaAtiva = 0;
    if(modo!=MODO_CLIMAS && telefoneui_ativo() && e->eixoY &&
       e->x>=toquePagina.regiao.x*toquePagina.escala &&
       e->x<(toquePagina.regiao.x+toquePagina.regiao.w)*toquePagina.escala &&
       e->y>=toquePagina.regiao.y*toquePagina.escala &&
       e->y<(toquePagina.regiao.y+toquePagina.regiao.h)*toquePagina.escala)exPaginaRestaurar=0;
    if (modo != MODO_CLIMAS && telefoneui_ativo() && toquerol_evento(&toquePagina, e)) {
      toquePaginaAtiva = 1; return 1;
    }
    if (modo == MODO_CLIMAS) {
      return toquerol_evento(&toqueCl,e);
    } else if (modo == MODO_CLIMA) {
      for (int i = 0; i < 2; i++) if (toquerol_evento(&toqueCa[i], e)) { toqueCaAtiva = i; exPaginaRestaurar=0; return 1; }
    } else if (modo == MODO_VIZ) {
      for (int i = 0; i < MAPA_VIZ_GRUPOS; i++) if (toquerol_evento(&toqueVz[i], e)) {
        toqueVzAtiva = toqueVzUltima = i; exPaginaRestaurar=0; return 1;
      }
    }
    return 0;
  }
  int r = toquePaginaAtiva ? toquerol_evento(&toquePagina,e)
        : modo == MODO_CLIMAS ? toquerol_evento(&toqueCl,e)
        : toqueCaAtiva >= 0 ? toquerol_evento(&toqueCa[toqueCaAtiva], e)
        : toqueVzAtiva >= 0 ? toquerol_evento(&toqueVz[toqueVzAtiva], e) : 0;
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) {
    toqueCaAtiva = toqueVzAtiva = -1; toquePaginaAtiva = 0;
  }
  return r;
}
static void explorarAlvoFileira(float x, float y, float w, float h, float x0, float x1,
                               PonteiroFn focar, int linha, int col) {
  if (!layout_modo_mobile()) { ponteiro_alvo(x, y, w, h, focar, NULL, linha, col); return; }
  float fim = fminf(x + w, x1);
  x = fmaxf(x, x0);
  if (fim > x) ponteiro_alvo(x, y, fim - x, h, focar, NULL, linha, col);
}
#endif

static MapaVizinhos viz;
static unsigned vizRev;
static ExPasso trilha[EX_TRILHA_MAX];
static int nTrilha;
static int origem;
static int vzLinha = -1, vzCol;       // -1 = botao "Abrir titulo"
static float vzRolY, vzRolX[MAPA_VIZ_GRUPOS], vzVelY, vzVelX[MAPA_VIZ_GRUPOS];   // TV: a grade rola, nao pagina
static float caVel[2];

// --- utilidades -----------------------------------------------------------------

static float suave(float t) {
  t = anim_clamp(t, 0.0f, 1.0f);
  t = 1.0f - t;
  return 1.0f - t * t * t * t;
}

__attribute__((unused)) static float vzX(void) { return ajustes_conteudo_x() + EX_HERO_W + 60.0f; }

static void tintaAcento(int *r, int *g, int *b) {
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  *r = (int)((ar * 0.55f + 0.45f) * 255.0f);
  *g = (int)((ag * 0.55f + 0.45f) * 255.0f);
  *b = (int)((ab * 0.55f + 0.45f) * 255.0f);
}

__attribute__((unused)) static void rotuloEspacado(const char *s, float x, float y, float a) {
  int tr, tg, tb;
  tintaAcento(&tr, &tg, &tb);
  txt_tracking(TXT_CAPTION2, s, tr, tg, tb, x, y, a, 2.4f);
}

static void painel(GfxRect r, float raio, float a) {
  if (ajustes_vidro()) gfx_vidro_painel(r, raio, 0.55f, a);
  else gfx_cor(r, raio, GFX_TOK_RGB(NV_C_HOME21_C_24262B), a);
}

// Painel com foco: no vidro o miolo clareia por cima; sem vidro o anel e um
// retangulo cheio que vai por baixo do painel (opaco).
__attribute__((unused)) static void painelComFoco(GfxRect r, float raio, float f, float a) {
  if (!ajustes_vidro() && f > 0.01f) foco_anel(r, raio, f, a);
  painel(r, raio, a);
  if (ajustes_vidro() && f > 0.01f) gfx_vidro_foco(r, raio, f, a);
}

static GfxRect crescer(GfxRect r, float s) {
  return (GfxRect){ r.x - r.w * s * 0.5f, r.y - r.h * s * 0.5f, r.w * (1.0f + s), r.h * (1.0f + s) };
}

// Cartaz com esqueleto enquanto a arte nao chega; `f` e o foco (0..1).
static void cartaz(const MapaObra *obra, GfxRect r, float f, float a) {
  const char *url = posterprov_card(obra->imdb, obra->tmdb, obra->tipo, obra->poster);
  float largura=EX_TEX_LARG;
#ifdef NV_TOUCH_UI
  if(telefoneui_ativo())largura=fmaxf(largura,r.w*gfx_escala());
#endif
  GLuint t = url && url[0] ? tex_obter_larg(url, largura) : 0;
  float raio = 10.0f / r.w;
  if (f > 0.01f)
    gfx_rect((GfxRect){ r.x - 40.0f, r.y - 20.0f, r.w + 80.0f, r.h + 80.0f }, 0,
             GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.5f * f * a);
  // O anel vai POR BAIXO: sem vidro, foco_anel e um retangulo cheio na cor do
  // realce um pouco maior que o cartaz, e o cartaz cobre o miolo.
  foco_anel(r, raio, f, a);
  float k = arte_chega(url, t != 0, SDL_GetTicks());
  if (k < 1.0f) gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(r, t, GFX_CARD, f, 0, 0, raio, 1, 1, 1, a * k);
    gfx_tex_aspect_atual = 0.0f;
  }
}

// Selo "visto" no canto do cartaz: palavra e nao so cor.
static void seloVisto(GfxRect r, float a) {
  TxtLinha l = txt_linha(TXT_CAPTION2, i18n("Visto"), 20, 20, 24, 255);
  GfxRect p = { r.x + 6.0f, r.y + 6.0f, l.w + 18.0f, l.h + 6.0f };
  gfx_cor(p, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_EBEDF2), 0.92f * a);
  txt_desenhar_alpha(l, p.x + 9.0f, p.y + 3.0f, a);
}

static void metaObra(const MapaObra *o, char *dst, size_t n) {
  char nota[24] = "";
  const char *tipo = i18n(!strcmp(o->tipo, "series") ? "Série" : "Filme");
  if (o->nota > 0) {
    snprintf(nota, sizeof nota, "   ·   TMDB %d.%d", o->nota / 10, o->nota % 10);
    idioma_decimal_texto(nota, ajustes_idioma());
  }
  if (o->ano) snprintf(dst, n, "%s   ·   %d%s", tipo, o->ano, nota);
  else snprintf(dst, n, "%s%s", tipo, nota);
}

// O item `ci` e a obra `o`? A identidade e tipo + IMDb pelo id base — a serie
// do card de Continuar e "tt123:2:1" no catalogo e "tt123" aqui (CATREVB);
// sem IMDb, TMDB — campo proprio ou o id "tmdb:N"; sem nenhum dos dois, o id
// cru do item (kitsu:, servidor pessoal). Sem id nenhum resta titulo + tipo,
// o mesmo criterio de antes (aceita o homonimo como ultimo recurso).
static int obraConfere(const CatItem *ci, const MapaObra *o) {
  if (!ci || strcmp(ci->tipo, o->tipo)) return 0;
  if (o->imdb[0]) return idbase_mesmo(ci->imdb, o->imdb);
  if (o->tmdb) {
    if (ci->tmdb == o->tmdb) return 1;
    if (!strncmp(ci->imdb, "tmdb:", 5) && atol(ci->imdb + 5) == o->tmdb) return 1;
    return 0;
  }
  if (o->catId[0]) return idbase_mesmo(ci->imdb, o->catId);
  return !strcmp(ci->titulo, o->titulo);
}

// Posicao da obra no catalogo ATUAL, pela identidade; -1 quando ela nao esta.
static int indiceDaObra(const MapaObra *o) {
  int i, n;
  if (!o->imdb[0] && !o->tmdb && !o->catId[0]) return -1;
  n = cat_n();
  for (i = 0; i < n; i++) if (obraConfere(cat_item(i), o)) return i;
  return -1;
}

// catIndice ainda aponta para esta obra? Leitura so com limites + identidade:
// cat_item() aplica modulo no indice fora da faixa, e depois de uma troca de
// catalogo o mesmo numero pode ser outra obra.
static int catIndiceConfere(const MapaObra *o) {
  return o->catIndice >= 0 && o->catIndice < cat_n() &&
         obraConfere(cat_item(o->catIndice), o);
}

// Catalogo trocado entre quadros: refaz cada catIndice copiado pela
// identidade da obra antes de usar (CATREV). Barato por quadro — so a
// comparacao da revisao; o passe inteiro so roda uma vez por troca.
static void climasRevisar(void) {
  unsigned rev = cat_revisao();
  int m, i;
  if (rev == climasCat) return;
  for (m = 0; m < climas.n; m++)
    for (i = 0; i < climas.c[m].n; i++)
      climas.c[m].itens[i].catIndice = indiceDaObra(&climas.c[m].itens[i]);
  climasCat = rev;
}

// A pagina do titulo: do catalogo quando ele esta la; senao a descoberta busca
// o meta num fio e o roteador (app.c) abre quando chegar.
static void abrirPagina(const MapaObra *o) {
  int idx;
  if (!o || !o->titulo[0]) return;
  idx = indiceDaObra(o);
  if (idx < 0 && catIndiceConfere(o)) idx = o->catIndice;
  if (idx >= 0) { pediuIndice = idx; pediuAbrir = 1; return; }
  if (desc_titulo_buscando()) return;
  if (o->tmdb > 0) desc_pedir_titulo_tmdb(o->tmdb, !strcmp(o->tipo, "series") ? "tv" : "movie");
  else if (o->imdb[0]) desc_pedir_titulo(o->imdb);
  else return;
  abrindo = 1;
}

static void trocarModo(int m) {
#ifdef NV_TOUCH_UI
  exPagina = m == MODO_CLIMA ? caPagina : 0;
  exPaginaDesejada=exPagina;exPaginaRestaurar=m==MODO_CLIMA && caPagina>0;
  toquePagina = (ToqueRolagem){0}; toquePaginaAtiva = exNavegar = 0;
#endif
  if (m == MODO_SENSE_VOZ) vozSobreAchados = modo == MODO_SENSE_ACHAR;
  modo = m;
  entrada = 0.0f;
  abrindo = 0;
}

// --- climas ---------------------------------------------------------------------

static void climaSeparar(void) {
  const MapaClima *c;
  int i;
  caN[0] = caN[1] = 0;
  if (clAberto < 0 || clAberto >= climas.n) return;
  c = &climas.c[clAberto];
  for (i = 0; i < c->n; i++) {
    int k = c->visto[i] ? 1 : 0;
    caIdx[k][caN[k]++] = i;
  }
  for (i = 0; i < 2; i++) if (caCol[i] >= caN[i]) caCol[i] = caN[i] > 0 ? caN[i] - 1 : 0;
  if (caN[caLinha] == 0 && caN[!caLinha] > 0) caLinha = !caLinha;
}

static void abrirClima(int pos) {
  if (pos < 0 || pos >= climas.n) return;
  clAberto = pos;
  caLinha = 0;
  caCol[0] = caCol[1] = 0;
  caRolar[0] = caRolar[1] = 0.0f;
#ifdef NV_TOUCH_UI
  caPagina = 0;
  for (int i = 0; i < 2; i++) toquerol_limpar(&toqueCa[i]);
#endif
  climaSeparar();
  mapa_clima_abrir(climas.c[pos].id);
  trocarModo(MODO_CLIMA);
}

static const MapaObra *climaObraFocada(void) {
  if (clAberto < 0 || clAberto >= climas.n || caN[caLinha] <= 0) return NULL;
  return &climas.c[clAberto].itens[caIdx[caLinha][caCol[caLinha]]];
}

// --- vizinhanca -----------------------------------------------------------------

static void pedirPasso(const ExPasso *p) {
#ifdef NV_TOUCH_UI
  exPagina = 0; toquePagina = (ToqueRolagem){0}; toquePaginaAtiva = exNavegar = 0;
  exPaginaRestaurar=0;
  for (int i = 0; i < MAPA_VIZ_GRUPOS; i++) {
    toquerol_limpar(&toqueVz[i]); toqueVz[i].offset = NULL; toqueVzOffset[i] = 0.0f;
  }
  toqueVzAtiva = toqueVzUltima = -1;
#endif
  mapa_vizinhos_pedir_genero(&p->obra, p->pessoa, p->tema, p->temaEhGenero, p->generoId);
}

// Os grupos que existem neste retrato, na ordem da tela.
static int gruposVisiveis(int *g) {
  int i, n = 0;
  for (i = 0; i < MAPA_VIZ_GRUPOS; i++) if (viz.g[i].n > 0) g[n++] = i;
  return n;
}

// O que ja esta na trilha nao volta como vizinho: descer de A para B e ver A
// de novo em B so faria a toca andar em circulo (Voltar e quem sobe).
static void vizFiltrarTrilha(void) {
  int g, i, k, n;
  for (g = 0; g < MAPA_VIZ_GRUPOS; g++) {
    MapaVizGrupo *gr = &viz.g[g];
    for (i = n = 0; i < gr->n; i++) {
      int naTrilha = 0;
      for (k = 0; k < nTrilha - 1 && !naTrilha; k++)
        if (!strcmp(trilha[k].obra.titulo, gr->itens[i].obra.titulo)) naTrilha = 1;
      if (!naTrilha) gr->itens[n++] = gr->itens[i];
    }
    gr->n = n;
  }
}

static void vizAjustarFoco(void) {
  int g[MAPA_VIZ_GRUPOS], n = gruposVisiveis(g);
  if (vzLinha >= n) vzLinha = n - 1;
  if (vzLinha >= 0 && vzCol >= viz.g[g[vzLinha]].n) vzCol = viz.g[g[vzLinha]].n - 1;
  if (vzCol < 0) vzCol = 0;
}
#ifdef NV_TOUCH_UI
static float vizRolarFileira(int grupo, int linha, float largura) {
  float max = fmaxf(0.0f, viz.g[grupo].n * (EX_VZ_CARD + EX_VZ_GAP) - EX_VZ_GAP - largura);
  float *offset = &toqueVzOffset[grupo];
  if (!toquerol_livre(&toqueVz[grupo]) && vzLinha == linha) {
    float x = vzCol * (EX_VZ_CARD + EX_VZ_GAP);
    if (x < *offset) *offset = x;
    if (x + EX_VZ_CARD > *offset + largura) *offset = x + EX_VZ_CARD - largura;
  }
  *offset = anim_clamp(*offset, 0.0f, max);
  return max;
}
#endif

static void comecarToca(const MapaObra *o, int org, const char *temaFio,
                        int temaEhGenero, long generoId) {
#ifdef NV_TOUCH_UI
  if (modo == MODO_CLIMA) caPagina = exPagina;
#endif
  memset(trilha, 0, sizeof trilha);
  trilha[0].obra = *o;
  // Fio do selo do Farol: kw de tema ou nome local de genero — a toca ja
  // desce filtrada, igual a um salto por grupo da vizinhanca (FAROL46B). O
  // tipo viaja junto: o Mapa nao troca genero por palavra-chave (FAROL46C).
  if ((temaFio && temaFio[0]) || (temaEhGenero && generoId > 0)) {
    if (temaFio && temaFio[0]) snprintf(trilha[0].tema, sizeof trilha[0].tema, "%s", temaFio);
    trilha[0].temaEhGenero = temaEhGenero;
    trilha[0].generoId = temaEhGenero ? generoId : 0;
  }
  nTrilha = 1;
  origem = org;
  vizRev = 0;           // copia mesmo quando o titulo ja era o publicado
  pedirPasso(&trilha[0]);
  if (mapa_vizinhos_copiar(&viz, &vizRev)) vizFiltrarTrilha();
  vzLinha = 0; vzCol = 0;
  vizAjustarFoco();
  trocarModo(MODO_VIZ);
}

// O "porque" de um cartaz da vizinhanca, numa frase curta.
static void porque(const MapaVizGrupo *g, const MapaVizItem *it, char *dst, size_t n) {
  dst[0] = 0;
  switch (g->tipo) {
    case MAPA_GR_PESSOA: snprintf(dst, n, i18n("Também com %s"), it->motivo); break;
    case MAPA_GR_EPOCA:
      if (it->obra.ano) snprintf(dst, n, i18n("Também de %d"), it->obra.ano);
      else snprintf(dst, n, i18n("Também dos anos %s"), it->motivo);
      break;
    case MAPA_GR_TEMA:   snprintf(dst, n, i18n("Também fala de %s."), i18n(it->motivo)); break;
    case MAPA_GR_GENERO: snprintf(dst, n, i18n("No mesmo gênero: %s"), i18n(it->motivo)); break;
    case MAPA_GR_REC:
      snprintf(dst, n, "%s", i18n(viz.remoto ? "Recomendado pelo TMDB" : "Gênero e época parecidos"));
      break;
    case MAPA_GR_AMIGOS: snprintf(dst, n, i18n("%s gostou"), it->motivo); break;
  }
}

static void cabecalhoGrupo(const MapaVizGrupo *g, char *dst, size_t n) {
  switch (g->tipo) {
    case MAPA_GR_PESSOA: snprintf(dst, n, i18n("O fio de %s"), g->sub); break;
    case MAPA_GR_EPOCA:  snprintf(dst, n, i18n("Da mesma década: anos %s"), g->sub); break;
    case MAPA_GR_TEMA:   snprintf(dst, n, i18n("Também sobre %s"), i18n(g->sub)); break;
    case MAPA_GR_GENERO: snprintf(dst, n, i18n("No mesmo gênero: %s"), i18n(g->sub)); break;
    case MAPA_GR_REC:
      snprintf(dst, n, "%s", i18n(viz.remoto ? "Quem viu este também viu" : "Parecidos no seu catálogo"));
      break;
    case MAPA_GR_AMIGOS: snprintf(dst, n, "%s", i18n("Seus amigos gostaram")); break;
    default: dst[0] = 0;
  }
}

// O fio que continua quando ela desce por um grupo.
static void descer(const MapaVizGrupo *g, const MapaVizItem *it) {
  ExPasso *p;
  // Cheia: o degrau mais antigo sai. Voltar ate o fim ainda devolve a origem.
  if (nTrilha >= EX_TRILHA_MAX) {
    memmove(&trilha[0], &trilha[1], sizeof trilha[0] * (EX_TRILHA_MAX - 1));
    nTrilha--;
  }
  trilha[nTrilha - 1].linha = vzLinha;
  trilha[nTrilha - 1].coluna = vzCol;
#ifdef NV_TOUCH_UI
  trilha[nTrilha - 1].pagina = exPagina;
#endif
  p = &trilha[nTrilha++];
  memset(p, 0, sizeof *p);
  p->obra = it->obra;
  if (g->tipo == MAPA_GR_PESSOA) p->pessoa = g->ref;
  else if (g->tipo == MAPA_GR_TEMA) snprintf(p->tema, sizeof p->tema, "%s", g->kw);
  else if (g->tipo == MAPA_GR_GENERO) {
    snprintf(p->tema, sizeof p->tema, "%s", g->sub);
    p->temaEhGenero = 1;
    p->generoId = g->ref;
  }
  switch (g->tipo) {
    case MAPA_GR_PESSOA: case MAPA_GR_AMIGOS: snprintf(p->via, sizeof p->via, "%s", it->motivo); break;
    case MAPA_GR_EPOCA:  snprintf(p->via, sizeof p->via, i18n("anos %s"), g->sub); break;
    case MAPA_GR_TEMA: case MAPA_GR_GENERO: snprintf(p->via, sizeof p->via, "%s", i18n(g->sub)); break;
    default:             snprintf(p->via, sizeof p->via, "%s", i18n("recomendado")); break;
  }
  pedirPasso(p);
  vzLinha = 0; vzCol = 0;
  entrada = 0.0f;
  abrindo = 0;
}

static void subir(void) {
  if (nTrilha > 1) {
    nTrilha--;
    pedirPasso(&trilha[nTrilha - 1]);
#ifdef NV_TOUCH_UI
    exPagina = trilha[nTrilha - 1].pagina; toquePagina.livre = 1;
    exPaginaDesejada=exPagina;exPaginaRestaurar=1;
#endif
    // O foco volta para onde estava; vizAjustarFoco corrige quando o retrato
    // chegar (de memoria, no proximo quadro).
    vzLinha = trilha[nTrilha - 1].linha;
    vzCol = trilha[nTrilha - 1].coluna;
    entrada = 0.0f;
    abrindo = 0;
    return;
  }
  // O primeiro degrau: de volta a origem.
  nTrilha = 0;
  if (origem == ORIGEM_CLIMA && clAberto >= 0) { trocarModo(MODO_CLIMA); return; }
  if (origem == ORIGEM_DETALHE) {
    // O catIndice da trilha pode ser de outra revisao do catalogo: identidade
    // primeiro, o numero guardado so entra conferido (CATREV).
    int idx = indiceDaObra(&trilha[0].obra);
    if (idx < 0 && catIndiceConfere(&trilha[0].obra)) idx = trilha[0].obra.catIndice;
    if (idx >= 0) { pediuIndice = idx; pediuAbrir = 1; }
  }
  trocarModo(MODO_CLIMAS);
}

// --- eventos --------------------------------------------------------------------

static void exsvAbrir(int modoSense, int arg);

// Voz cancelada volta de onde abriu: dos Achados aos Achados (o mesmo que o
// desenho mostra por baixo dela), do pedido aos Climas.
static void voltarDaVoz(void) {
  trocarModo(farolvozui_volta_fase && farolvozui_volta_fase() == MODO_SENSE_ACHAR
             ? MODO_SENSE_ACHAR : MODO_CLIMAS);
}

static void entrarModoSense(int modoSense, int arg) {
  pediuRelogio = 0;
  if (modoSense == EX_SENSE_PEDIR) {
    if (farolvozui_disponivel && farolvozui_disponivel() && farolvozui_abrir && farolvozui_abrir(0)) {
      trocarModo(MODO_SENSE_VOZ);
      return;
    }
    if (farolescolhaui_abrir) {
      farolescolhaui_abrir();
      if (farolescolhaui_pediu_fechar && farolescolhaui_pediu_fechar()) {
        trocarModo(MODO_CLIMAS);
        return;
      }
      trocarModo(MODO_SENSE_ESCOLHA);
    }
  } else if (modoSense == EX_SENSE_PERGUNTAS) {
    // SENSE.md 15/12: "3 perguntas" abre a selecao guiada do Sense, que comeca
    // pelo mostrador de tempo (O7-01).
    extern void app_abrir_sense(const char *frase, int iniciarOuvindo) __attribute__((weak));
    if (app_abrir_sense) { app_abrir_sense("Me ajuda a escolher?", 0); return; }
    if (farolescolhaui_abrir) {
      farolescolhaui_abrir();
      if (farolescolhaui_pediu_fechar && farolescolhaui_pediu_fechar()) {
        trocarModo(MODO_CLIMAS);
        return;
      }
      trocarModo(MODO_SENSE_ESCOLHA);
    }
  } else if (modoSense == EX_SENSE_ACHAR) {
    if (farolachaui_abrir && farolachaui_definir_expandido) {
      int tipo = (arg >= EX_FA_CURTO && arg <= EX_FA_SURPRESA) ? arg : EX_FA_CURTO;
      farolachaui_abrir(tipo, 0, 0);
      farolachaui_definir_expandido(1);
      trocarModo(MODO_SENSE_ACHAR);
    }
  } else if (modoSense == EX_SENSE_MIXES) {
    if (farolachaui_abrir_mix && farolachaui_definir_expandido) {
      farolachaui_abrir_mix(arg, 0);
      farolachaui_definir_expandido(1);
      trocarModo(MODO_SENSE_ACHAR);
    }
  }
}

static void verificarPendenciaConsent(void) {
  int pend = exSenseConsentPend, arg = exSenseConsentArg;
  if (!pend) return;
  if (farolconsentui_aberto && farolconsentui_aberto()) return;
  exSenseConsentPend = 0;
  exSenseConsentArg = 0;
  if (!(farolconsent_deve_perguntar && farolconsent_deve_perguntar() == 1)) {
    if (pend == EX_SENSE_ACHAR || pend == EX_SENSE_MIXES)
      exsvAbrir(pend, arg);
    else
      entrarModoSense(pend, arg);
  }
}

static void ativarDockSense(int idx) {
  if (idx == 0) explorar_abrir_sense(EX_SENSE_PEDIR, 0);
  else if (idx == 1) explorar_abrir_sense(EX_SENSE_PERGUNTAS, 0);
  else if (idx == 2) explorar_abrir_sense(EX_SENSE_ACHAR, EX_FA_CURTO);
  else if (idx == 3) explorar_abrir_sense(EX_SENSE_ACHAR, EX_FA_NAO_VI);
  else if (idx == 4) explorar_abrir_sense(EX_SENSE_ACHAR, EX_FA_SURPRESA);
  else if (idx == 5) explorar_abrir_sense(EX_SENSE_MIXES, 0);
}

static void abrirEscolhaSense(int catIdx, const char *imdb, const char *tipo) {
  (void)tipo;
  if (catIdx >= 0) {
    pediuIndice = catIdx;
    pediuAbrir = 1;
  } else if (imdb && imdb[0]) {
    desc_pedir_titulo(imdb);
  }
}

static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE; }

// O ITEM EM FOCO RESPONDE INTEIRO (MOVIMENTO.md): cresce pela mola do tamanho, afunda com
// o OK e cede quando a seta bate na ponta. So transforma o desenho: o alvo do ponteiro e
// registrado antes, no retangulo de repouso. Quem chama devolve com gfx_transforma_por.
static AnimBorda exBordaX, exBordaY;
static MovFoco exAcaoMov;            // "Aleatório" e "Fixar na Home"
static GfxTransforma exItem(const void *dono, int item, GfxRect r, int foc, float max) {
  GfxTransforma t = gfx_transforma_ler();
  float s = foco_vivo_escala(dono, item, foc, max), dx = foc ? exBordaX.x : 0.0f, dy = foc ? exBordaY.x : 0.0f;
  if (s != 1.0f || dx != 0.0f || dy != 0.0f)
    gfx_transformar_sobre(r.x + r.w * 0.5f, r.y + r.h * 0.5f, s, dx, dy);
  return t;
}

static void eventoClimas(SDL_Keycode k) {
  int cols = EX_CL_COLS;
  int tel = 0;
#ifdef NV_TOUCH_UI
  cols = climaColunas();
  tel = telefoneui_ativo();
#endif
  if (!tel && exDockFoco >= 0) {
    if (k == SDLK_LEFT) {
      // O slot 0 (campo Ask Sense) nao existe mais na dock desenhada: a
      // esquerda do primeiro chip visivel (1) sai da tela, nao para nele.
      if (exDockFoco <= 1) { sair = 1; return; }
      exDockFoco--;
    } else if (k == SDLK_RIGHT) {
      if (exDockFoco + 1 < EX_DOCK_N) exDockFoco++; else anim_borda_bater(&exBordaX, 1.0f);
      if (exDockFoco == 0) exDockFoco = 1;
    } else if (k == SDLK_UP) {
      if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1;
      return;
    } else if (k == SDLK_DOWN) {
      /* F-17: sem itens e sem acoes o foco fica no filtro confirmado */
      if (exsvAtivo && !exsvTemAcoes() && exsvN() <= 0) { anim_borda_bater(&exBordaY, 1.0f); return; }
      exDockFoco = -1;
      if (exsvAtivo) { exsvDescerDaDock(); return; }
      return;
    } else if (ehOk(k)) {
      ativarDockSense(exDockFoco);
      return;
    }
    return;
  }
  if (exsvAtivo) {
    // Dentro da visao sense: grade e chips de acao tem navegacao propria; o
    // topo deles devolve o foco para a dock (ver exsvEvento).
    if (exsvFoco < 0) {
      if (exsvN() > 0 || exsvTemAcoes()) exsvDescerDaDock();
      else if (k == SDLK_UP && !tel) { exDockFoco = 1; return; }
      else if (k == SDLK_LEFT) { sair = 1; return; }
      else return;
    } else {
      exsvEvento(k);
    }
    return;
  }
  int col = clFoco % cols;
  if (climas.n <= 0) {
    if (k == SDLK_UP && !tel) { exDockFoco = 1; return; }
    if (k == SDLK_LEFT) sair = 1;
    else if (k == SDLK_UP) pediuRelogio = 1;
    return;
  }
  if (k == SDLK_LEFT)  { if (col == 0) { sair = 1; return; } clFoco--; }
  else if (k == SDLK_RIGHT) { if (col < cols - 1 && clFoco + 1 < climas.n) clFoco++; else anim_borda_bater(&exBordaX, 1.0f); }
  else if (k == SDLK_UP) {
    if (clFoco >= cols) clFoco -= cols;
    else if (!tel) { int alvo = clFoco < EX_DOCK_N ? clFoco : EX_DOCK_N - 1;
                     exDockFoco = alvo < 1 ? 1 : alvo; return; }
    else if (ajustes_menu_topo()) sair = 1;
    else pediuRelogio = 1;
  }
  else if (k == SDLK_DOWN)  {
    if (clFoco + cols < climas.n) clFoco += cols;
    else if ((clFoco / cols) < (climas.n - 1) / cols) clFoco = climas.n - 1;
    else anim_borda_bater(&exBordaY, 1.0f);
  }
  else if (ehOk(k)) { abrirClima(clFoco); return; }
  else return;
}

static void eventoClima(SDL_Keycode k) {
  int *c = &caCol[caLinha];
  if (k == SDLK_LEFT)  { if (*c == 0) { sair = 1; return; } (*c)--; }
  else if (k == SDLK_RIGHT) { if (*c + 1 < caN[caLinha]) (*c)++; else anim_borda_bater(&exBordaX, 1.0f); }
  else if (k == SDLK_UP)    { if (caLinha == 1 && caN[0] > 0) caLinha = 0; else if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; }
  else if (k == SDLK_DOWN)  { if (caLinha == 0 && caN[1] > 0) caLinha = 1; else anim_borda_bater(&exBordaY, 1.0f); }
  else if (ehOk(k)) {
    const MapaObra *o = climaObraFocada();
    if (o) comecarToca(o, ORIGEM_CLIMA, NULL, 0, 0);
    return;
  }
  else return;
}

static void eventoViz(SDL_Keycode k) {
  int g[MAPA_VIZ_GRUPOS], n = gruposVisiveis(g);
  if (vzLinha < 0) {
    if (k == SDLK_UP) { if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; return; }
    if (k == SDLK_LEFT) { sair = 1; return; }
    if (k == SDLK_RIGHT && n > 0) { vzLinha = 0; vzCol = 0; }
    else if (ehOk(k)) { abrirPagina(&viz.foco); return; }
    else if (k == SDLK_RIGHT || k == SDLK_DOWN) { anim_borda_bater(k == SDLK_DOWN ? &exBordaY : &exBordaX, 1.0f); return; }
    else return;
  } else {
    if (k == SDLK_LEFT)  { if (vzCol == 0) vzLinha = -1; else vzCol--; }
    else if (k == SDLK_RIGHT) { if (vzCol + 1 < viz.g[g[vzLinha]].n) vzCol++; else anim_borda_bater(&exBordaX, 1.0f); }
    else if (k == SDLK_UP)    { if (vzLinha > 0) vzLinha--; else if (ajustes_menu_topo()) sair = 1; else pediuRelogio = 1; }
    else if (k == SDLK_DOWN)  { if (vzLinha + 1 < n) vzLinha++; else anim_borda_bater(&exBordaY, 1.0f); }
    else if (ehOk(k)) {
      const MapaVizGrupo *gr = &viz.g[g[vzLinha]];
      if (vzCol < gr->n) descer(gr, &gr->itens[vzCol]);
      return;
    }
    else return;
    vizAjustarFoco();
  }
  abrindo = 0;
}

// O Explorar da TV (paraagora.c); no celular fica a entrada por toque daqui.
static int paraagoraHabilitado(void) { return !telefoneui_ativo(); }

void explorar_evento(const SDL_Event *e) {
  pediuRelogio = 0;
  /* A folha P5 também recebe a soltura do OK e a perda de foco. */
  if (e && modo == MODO_SENSE_VOZ && companionui_busca_evento &&
      !(farolconsentui_aberto && farolconsentui_aberto()) && companionui_busca_evento(e)) return;
  if (paraagoraHabilitado() && paraagora_ativo()) {   /* a TV tem o proprio Explorar */
    paraagora_evento(e);
    if (paraagora_pediu_relogio()) pediuRelogio = 1;
    if (paraagora_quer_sair()) sair = 1;
    return;
  }
  if (!e || e->type != SDL_KEYDOWN) return;
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) {
    if (modo != MODO_CLIMAS && telefoneui_ativo()) {
      telefoneRetomarFoco(); toquerol_limpar(&toquePagina); exNavegar = 1;
      exPaginaRestaurar=0;
    }
    if (modo == MODO_CLIMAS) climasRetomarFoco();
    for (int i = 0; i < 2; i++) {
      if (modo == MODO_CLIMA && toquerol_livre(&toqueCa[i]) && caN[i] > 0) {
        float passo = telefoneui_ativo() ? telefoneClimaPasso()
                    : (i == 1 && caN[0] > 0 ? EX_CB_W : EX_CA_W) + EX_CAR_GAP;
        int c = (int)(caRolar[i] / passo);
        caCol[i] = c < caN[i] ? c : caN[i] - 1;
      }
      toquerol_limpar(&toqueCa[i]);
    }
    if (modo == MODO_VIZ && toqueVzUltima >= 0 && toquerol_livre(&toqueVz[toqueVzUltima])) {
      int g[MAPA_VIZ_GRUPOS], n = gruposVisiveis(g);
      for (int i = 0; i < n; i++) if (g[i] == toqueVzUltima) {
        vzLinha = i; vzCol = (int)(toqueVzOffset[g[i]] / (telefoneui_ativo() ? telefoneCardPasso() : EX_VZ_CARD + EX_VZ_GAP));
        vizAjustarFoco(); break;
      }
    }
    for (int i = 0; i < MAPA_VIZ_GRUPOS; i++) toquerol_limpar(&toqueVz[i]);
  }
#endif
  SDL_Keycode k;
  k = e->key.keysym.sym;
  if (farolconsentui_aberto && farolconsentui_aberto()) {
    if (farolconsentui_evento) farolconsentui_evento(e);
    verificarPendenciaConsent();
    return;
  }
  if (modo == MODO_SENSE_ACHAR) {
    int pv = 0, pa = 0;
    if (farolachaui_evento) farolachaui_evento(e, &pv, &pa);
    if (farolachaui_pediu_comparar) {
      int idxs[3], nc = farolachaui_pediu_comparar(idxs, 3);
      if (nc >= 2 && farolcompara_abrir_titulos)
        farolcompara_abrir_titulos(idxs, nc, NULL, 0);
    }
    if (farolachaui_pediu_voz && farolachaui_pediu_voz()) {
      if (farolvozui_disponivel && farolvozui_disponivel() && farolvozui_abrir && farolvozui_abrir(MODO_SENSE_ACHAR))
        trocarModo(MODO_SENSE_VOZ);
    } else if (pa && (farolachaui_consumir_escolha_ep || farolachaui_consumir_escolha)) {
      int ci = -1, ept = 0, epe = 0; char im[64] = "", tp[16] = "";
      int okEsc = farolachaui_consumir_escolha_ep
        ? farolachaui_consumir_escolha_ep(&ci, im, sizeof im, tp, sizeof tp, &ept, &epe)
        : farolachaui_consumir_escolha(&ci, im, sizeof im, tp, sizeof tp);
      if (okEsc) {
        pediuEpT = ept;
        pediuEpE = epe;
        abrirEscolhaSense(ci, im, tp);
        trocarModo(MODO_CLIMAS);
      }
    } else if (pv) {
      trocarModo(MODO_CLIMAS);
    }
    return;
  }
  if (modo == MODO_SENSE_ESCOLHA) {
    int pv = 0, pa = 0;
    if (farolescolhaui_evento) farolescolhaui_evento(e, &pv, &pa);
    if (farolescolhaui_pediu_fechar && farolescolhaui_pediu_fechar()) {
      trocarModo(MODO_CLIMAS);
      return;
    }
    if (pa && farolescolhaui_foco && farolescolhaui_resultado_indice) {
      int fi = farolescolhaui_foco();
      int ci = fi >= 0 ? farolescolhaui_resultado_indice(fi) : -1;
      if (ci >= 0) abrirEscolhaSense(ci, NULL, NULL);
      trocarModo(MODO_CLIMAS);
      return;
    }
    if (pv) trocarModo(MODO_CLIMAS);
    return;
  }
  if (modo == MODO_SENSE_VOZ) {
    int pv = 0, pa = 0;
    if (farolvozui_evento) farolvozui_evento(e, &pv, &pa);
    if (pa && farolachaui_definir_expandido) {
      farolachaui_definir_expandido(1);
      trocarModo(MODO_SENSE_ACHAR);
    } else if (pv) {
      voltarDaVoz();
    }
    return;
  }
  if (nv_tecla_voltar(e)) {
    if (e->key.repeat) return;
    if (modo == MODO_VIZ) subir();
    else if (modo == MODO_CLIMA) { clFoco = clAberto >= 0 ? clAberto : 0; trocarModo(MODO_CLIMAS); }
    else if (modo == MODO_CLIMAS && exsvAtivo) {
      /* F-04/I1-06: a resposta que veio da ilha volta para a tela de origem
         (a Home, com o foco no alvo de origem ou no primeiro visivel), nao
         para os climas. */
      if (exsvAtivo == EXSV_RESPOSTA && exsvDaIlha) sair = 1;
      exsvDaIlha = 0;
      exsvAtivo = EXSV_NADA;
      exsvFoco = -1;
      exsvCarregado = 0;
      exDockFoco = -1;
    } else sair = 1;
    return;
  }
  // OK segurado repete o KEYDOWN: so o primeiro toque vale (#187).
  if (ehOk(k) && e->key.repeat) return;
  if (modo == MODO_CLIMAS) eventoClimas(k);
  else if (modo == MODO_CLIMA) eventoClima(k);
  else eventoViz(k);
}

// PONTEIRO (#99). Mesmas variaveis das setas; o OK do clique segue o caminho
// de sempre (abrir clima, puxar o fio, descer pela toca). So zera a animacao
// do foco quando ele de fato troca.
static void ponteiroDockSense(int i, int b) {
  (void)b;
  if (modo != MODO_CLIMAS || i < 0 || i >= EX_DOCK_N || exDockFoco == i) return;
  exDockFoco = i;
}
static void ponteiroClimas(int i, int b) {
  (void)b;
  if (modo != MODO_CLIMAS || i < 0 || i >= climas.n || (i == clFoco && exDockFoco < 0)) return;
  exDockFoco = -1;
  clFoco = i;
}
static void ponteiroClima(int linha, int col) {
#ifdef NV_TOUCH_UI
  if (linha >= 0 && linha < 2) toquerol_limpar(&toqueCa[linha]);
#endif
  if (modo != MODO_CLIMA || linha < 0 || linha > 1 || col < 0 || col >= caN[linha]) return;
  if (linha == caLinha && caCol[linha] == col) return;
  caLinha = linha; caCol[linha] = col;
}
static void ponteiroViz(int linha, int col) {
#ifdef NV_TOUCH_UI
  int g[MAPA_VIZ_GRUPOS], n = gruposVisiveis(g);
  if (linha >= 0 && linha < n) toquerol_limpar(&toqueVz[g[linha]]);
#endif
  if (modo != MODO_VIZ || (linha == vzLinha && (linha < 0 || col == vzCol))) return;
  vzLinha = linha; vzCol = linha < 0 ? 0 : col;
  if (linha >= 0) vizAjustarFoco();
  abrindo = 0;
}

// --- desenho: comum ----------------------------------------------------------------

// O CEU ASSADO NOS EFEITOS LEVES (gpunivel.h, nivel >= 1). O GFX_CEU e um
// hash por pixel em tela cheia: MEDIDO na TCL Smart TV Pro (Mali-G52, GPU
// timer, 06/10/2026) a Explorar parada custava 27,6 ms por quadro (36 fps),
// ~20 ms deles o ceu. Com efeitos leves ele e pintado UMA vez no FBO do
// snapshot (gfx_snap_*) e cada quadro copia o assado: as estrelas param de
// cintilar e de derivar — e uma troca de aparencia, so nesse nivel. Refaz
// quando a cor de acento muda ou quando outro desenho usou o FBO
// (gfx_snap_geracao); dentro de um snapshot (painel de log) desenha direto.
static void desenharFundo(void) {
  float ar, ag, ab;
  static int ceuPronto; static unsigned ceuGer; static float ceuCor[3], ceuTempo;
  ajustes_acento(&ar, &ag, &ab);
  if (gfx_efeitos_leves() && gfx_snap_ok() && !gfx_snap_ativo()) {
    if (!ceuPronto || ceuGer != gfx_snap_geracao() ||
        ceuCor[0] != ar || ceuCor[1] != ag || ceuCor[2] != ab) {
      ceuTempo = tempo;
      gfx_snap_comecar();
      gfx_sem_recorte();
      gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_CEU, ceuTempo,
               ceuTempo * 0.35f, 0, 0, ar, ag, ab, 1.0f);
      gfx_snap_terminar();
      ceuGer = gfx_snap_geracao(); ceuPronto = 1;
      ceuCor[0] = ar; ceuCor[1] = ag; ceuCor[2] = ab;
    }
    gfx_snap_desenhar();
    return;
  }
  ceuPronto = 0;
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_CEU, tempo,
           tempo * 0.35f, 0, 0, ar, ag, ab, 1.0f);
}

static void desenharTitulo(const char *sub) {
  float x = 48.0f;   /* F-06..F-13: titulo na mesma margem de 48 da barra e da grade */
  // Layout Dinamica: o nome da tela esta na pilula da barra (menu.h).
  if (!menu_pilula_titulo()) {
    TxtLinha t = txt_linha(TXT_TITULO2, i18n("Explorar"), 246, 246, 248, 255);
    txt_desenhar(t, x, 54.0f);
  }
  if (sub && sub[0]) {
    TxtLinha s = txt_linha_corta(TXT_BODY, sub, 180, 184, 198, 255, EX_DIR - x);
    txt_desenhar(s, x, 128.0f);
  }
}

// --- desenho: grade de climas ----------------------------------------------------

#ifdef NV_TOUCH_UI
static int climaColunas(void) {
  if (!telefoneui_ativo()) return EX_CL_COLS;
  int cols=NV_TELA_H > NV_TELA_W ? 2 : 3;
  float maior=0;
  for(int i=0;i<climas.n;i++) for(int descricao=0;descricao<2;descricao++) {
    const char *p=i18n(descricao ? mapa_clima_descricao(climas.c[i].id) : mapa_clima_nome(climas.c[i].id));
    while(*p) {
      if(*p==' ' || *p=='\n') { p++; continue; }
      char palavra[128]; size_t n=txt_token_tam(p);
      if(!n)break;
      size_t copia=n<sizeof palavra-1 ? n : sizeof palavra-1;
      memcpy(palavra,p,copia); palavra[copia]=0;
      maior=fmaxf(maior,txt_largura(descricao ? TXT_HEADLINE : TXT_TITULO3,palavra));
      p+=n;
    }
  }
  while(cols>1 && (EX_DIR-ajustes_conteudo_x()-EX_CL_GAP*(cols-1))/cols-48<maior)cols--;
  return cols;
}

static float climaBlocoTelefone(TxtEstilo estilo,const char *s,int r,int g,int b,
                               float x,float y,float w,float leading,float a) {
  // Keep a translated compound word complete even when one phone column is
  // too narrow. Insert hard breaks at UTF-8 boundaries; never remove letters.
  char texto[512];size_t usado=0;const char *p=i18n(s);
  while(*p && usado<sizeof texto-1) {
    if(*p==' ' || *p=='\n') {texto[usado++]=*p++;continue;}
    size_t n=txt_token_tam(p), ini=0;
    if(!n)break;
    char palavra[512];
    if(n<sizeof palavra && n<sizeof texto-usado) {
      memcpy(palavra,p,n);palavra[n]=0;
      if(txt_largura(estilo,palavra)<=w) {
        memcpy(texto+usado,p,n);usado+=n;p+=n;continue;
      }
    }
    while(ini<n && usado<sizeof texto-1) {
      char trecho[512];size_t fim=ini, cabe=ini;
      while(fim<n) {
        size_t proximo=fim+1;
        while(proximo<n && ((unsigned char)p[proximo]&0xc0)==0x80)proximo++;
        size_t tam=proximo-ini;
        if(tam>=sizeof trecho)break;
        memcpy(trecho,p+ini,tam);trecho[tam]=0;
        if(txt_largura(estilo,trecho)>w && cabe>ini)break;
        cabe=proximo;fim=proximo;
      }
      if(cabe<=ini)break;
      size_t tam=cabe-ini;
      if(tam>sizeof texto-1-usado)tam=sizeof texto-1-usado;
      memcpy(texto+usado,p+ini,tam);usado+=tam;ini=cabe;
      if(ini<n && usado<sizeof texto-1)texto[usado++]='\n';
    }
    p+=n;
  }
  texto[usado]=0;
  return txt_bloco(estilo,texto,r,g,b,x,y,w,leading,a,0);
}

static float climaConteudoTelefone(const MapaClima *c, float x, float y, float w, float a) {
  float inicio = y;
  char s[96];
  float tituloH=climaBlocoTelefone(TXT_TITULO3,mapa_clima_nome(c->id),246,246,248,x,y,w,58,a);
  y+=tituloH+12;
  float descricaoH=climaBlocoTelefone(TXT_HEADLINE,mapa_clima_descricao(c->id),186,190,202,x,y,w,48,a);
  y+=descricaoH+20;
  float contagemH=0, afinidadeH=0;
  if (c->n > 0) {
    if (a > 0) for (int k=0;k<c->n && k<3;k++)
      cartaz(&c->itens[k],(GfxRect){x+50*k,y,84,126},0,a);
    y += 142;
    snprintf(s,sizeof s,i18n(c->total==1 ? "%d título · você viu %d" : "%d títulos · você viu %d"),c->total,c->vistos);
    contagemH=climaBlocoTelefone(TXT_HEADLINE,s,196,200,212,x,y,w,48,a);y+=contagemH;
    if (c->afinidade > 0) {
      int tr,tg,tb; tintaAcento(&tr,&tg,&tb);
      snprintf(s,sizeof s,i18n("%d%% do que você viu"),c->afinidade);
      afinidadeH=climaBlocoTelefone(TXT_HEADLINE,s,tr,tg,tb,x,y+8,w,48,a);y+=8+afinidadeH;
    }
  } else {
    contagemH=climaBlocoTelefone(TXT_HEADLINE,"Nada deste clima no seu catálogo ainda",150,154,168,x,y,w,48,a);
    y+=contagemH;
  }
  return y-inicio;
}

static float exClTopo(void);

static int climaGradeTelefone(GfxRect *cards) {
  int cols=climaColunas(), linhas=(climas.n+cols-1)/cols;
  float x=ajustes_conteudo_x(), w=(EX_DIR-x-EX_CL_GAP*(cols-1))/cols, y=exClTopo();
  for(int l=0;l<linhas;l++) {
    float h=384;
    for(int c=0;c<cols && l*cols+c<climas.n;c++)
      h=fmaxf(h,48+climaConteudoTelefone(&climas.c[l*cols+c],0,0,w-48,0));
    for(int c=0;c<cols && l*cols+c<climas.n;c++)
      cards[l*cols+c]=(GfxRect){x+c*(w+EX_CL_GAP),y,w,h};
    y+=h+EX_CL_GAP;
  }
  return climas.n;
}

static void climasRetomarFoco(void) {
  if (toquerol_livre(&toqueCl) && telefoneui_ativo() && climas.n>0) {
    GfxRect cards[MAPA_CLIMA_N]; climaGradeTelefone(cards);
    int cols=climaColunas(), col=clFoco%cols, escolhido=clFoco;
    float melhor=1e9f, centro=(exClTopo()+NV_TELA_H-80)*.5f;
    for(int i=col;i<climas.n;i+=cols) {
      float d=fabsf(cards[i].y-clRolar+cards[i].h*.5f-centro);
      if(d<melhor) { melhor=d; escolhido=i; }
    }
    clFoco=escolhido;
  }
  toquerol_limpar(&toqueCl);
}

static void desenharClimasTelefone(void) {
  GfxRect cards[MAPA_CLIMA_N]; int n=climaGradeTelefone(cards);
  float x=ajustes_conteudo_x(), baixo=NV_TELA_H-80, topo=exClTopo();
  desenharTitulo(i18n("Escolha um clima e puxe o fio de uma história"));
  if(n<=0 || cat_n()<=0) {
    txt_bloco(TXT_TITULO3,i18n("Os climas aparecem quando o catálogo carregar"),236,238,244,x,500,EX_DIR-x,58,1,0);
    return;
  }
  float max=fmaxf(0,cards[n-1].y+cards[n-1].h-baixo);
  if(!toquerol_livre(&toqueCl) && clFoco>=0 && clFoco<n) {
    if(cards[clFoco].y-clRolar<topo)clRolar=cards[clFoco].y-topo;
    if(cards[clFoco].y+cards[clFoco].h-clRolar>baixo)clRolar=cards[clFoco].y+cards[clFoco].h-baixo;
  }
  clRolar=anim_clamp(clRolar,0,max);
  toquerol_vincular(&toqueCl,(GfxRect){x-10,topo-10,EX_DIR-x+20,baixo-topo+10},gfx_escala(),0,max,1,&clRolar);
  ponteiro_rolagem(toqueExplorarRolar);
  gfx_recorte(x-10,topo-10,EX_DIR-x+20,baixo-topo+10);
  for(int i=0;i<n;i++) {
    float e=ajustes_animacoes_reduzidas() ? 1 : suave((entrada-.04f*i)/.45f);
    float f=foco_vivo(&clFoco,i,i==clFoco);
    GfxRect r=cards[i]; r.y+=18*(1-e)-clRolar;
    if(e<=.01f || r.y+r.h<topo-10 || r.y>=baixo)continue;
    float y0=fmaxf(r.y,topo-10), y1=fminf(r.y+r.h,baixo);
    if(y1>y0)ponteiro_alvo(r.x,y0,r.w,y1-y0,ponteiroClimas,NULL,i,0);
    if(f>0)r=crescer(r,.03f*f);
    painelComFoco(r,18/r.h,f,e);
    climaConteudoTelefone(&climas.c[i],r.x+24,r.y+24,r.w-48,e);
  }
  gfx_sem_recorte();
}
#endif

static float exClTopo(void) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) return 212.0f;
#endif
  return EX_CL_TOPO;
}

// --- VISAO SENSE INLINE (refs/zmqSv, refs/dTDdm) --------------------------
//
// A dock fica no TOPO da tela (sem o titulo "Explorar" nem a grade de climas)
// e o resultado do chip ativo ocupa o miolo: cabecalho curto em uma linha,
// os chips de acao do mix ("Aleatório", "Fixar na Home") e a grade de
// cartazes reais do catalogo, 7 por linha, com titulo e meta embaixo de cada
// um. Nada disto abre a tela cheia do farolachaui: ela continua servindo os
// fluxos de voz e de busca, que nao tem mockup proprio nesta fileira.

#define EXSV_COLS   7
#define EXSV_GRIDE_Y 244.0f
#define EXSV_LABEL_H 66.0f

static int exsvN(void) {
  if (exsvAtivo == EXSV_RESPOSTA) return exsvResN;
  if (exsvAtivo == EXSV_ACHAR) return exsvNAchados;
  if (exsvAtivo == EXSV_MIX) return exsvMix.n;
  return 0;
}

static int exsvIndiceCat(int i) {
  if (exsvAtivo == EXSV_RESPOSTA && i >= 0 && i < exsvResN) return exsvResIdx[i];
  if (exsvAtivo == EXSV_ACHAR && i >= 0 && i < exsvNAchados)
    return exsvAchados[i].indice;
  if (exsvAtivo == EXSV_MIX && i >= 0 && i < exsvMix.n)
    return exsvMix.itens[i].catIdx;
  return -1;
}

static const CatItem *exsvItem(int i) {
  int idx = exsvIndiceCat(i);
  if (idx < 0 || idx >= cat_n() || cat_revisao() != exsvRev) return NULL;
  return cat_item(idx);
}

static void exsvCarregar(void) {
  unsigned rev = cat_revisao();
  if (exsvCarregado && rev == exsvRev) return;
  exsvRev = rev;
  exsvCarregado = 1;
  exsvNAchados = 0;
  memset(&exsvMix, 0, sizeof exsvMix);
  if (exsvAtivo == EXSV_RESPOSTA) {
    /* catalogo trocou: re-resolve cada titulo pela identidade, tira o que sumiu */
    int k = 0;
    for (int i = 0; i < exsvResN; i++) {
      int ix = exsvResImdb[i][0] ? cat_indice_por_imdb(exsvResImdb[i]) : -1;
      if (ix < 0) continue;
      exsvResIdx[k] = ix;
      if (k != i) memcpy(exsvResImdb[k], exsvResImdb[i], sizeof exsvResImdb[k]);
      k++;
    }
    exsvResN = k;
  } else if (exsvAtivo == EXSV_ACHAR) {
    exsvNAchados = farolacha_listar_rev((FarolAchaTipo)exsvTipo, 0,
                                        exsvAchados, EXSV_MAX, exsvSemente, NULL);
  } else if (exsvAtivo == EXSV_MIX && sensemix_sortear && sensepolitica_atual) {
    SensePoliticaSnap snap;
    memset(&snap, 0, sizeof snap);
    sensepolitica_atual(&snap);
    sensemix_sortear((SenseMixTipo)exsvTipo, exsvSemente, &snap.pol, &exsvMix);
  }
  // A copia nova pode ser menor que a anterior: o foco nunca fica fora.
  if (exsvFoco >= EXSV_FOCO_GRID && exsvFoco - EXSV_FOCO_GRID >= exsvN())
    exsvFoco = exsvN() > 0 ? EXSV_FOCO_GRID + exsvN() - 1 : EXSV_FOCO_ACAO;
}

static void exsvAbrir(int modoSense, int arg) {
  exsvAtivo = (modoSense == EX_SENSE_MIXES) ? EXSV_MIX : EXSV_ACHAR;
  exsvTipo = (exsvAtivo == EXSV_MIX)
           ? ((arg >= 0 && arg < SENSE_MIX_N) ? arg : SENSE_MIX_COMEDIA)
           : ((arg >= EX_FA_CURTO && arg <= EX_FA_SURPRESA) ? arg : EX_FA_NAO_VI);
  exsvSemente = 20260120u + (unsigned)exsvTipo * 977u;
  exsvFixada[0] = 0;
  exsvCarregado = 0;
  exsvFoco = -1;
  exsvCarregar();
  if (modo != MODO_CLIMAS) trocarModo(MODO_CLIMAS);
}

static void exsvTitulo(char *dst, size_t cap) {
  if (exsvAtivo == EXSV_MIX) {
    snprintf(dst, cap, "%s", i18n("Mix de hoje \xc2\xb7 do Sense"));
    return;
  }
  if (exsvTipo == EX_FA_NAO_VI)
    snprintf(dst, cap, i18n("Falta ver \xc2\xb7 %d t\xc3\xadtulos nos seus servi\xc3\xa7os"), exsvN());
  else
    snprintf(dst, cap, "%s \xc2\xb7 %d", i18n(farolacha_rotulo((FarolAchaTipo)exsvTipo)), exsvN());
}

// Legenda embaixo do cartaz, na leitura curta dos refs: filme leva a duracao
// ("2h07"), serie leva "ano · Series".
static void exsvLegenda(const CatItem *ci, char *dst, size_t cap) {
  int min = 0, ano = 0;
  const char *p;
  if (!ci) { dst[0] = 0; return; }
  dst[0] = 0;
  if (!strcmp(ci->tipo, "series") || !strcmp(ci->tipo, "show")) {
    if (sscanf(ci->meta, "%d", &ano) == 1 && ano > 1900)
      snprintf(dst, cap, "%d \xc2\xb7 %s", ano, i18n("Série"));
    else
      snprintf(dst, cap, "%s", i18n("Série"));
    return;
  }
  min = farolacha_minutos_meta(ci->meta);
  if (min >= 60 && min % 60) snprintf(dst, cap, i18n("%d h %d min"), min / 60, min % 60);   /* F-04: "1 h 46 min", "3 h" */
  else if (min >= 60) snprintf(dst, cap, i18n("%d h"), min / 60);
  else if (min > 0)
    snprintf(dst, cap, i18n("%d min"), min);
  else {
    for (p = ci->meta; *p; p++) {
      if (*p >= '0' && *p <= '9' && sscanf(p, "%d", &ano) == 1 && ano > 1900) {
        snprintf(dst, cap, "%d", ano);
        return;
      }
    }
  }
}

// O nome sob o cartaz: o que sai apaga antes de o do vizinho acender.
static float exNomeA(float f) { return anim_clamp(2.0f * f - 1.0f, 0.0f, 1.0f); }

static void exsvCartaz(const CatItem *ci, GfxRect r, float f, float a) {
  const char *url = ci ? posterprov_card(ci->imdb, ci->tmdb, ci->tipo, ci->poster) : NULL;
  float raio = 19.0f / r.w;   /* F-04: raio 19 */
  GLuint t = url && url[0] ? tex_obter_larg(url, EX_TEX_LARG) : 0;
  if (f > 0.01f)
    gfx_rect((GfxRect){ r.x - 40.0f, r.y - 20.0f, r.w + 80.0f, r.h + 80.0f }, 0,
             GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.5f * f * a);
  foco_anel(r, raio, f, a);
  float k = arte_chega(url, t != 0, SDL_GetTicks());
  if (k < 1.0f) gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(r, t, GFX_CARD, f, 0, 0, raio, 1, 1, 1, a * k);
    gfx_tex_aspect_atual = 0.0f;
  }
}

static float exsvDockY(void) { return exsvAtivo ? 48.0f : EX_DOCK_Y; }
static void exMarcaSense(GfxRect r, float a);
static int exsvIndiceBarra(void);
static void exFundoArte(const char *url, float e);
static void desenharDockSense(float x0);

static void exsvEmbaralhar(void);
static void exsvFixarHome(void);

static void ponteiroInlineAcao(int focoId, int b) {
  (void)b;
  if (modo != MODO_CLIMAS || !exsvAtivo) return;
  exDockFoco = -1;
  exsvFoco = focoId;
}

static void ativarInlineAcao(int focoId, int b) {
  (void)b;
  if (modo != MODO_CLIMAS || !exsvAtivo) return;
  exDockFoco = -1;
  exsvFoco = focoId;
  if (focoId == EXSV_FOCO_ACAO) exsvEmbaralhar();
  else exsvFixarHome();
}

static void ponteiroInlineCard(int idx, int b) {
  (void)b;
  if (modo != MODO_CLIMAS || !exsvAtivo || idx < 0 || idx >= exsvN()) return;
  exDockFoco = -1;
  exsvFoco = EXSV_FOCO_GRID + idx;
}

/* F-05/F-18/F-20: acoes do Mix em (48,219), 56 de altura, vao 16; a focada
 * e a pilula clara #F2F6FF com tinta #101827 (aro so com Contorno). */
static void exsvChipAcao(GfxRect r, const char *rotulo, int ehChave, const char *icone, int emFoco, float a) {
  float f = foco_vivo(&exsvFoco, ehChave, emFoco);
  float cr = anim_mistura(0xF6, 0x10, f) / 255.0f, cg = anim_mistura(0xF7, 0x18, f) / 255.0f, cb = anim_mistura(0xFB, 0x27, f) / 255.0f;
  TxtLinha l = ehChave ? txt_linha(TXT_G21B, rotulo, 255, 255, 255, 255) : txt_linha_bruta(TXT_G21B, rotulo, 255, 255, 255, 255);
  if (emFoco) exAcaoMov.toqueEsc = foco_vivo_toque(&exsvFoco, ehChave, 1);
  GfxTransforma tr = movfoco_ini(r, movfoco_pose(&exAcaoMov, ehChave ? 0 : 1, MOVF_BOTAO));
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_2A2F3D), 0.92f * (1.0f - f) * a);
  if (f > 0.0f) {
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_F2F6FF), f * a);
    if (ajustes_vidro_contorno()) gfx_anel_fora(r, 0.5f, 3.0f, 2.0f, 1, 1, 1, 0.9f * f * a);
  }
  if (icone) {
    gfx_icone((GfxRect){ r.x + 24.0f, r.y + (r.h - 20.0f) * 0.5f, 20.0f, 20.0f }, icone, cr, cg, cb, a);
    txt_desenhar_tom(l, r.x + 54.0f, r.y + (r.h - (float)l.h) * 0.5f, cr, cg, cb, a);
  } else txt_desenhar_tom(l, r.x + (r.w - (float)l.w) * 0.5f, r.y + (r.h - (float)l.h) * 0.5f, cr, cg, cb, a);
  movfoco_fim(tr);
}
static float exsvChipLarg(const char *rot, int ehChave) {
  return (float)(ehChave ? txt_largura(TXT_G21B, i18n(rot)) : txt_largura(TXT_G21B, rot)) + 78.0f;
}

/* F-04: arte panoramica de uma obra elegivel em (410,0) 1510 x 740 a 75 %,
 * escurecida para a esquerda e para baixo ate o fundo #080B12. No Mix de duas
 * linhas, a cor difusa da primeira capa (textura pequena ampliada) a 25 %. */
static void exsvFundo(float e) {
  const CatItem *ci = exsvN() > 0 ? exsvItem(0) : NULL;
  int mix = exsvAtivo == EXSV_MIX && exsvN() > 7;
  if (ci && !mix && ci->backdrop[0]) { exFundoArte(ci->backdrop, e); return; }
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_HOME21_C_080B12), e);
  if (ci && mix) {
    const char *url = posterprov_card(ci->imdb, ci->tmdb, ci->tipo, ci->poster);
    GLuint t = url && url[0] ? tex_obter_larg(url, EX_TEX_LARG) : 0;
    if (t) gfx_rect((GfxRect){ -200.0f, -300.0f, NV_TELA_W + 400.0f, NV_TELA_H + 600.0f }, t, GFX_FUNDO, 7.0f, 0, 0, 0.0f, 0, 0, 0, 0.25f * e);
  }
}

/* fundo de pagina com uma arte: (410,0) 1510 x 740 a 75 %, escurecida para a
 * esquerda e para baixo ate #080B12 (F-04, F-06, F-08, F-10). F-06M: a arte
 * anterior fica ate a proxima estar pronta e as duas cruzam em 240 ms; a
 * textura so e pedida, nunca baixada por quadro. */
/* A pagina que surge: reduzida, so a fusao de 120 ms. */
static float exSurge(float dur) {
  return ajustes_animacoes_reduzidas() ? anim_clamp(entrada / 0.12f, 0.0f, 1.0f) : suave(entrada / dur);
}
static void exFundoDesenhar(GLuint t, const char *url, float al) {
  GfxRect ar = { 410.0f, 0.0f, 1510.0f, 740.0f };
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(ar, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, al);
  gfx_tex_aspect_atual = 0.0f;
}
static void exFundoArte(const char *url, float e) {
  static char atual[NV_ARTE_URL_MAX], antes[NV_ARTE_URL_MAX];
  static Uint32 tTroca;
  GLuint tNova, tVelha = 0;
  float u = 1.0f, al, dur = ajustes_animacoes_reduzidas() ? 120.0f : 240.0f;
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_HOME21_C_080B12), e);
  tNova = url && url[0] ? tex_obter_larg(url, 1510.0f) : 0;
  if (tTroca) u = anim_clamp((float)(SDL_GetTicks() - tTroca) / dur, 0.0f, 1.0f);
  /* no meio de uma troca a proxima espera: recomecar daqui saltava a antiga para cheia */
  if (tNova && u >= 1.0f && strcmp(url, atual)) {
    snprintf(antes, sizeof antes, "%s", atual);
    snprintf(atual, sizeof atual, "%s", url);
    tTroca = SDL_GetTicks();
    u = 0.0f;
  }
  tNova = atual[0] ? tex_obter_larg(atual, 1510.0f) : 0;
  if (antes[0] && u < 1.0f) tVelha = tex_obter_larg(antes, 1510.0f);
  if (!tNova && !tVelha) return;
  /* a nova entra por cima; a antiga pesa o que falta para a soma ficar em 75 % sempre */
  al = 0.75f * u;
  if (tVelha) exFundoDesenhar(tVelha, antes, e * 0.75f * (1.0f - u) / (1.0f - al));
  if (tNova) exFundoDesenhar(tNova, atual, e * al);
  { GfxRect ar = { 410.0f, 0.0f, 1510.0f, 740.0f };
    { float pos[3] = { 0.0f, 0.45f, 1.0f };
      unsigned cor[3] = { NV_C_HOME21_C_080B12, NV_C_HOME21_C_080B12B0, NV_C_HOME21_C_080B1230 };
      gfx_degrade(ar, 0, 1, 3, pos, cor); }
    { float pos[2] = { 0.0f, 1.0f };
      unsigned cor[2] = { NV_C_HOME21_C_080B1200, NV_C_HOME21_C_080B12 };
      gfx_degrade((GfxRect){ ar.x, 300.0f, ar.w, 440.0f }, 0, 0, 2, pos, cor); } }
}

/* Depois da entrada o #080B12 acima cobre a tela inteira: o ceu por baixo nao
 * aparece e era o desenho mais caro da Explorar na TCL. */
static int exFundoCobre(void) {
  float dur = modo == MODO_CLIMA ? 0.24f : 0.35f;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) return 0;
#endif
  if (ajustes_animacoes_reduzidas()) dur = 0.12f;
  if (entrada < dur) return 0;
  if (modo == MODO_CLIMA) return clAberto >= 0 && clAberto < climas.n;
  if (modo == MODO_CLIMAS)
    return exsvAtivo || (climas.n > 0 && clFoco >= 0 && clFoco < climas.n && climas.c[clFoco].n > 0);
  return modo == MODO_VIZ;
}

/* F-04M/F-05M: titulo, acoes e fileiras entram em 115, 160 e 205 ms, 260 ms cada */
static float exEtapa(float atraso) {
  float u;
  if (ajustes_animacoes_reduzidas()) return exSurge(0.12f);
  u = (entrada - atraso) / 0.26f;
  if (u <= 0.0f) return 0.0f;
  if (u >= 1.0f) return 1.0f;
  return 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
}
static void desenharSenseInline(float x0) {
  char titulo[160], sub[160];
  float e = exEtapa(0.115f), velha = 0.0f;
  int i, n, mix = exsvAtivo == EXSV_MIX;
  float pw, ph, y0, passoV;
  (void)x0;
  exsvCarregar();
  n = exsvN();
  /* cabecalho: marca 36 em (48,158), titulo 44/600 em (97,149), complemento 23/400 */
  if (exsvAtivo == EXSV_RESPOSTA) {
    snprintf(titulo, sizeof titulo, "%s", exsvResTit);
    snprintf(sub, sizeof sub, i18n(n == 1 ? "%d título" : "%d títulos"), n);
  } else if (mix) { snprintf(titulo, sizeof titulo, "%s", i18n("Mix de hoje")); snprintf(sub, sizeof sub, "%s", i18n("Do Sense")); }
  else {
    snprintf(titulo, sizeof titulo, "%s", exsvTipo == EX_FA_NAO_VI ? i18n("Falta ver") : i18n(farolacha_rotulo((FarolAchaTipo)exsvTipo)));
    if (exsvTipo == EX_FA_NAO_VI) snprintf(sub, sizeof sub, i18n(n == 1 ? "%d título nos seus serviços" : "%d títulos nos seus serviços"), n);
    else if (exsvTipo == EX_FA_CURTO) snprintf(sub, sizeof sub, i18n(n == 1 ? "%d título · Até 100 min" : "%d títulos · Até 100 min"), n);
    else snprintf(sub, sizeof sub, i18n(n == 1 ? "%d título" : "%d títulos"), n);
  }
  exMarcaSense((GfxRect){ 48.0f, 158.0f, 36.0f, 36.0f }, e);
  { TxtLinha t = txt_linha_corta_bruta(TXT_EX_TIT, titulo, 0xF6, 0xF7, 0xFB, 255, EX_DIR - 97.0f - 200.0f);
    TxtLinha c = txt_linha_corta_bruta(TXT_EX_SUB, sub, 0xC9, 0xD1, 0xE0, 255, EX_DIR - 97.0f - (float)t.w - 43.0f);
    txt_desenhar_alpha(t, 97.0f, 149.0f, e);
    txt_desenhar_alpha(c, 97.0f + (float)t.w + 43.0f, 149.0f + ((float)t.h - (float)c.h) * 0.5f + 3.0f, e); }
  e = exEtapa(0.160f);
  if (mix) {
    int focShuf = exsvFoco == EXSV_FOCO_ACAO, focPin = exsvFoco == EXSV_FOCO_ACAO + 1;
    const char *lblPin = exsvFixada[0] ? i18n("Tirar da Home") : i18n("Fixar na Home");
    float w1 = exsvChipLarg("Aleatório", 1), w2 = exsvChipLarg(lblPin, 0);
    GfxRect r1 = { 48.0f, 219.0f, w1, 56.0f }, r2 = { 48.0f + w1 + 16.0f, 219.0f, w2, 56.0f };
    exsvChipAcao(r1, "Aleatório", 1, "aj_shuffle", focShuf, e);
    exsvChipAcao(r2, lblPin, 0, exsvFixada[0] ? "aj_pin-off" : "aj_pin", focPin, e);
    ponteiro_alvo(r1.x, r1.y, r1.w, r1.h, ponteiroInlineAcao, ativarInlineAcao, EXSV_FOCO_ACAO, 0);
    if (n > 0) ponteiro_alvo(r2.x, r2.y, r2.w, r2.h, ponteiroInlineAcao, ativarInlineAcao, EXSV_FOCO_ACAO + 1, 0);
  }
  if (n <= 0) {   /* F-17: vazio no meio, a acao continua acima */
    TxtLinha v = txt_linha(TXT_SENSE_TIT, "Nada encontrado", 0xF6, 0xF7, 0xFB, 255);
    TxtLinha d = txt_linha(TXT_EX_SUB, "Tente outra opção acima.", 0xC9, 0xD1, 0xE0, 255);
    exMarcaSense((GfxRect){ (NV_TELA_W - 56.0f) * 0.5f, 470.0f, 56.0f, 56.0f }, e);
    txt_desenhar_alpha(v, (NV_TELA_W - (float)v.w) * 0.5f, 548.0f, e);
    txt_desenhar_alpha(d, (NV_TELA_W - (float)d.w) * 0.5f, 600.0f, e);
    return;
  }
  e = exEtapa(0.205f);
  { float eg = e;   /* F-18M: capas e metadados dissolvem juntos em 200 ms; acoes ficam */
    if (!ajustes_animacoes_reduzidas() && exsvTrocaT && SDL_GetTicks() - exsvTrocaT < 200u) {
      float u = (float)(SDL_GetTicks() - exsvTrocaT) / 200.0f;
      eg = e * u * u * (3.0f - 2.0f * u);
      velha = e * (1.0f - u);
    }
    e = eg; }
  /* sete colunas: x = 48 + round(j * (1824 - w) / 6). Filtros 216 x 324 em
     y=224 passo 407; Mix 202 x 303 em y=302 passo 386 (uma linha: 232 x 348). */
  if (mix) { if (n <= 7) { pw = 232.0f; ph = 348.0f; } else { pw = 202.0f; ph = 303.0f; } y0 = 302.0f; passoV = 386.0f; }
  else { pw = 216.0f; ph = 324.0f; y0 = 224.0f; passoV = 407.0f; }
  // O sorteio anterior apaga por baixo enquanto o novo acende: a grade nunca some.
  for (i = 0; velha > 0.0f && i < exsvVelhoN && exsvVelhoRev == cat_revisao(); i++) {
    const CatItem *ci = exsvVelho[i] >= 0 && exsvVelho[i] < cat_n() ? cat_item(exsvVelho[i]) : NULL;
    if (ci) exsvCartaz(ci, (GfxRect){ 48.0f + roundf((float)(i % EXSV_COLS) * (1824.0f - pw) / 6.0f),
                                      y0 + (float)(i / EXSV_COLS) * passoV, pw, ph }, 0.0f, velha);
  }
  for (i = 0; i < n && i < EXSV_MAX; i++) {
    const CatItem *ci = exsvItem(i);
    int col = i % EXSV_COLS, lin = i / EXSV_COLS;
    GfxRect r = { 48.0f + roundf((float)col * (1824.0f - pw) / 6.0f), y0 + (float)lin * passoV, pw, ph };
    int sel = exsvFoco == EXSV_FOCO_GRID + i;
    char leg[64];
    if (!ci) continue;
    { GfxTransforma tr = exItem(&exsvFoco, 100 + i, r, sel, NV_FOCUS_SCALE);   // so a capa: o nome fica parado
      exsvCartaz(ci, r, foco_vivo(&exsvFoco, 100 + i, sel), e);
      gfx_transforma_por(tr); }
    ponteiro_alvo(r.x, r.y, r.w, r.h + EXSV_LABEL_H, ponteiroInlineCard, NULL, i, 0);
    { TxtLinha l = txt_linha_corta_bruta(TXT_G21B, ci->titulo, 0xF6, 0xF7, 0xFB, 255, pw);
      txt_desenhar_alpha(l, r.x, r.y + r.h + 12.0f, e); }
    exsvLegenda(ci, leg, sizeof leg);
    if (leg[0]) {
      TxtLinha l = txt_linha_corta_bruta(TXT_EX_META, leg, 0xAD, 0xBA, 0xD0, 255, pw);
      txt_desenhar_alpha(l, r.x, r.y + r.h + 42.0f, e);
    }
  }
}

// Embaralha de verdade: outra semente, outro sorteio deterministico.
static void exsvEmbaralhar(void) {
  exsvTrocaT = SDL_GetTicks();
  exsvVelhoRev = cat_revisao();
  for (exsvVelhoN = 0; exsvVelhoN < exsvN() && exsvVelhoN < EXSV_MAX; exsvVelhoN++) exsvVelho[exsvVelhoN] = exsvIndiceCat(exsvVelhoN);
  exsvSemente = exsvSemente * 1664525u + 1013904223u;
  exsvCarregado = 0;
  exsvFixada[0] = 0;
  exsvCarregar();
  exsvFoco = EXSV_FOCO_ACAO;
}

// Fixa o mix como fileira do usuario na Home (mesmo caminho do farolachaui);
// chamando de novo, desfaz.
static void exsvFixarHome(void) {
  if (!sensemix_para_usr_itens || !farol_fileira_usuario_criar_estrito ||
      !sensemix_titulo_pt || !sensemix_tag_fileira) return;
  if (exsvFixada[0]) {
    extern int farol_fileira_usuario_remover(const char *chave) __attribute__((weak));
    /* F-20: so limpa a chave quando a remocao confirmou (retorno 1); na
       falha preserva chave, rotulo e foco para nova tentativa */
    if (farol_fileira_usuario_remover && farol_fileira_usuario_remover(exsvFixada) == 1)
      exsvFixada[0] = 0;
    return;
  }
  { FarolUsrItem usr[FAROL_USR_FIL_ITENS];
    char chave[64] = "";
    int ni, st, ja = 0;
    ni = sensemix_para_usr_itens(&exsvMix, usr, FAROL_USR_FIL_ITENS);
    if (ni <= 0) return;
    st = farol_fileira_usuario_criar_estrito(i18n(sensemix_titulo_pt((SenseMixTipo)exsvTipo)),
                                             sensemix_tag_fileira((SenseMixTipo)exsvTipo),
                                             usr, ni, chave, sizeof chave, &ja);
    if (st == FAROL_USR_OK) snprintf(exsvFixada, sizeof exsvFixada, "%s", chave); }
}

// Eventos da visao inline, chamados por eventoClimas quando a dock NAO esta
// focada. O foco desce da dock para os chips de acao do mix (quando existem)
// ou direto para a grade; da primeira linha da grade volta para cima.
static int exsvTemAcoes(void) { return exsvAtivo == EXSV_MIX; }

static void exsvDescerDaDock(void) {
  if (exsvTemAcoes()) exsvFoco = EXSV_FOCO_ACAO;
  else if (exsvN() > 0) exsvFoco = EXSV_FOCO_GRID;
}

static void exsvEvento(SDL_Keycode k) {
  int n = exsvN();
  int idx = exsvFoco >= EXSV_FOCO_GRID ? exsvFoco - EXSV_FOCO_GRID : -1;
  if (exsvFoco == EXSV_FOCO_ACAO || exsvFoco == EXSV_FOCO_ACAO + 1) {
    if (k == SDLK_LEFT) {
      if (exsvFoco == EXSV_FOCO_ACAO) { sair = 1; return; }
      exsvFoco = EXSV_FOCO_ACAO;
    } else if (k == SDLK_RIGHT) {
      if (exsvFoco == EXSV_FOCO_ACAO) exsvFoco = EXSV_FOCO_ACAO + 1;
      else movfoco_borda(&exAcaoMov, 1);
    } else if (k == SDLK_UP) {
      exsvFoco = -1;
      exDockFoco = exsvIndiceBarra() >= 1 ? exsvIndiceBarra() : 1;
      return;
    } else if (k == SDLK_DOWN) {
      if (n > 0) exsvFoco = EXSV_FOCO_GRID;
      else anim_borda_bater(&exBordaY, 1.0f);
    } else if (ehOk(k)) {
      if (exsvFoco == EXSV_FOCO_ACAO) exsvEmbaralhar();
      else exsvFixarHome();
      return;
    } else return;
    return;
  }
  if (idx >= 0) {
    int col = idx % EXSV_COLS;
    if (k == SDLK_LEFT) {
      if (col == 0) { sair = 1; return; }
      exsvFoco--;
    } else if (k == SDLK_RIGHT) {
      if (col < EXSV_COLS - 1 && idx + 1 < n) exsvFoco++;
      else anim_borda_bater(&exBordaX, 1.0f);
    } else if (k == SDLK_UP) {
      if (idx >= EXSV_COLS) exsvFoco -= EXSV_COLS;
      else if (exsvTemAcoes()) {
        exsvFoco = EXSV_FOCO_ACAO + (col >= EXSV_COLS / 2 ? 1 : 0);
      } else {
        exsvFoco = -1;
        exDockFoco = exsvIndiceBarra() >= 1 ? exsvIndiceBarra() : 1;
      }
    } else if (k == SDLK_DOWN) {
      if (idx + EXSV_COLS < n) exsvFoco += EXSV_COLS;
      else anim_borda_bater(&exBordaY, 1.0f);
    } else if (ehOk(k)) {
      int ci = exsvIndiceCat(idx);
      if (ci >= 0) { pediuIndice = ci; pediuAbrir = 1; }
      return;
    } else return;
  }
}

/* F-04..F-21 (contrato ehE2c, sec. 3): a barra do Sense em (48,196), nos
 * resultados em (48,48). 979 x 72, raio 36; alvos de 56 com margens 12/8 e
 * vao 8; texto 21/600 + 24 por lado (icone 20 + 10). Glifo sem alvo no slot 0.
 * Base #303646 -> #191F2E -> #161B29. O foco e o pigmento do Sense
 * (sense-explore-button-v4), que acende no proprio alvo: nada desliza entre eles. */
static GfxRect exBarraR[EX_DOCK_N];
static int exsvIndiceBarra(void) {
  if (!exsvAtivo || exsvAtivo == EXSV_RESPOSTA) return -1;
  return exsvAtivo == EXSV_MIX ? 5 : exsvTipo == EX_FA_NAO_VI ? 3 : exsvTipo == EX_FA_SURPRESA ? 4 : 2;
}
static void exMarcaSense(GfxRect r, float a) {   /* X5: estrela branca no anel lilas */
  gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_HOME21_C_1B223A), a);
  gfx_anel(r, 0.5f, r.w * 0.09f, GFX_TOK_RGB(NV_C_HOME21_C_A4BBFF), a);
  { float k = r.w * 0.52f;
    gfx_icone((GfxRect){ r.x + (r.w - k) * 0.5f, r.y + (r.h - k) * 0.5f, k, k }, "aj_sparkle", 1, 1, 1, a); }
}
static void desenharDockSense(float x0) {
  static const char *const ROOTS[EX_DOCK_N] = {
    FT_SENSE_PEDIR, FT_SENSE_TRES_PERGUNTAS,
    FT_INTENCAO_CURTO, "Falta ver", FT_INTENCAO_SURPRESA, "Mix"
  };
  /* F-05 (dO1lT): cada acao leva o seu glifo — pergunta, relogio, olho
     fechado, surpresa, shuffle e a grade do Para agora. */
  static const char *const ICONS[EX_DOCK_N] = { "aj_sparkles", "aj_sparkles", "aj_clock", "aj_eye-off", "aj_wand-sparkles", "aj_shuffle" };
  float e = exSurge(0.35f);
  int i, red = ajustes_animacoes_reduzidas();
  float px = 76.0f, by = exsvDockY();
  GfxRect dock;
  (void)x0;
  /* F-05M (JH02o): entrada direta em 260 ms, opacidade em 170 ms, 10 px acima
     com desaceleracao cubica */
  if (exIlhaMorph && entrada > 0.6f) exIlhaMorph = 0;
  if (!red && !exIlhaMorph) {
    float u = entrada / 0.26f, ec;
    if (u > 1.0f) u = 1.0f;
    ec = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
    by -= 10.0f * (1.0f - ec);
    e = entrada / 0.17f > 1.0f ? 1.0f : entrada / 0.17f;
  }
  if (exIlhaMorph) e = anim_clamp((entrada - 0.330f) / 0.135f, 0.0f, 1.0f);   /* F-04M: a barra 330-465 ms */
  if (e <= 0.01f && !exIlhaMorph) return;
  for (i = 0; i < EX_DOCK_N; i++) {
    float w;
    if (i == 0) { exBarraR[0] = (GfxRect){ 48.0f + 12.0f, by + 8.0f, 56.0f, 56.0f }; continue; }
    w = (float)txt_largura(TXT_G21B, i18n(ROOTS[i])) + 48.0f + (ICONS[i] ? 30.0f : 0.0f);
    exBarraR[i] = (GfxRect){ 48.0f + px, by + 8.0f, w, 56.0f };
    px += w + 8.0f;
  }
  dock = (GfxRect){ 48.0f, by, px - 8.0f + 12.0f, EX_DOCK_H };
  if (exIlhaMorph) {
    /* F-04M (v3vtqv): a pilula da ilha estica ate a barra; borda esquerda ate
       362 ms, direita de 60 a 420 ms, altura junto; desaceleracao cubica */
    float ul = anim_clamp(entrada / 0.362f, 0.0f, 1.0f), ur = anim_clamp((entrada - 0.060f) / 0.360f, 0.0f, 1.0f);
    float uy = anim_clamp(entrada / 0.420f, 0.0f, 1.0f);
    float el = 1.0f - (1.0f - ul) * (1.0f - ul) * (1.0f - ul);
    float er = 1.0f - (1.0f - ur) * (1.0f - ur) * (1.0f - ur);
    float ey = 1.0f - (1.0f - uy) * (1.0f - uy) * (1.0f - uy);
    float l = exIlhaR.x + (dock.x - exIlhaR.x) * el;
    float d = exIlhaR.x + exIlhaR.w + (dock.x + dock.w - exIlhaR.x - exIlhaR.w) * er;
    float yy = exIlhaR.y + (dock.y - exIlhaR.y) * ey, hh = exIlhaR.h + (dock.h - exIlhaR.h) * ey;
    if (d < l + hh) d = l + hh;
    { GfxRect cap = { l, yy, d - l, hh };
      float ac = 1.0f - e;
      if (ac > 0.01f && !gfx_sense_fluxo(cap, hh * 0.5f, (float)SDL_GetTicks() * 0.001f * 1.48f, 4, ac))
        gfx_cor(cap, 0.5f, GFX_TOK_RGB(NV_C_SENSE_BLUE), ac); }
    if (e <= 0.01f) return;
  }
  /* halo externo 24 % (a luz ambiente do shader) e a base em degrade */
  gfx_rect((GfxRect){ dock.x - 18.0f, dock.y - 10.0f, dock.w + 36.0f, dock.h + 36.0f }, 0,
           GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.30f * e);
  { float pos[3] = { 0.0f, 0.5f, 1.0f };
    unsigned al = (unsigned)(0xF2 * e);
    unsigned cor[3] = { 0x30364600u | al, 0x191F2E00u | al, 0x161B2900u | al };
    gfx_degrade(dock, 36.0f, 0, 3, pos, cor); }
  { GfxRecorteAnt ant = gfx_recorte_dentro(dock.x, dock.y, dock.w, dock.h);
    gfx_luz_canto(dock, 0.5f, 60.0f, dock.h, 260.0f, GFX_TOK_RGB(NV_C_SENSE_VIOLET), 0.20f * e);
    gfx_luz_canto(dock, 0.5f, dock.w * 0.6f, 0.0f, 300.0f, GFX_TOK_RGB(NV_C_SENSE_BLUE), 0.14f * e);
    gfx_recorte_voltar(ant); }
  gfx_cor(exBarraR[0], 0.5f, 1, 1, 1, 0.07f * e);
  exMarcaSense((GfxRect){ exBarraR[0].x + 14.0f, exBarraR[0].y + 14.0f, 28.0f, 28.0f }, e);

  { float relogio = red ? 0.0f : (float)SDL_GetTicks() * 0.001f * 1.48f;
    for (i = 1; i < EX_DOCK_N; i++) {
      GfxRect pr = exBarraR[i];
      float f = foco_vivo(exBarraR, i, i == exDockFoco);
      ponteiro_alvo(pr.x, pr.y, pr.w, pr.h, ponteiroDockSense, NULL, i, 0);
      /* F-05 (dO1lT): o chip do filtro CONFIRMADO nao e acento — e a pilula
         cinza neutra (a "Ainda nao vi" da prancha, branco ~14 %). O acento
         fica para o pigmento do foco. */
      GfxTransforma tr = exItem(exBarraR, i, pr, i == exDockFoco, 1.0f);   // colado na barra: so afunda
      gfx_cor(pr, 0.5f, 1, 1, 1, (i == exsvIndiceBarra() ? 0.14f : 0.06f) * (1.0f - f) * e);
      if (f <= 0.01f) { gfx_transforma_por(tr); continue; }
      if (!gfx_sense_fluxo(pr, 28.0f, relogio, 4, f * e))
        gfx_cor(pr, 0.5f, GFX_TOK_RGB(NV_C_SENSE_BLUE), f * e);
      if (ajustes_vidro_contorno()) gfx_anel_fora(pr, 0.5f, 3.0f, 2.0f, 1, 1, 1, 0.9f * f * e);
      gfx_transforma_por(tr);
    }
  }
  for (i = 1; i < EX_DOCK_N; i++) {
    GfxRect pr = exBarraR[i];
    TxtLinha tl = txt_linha(TXT_G21B, ROOTS[i], 0xF6, 0xF7, 0xFB, 255);
    float tx = pr.x + 24.0f;
    GfxTransforma tr = exItem(exBarraR, i, pr, i == exDockFoco, 1.0f);
    if (ICONS[i]) {
      gfx_icone((GfxRect){ tx, pr.y + 18.0f, 20.0f, 20.0f }, ICONS[i], GFX_HEXBYTE_F(0xF6), GFX_HEXBYTE_F(0xF7), GFX_HEXBYTE_F(0xFB), e);
      tx += 30.0f;
    }
    txt_desenhar_alpha(tl, tx, pr.y + (pr.h - (float)tl.h) * 0.5f, e);
    gfx_transforma_por(tr);
  }
}

static void desenharClimas(void) {
#ifdef NV_TOUCH_UI
  if(telefoneui_ativo()) { desenharClimasTelefone(); return; }
#endif
  float x0 = ajustes_conteudo_x();
  float w = (EX_DIR - x0 - EX_CL_GAP * (EX_CL_COLS - 1)) / EX_CL_COLS;
  int i, tr, tg, tb;
  tintaAcento(&tr, &tg, &tb);
  if (exsvAtivo) {
    // A visao sense substitui o titulo e a grade de climas: a dock sobe para
    // o topo da tela e o miolo e do fluxo ativo (refs/zmqSv, refs/dTDdm).
    exsvFundo(exSurge(0.35f));
    desenharDockSense(x0);
    desenharSenseInline(x0);
    return;
  }
  /* F-06: a cena do clima focado ao fundo, escurecida */
  if (climas.n > 0 && clFoco >= 0 && clFoco < climas.n && climas.c[clFoco].n > 0)
    exFundoArte(climas.c[clFoco].itens[0].fundo, exSurge(0.35f));
  desenharTitulo(i18n("Escolha um clima e siga a história."));
  desenharDockSense(x0);
  if (climas.n <= 0 || cat_n() <= 0) {
    TxtLinha v = txt_linha(TXT_TITULO3, i18n("Os climas aparecem quando o catálogo carregar"), 236, 238, 244, 255);
    txt_desenhar(v, (NV_TELA_W - v.w) * 0.5f, 500.0f);
    return;
  }
  /* F-06 (ZHSb4): cartoes 444 x 226 em (48,282), passos 460 x 242, raio 24.
     Cena do clima ao fundo sob mascara escura da esquerda, ate tres capas
     55 x 82 em leque, "N titulos · M vistos" 21/600 e a afinidade 18/400.
     Foco: o cartao clareia e sobe a sombra; aro so com Contorno do vidro. */
  for (i = 0; i < climas.n; i++) {
    const MapaClima *c = &climas.c[i];
    int col = i % EX_CL_COLS, lin = i / EX_CL_COLS, k, nk;
    float e = anim_chegar_item(entrada, col + lin);
    int focClima = (exDockFoco < 0 && i == clFoco);
    float f = foco_vivo(&clFoco, i, focClima), a = ajustes_animacoes_reduzidas() ? exSurge(0.12f) : e;
    GfxRect r = { 48.0f + (float)col * 460.0f, 282.0f + (float)lin * 242.0f + (float)NV_MOTION_ENTER_DY * (1.0f - e), 444.0f, 226.0f };
    float rr = 24.0f / r.h;
    char s[96];
    (void)w; (void)tr; (void)tg; (void)tb;
    if (a <= 0.01f) continue;
    ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroClimas, NULL, i, 0);
    // O cartao largo cresce so ate a metade do vao (16): os vizinhos nunca se tocam.
    GfxTransforma tf = exItem(&clFoco, i, r, focClima, fminf(NV_FOCUS_SCALE, 1.0f + 16.0f / r.w));
    if (f > 0.01f) gfx_rect((GfxRect){ r.x - 30.0f, r.y - 10.0f, r.w + 60.0f, r.h + 60.0f }, 0,
                            GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.45f * f * a);
    gfx_cor(r, rr, GFX_TOK_RGB(NV_C_HOME21_C_0E1320), 0.94f * a);
    if (c->n > 0 && c->itens[0].fundo[0]) {
      GLuint t = tex_obter_larg(c->itens[0].fundo, 480.0f);
      float k = arte_chega(c->itens[0].fundo, t != 0, SDL_GetTicks());
      if (t) {
        GfxRecorteAnt ant = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
        gfx_tex_aspect_atual = tex_aspecto(c->itens[0].fundo);
        gfx_rect(r, t, GFX_CARD, 0, 0, 0, rr, 1, 1, 1, 0.55f * a * k);
        gfx_tex_aspect_atual = 0.0f;
        gfx_recorte_voltar(ant);
      }
    }
    { float pos[3] = { 0.0f, 0.55f, 1.0f };
      unsigned cor[3] = { 0x0D111D00u | (unsigned)(0xF0 * a), 0x0D111D00u | (unsigned)(0xB8 * a), 0x0D111D00u | (unsigned)(0x50 * a) };
      gfx_degrade(r, 24.0f, 1, 3, pos, cor); }
    if (f > 0.01f) gfx_cor(r, rr, 1, 1, 1, 0.07f * f * a);
    gfx_anel(r, rr, 1.0f, 1, 1, 1, (0.10f + 0.10f * f) * a);
    if (f > 0.05f && ajustes_vidro_contorno()) gfx_anel_fora(r, rr, 3.0f, 3.0f, 1, 1, 1, 0.95f * f * a);
    { TxtLinha t = txt_linha_corta(TXT_PAPEL_T28M, i18n(mapa_clima_nome(c->id)), 0xF6, 0xF7, 0xFB, 255, r.w - 48.0f);
      txt_desenhar_alpha(t, r.x + 24.0f, r.y + 36.0f - (float)t.h * 0.5f, a); }
    { TxtLinha d = txt_linha_corta(TXT_EX_META, i18n(mapa_clima_descricao(c->id)), 0xD6, 0xDB, 0xE6, 255, r.w - 48.0f);
      txt_desenhar_alpha(d, r.x + 24.0f, r.y + 70.0f - (float)d.h * 0.5f, a); }
    nk = c->n < 3 ? c->n : 3;
    for (k = nk - 1; k >= 0; k--) {   /* leque: a da frente por ultimo */
      int ord = nk == 1 ? 1 : k;
      GfxRect p = { r.x + 28.0f + 38.0f * (float)k, r.y + 112.0f, 55.0f, 82.0f };
      float ang = nk == 1 ? -0.10f : (float)(ord - 1) * 0.12f - 0.06f;
      { GfxTransforma t = gfx_transforma_ler();   // o giro nao segue a transformacao: o pivo vai junto a mao
        float gx = p.x + p.w * 0.5f, gy = p.y + p.h * 0.5f;
        if (t.on) { gx = t.ox + (gx - t.ox) * t.s + t.dx; gy = t.oy + (gy - t.oy) * t.s + t.dy; }
        gfx_girar(ang, gx, gy); }
      cartaz(&c->itens[k], p, 0.0f, a);
      gfx_anel(p, 8.0f / p.w, 1.5f, 1, 1, 1, 0.55f * a);
      gfx_sem_girar();
    }
    if (c->n == 0) {
      TxtLinha l = txt_linha_corta(TXT_EX_META, i18n("Nenhum título no seu catálogo ainda"), 0xD6, 0xDB, 0xE6, 255, r.w - 48.0f);
      txt_desenhar_alpha(l, r.x + 24.0f, r.y + 174.0f - (float)l.h * 0.5f, a);
    } else {
      float tx = r.x + 28.0f + 38.0f * (float)(nk - 1) + 55.0f + 34.0f;
      TxtLinha l;
      snprintf(s, sizeof s, i18n(c->total == 1 ? "%d título · %d visto" : "%d títulos · %d vistos"), c->total, c->vistos);
      l = txt_linha_corta(TXT_G21B, s, 0xF6, 0xF7, 0xFB, 255, r.x + r.w - 20.0f - tx);
      txt_desenhar_alpha(l, tx, r.y + 142.0f - (float)l.h * 0.5f, a);
      if (c->afinidade > 0) {
        snprintf(s, sizeof s, i18n("%d%% do que você assiste"), c->afinidade);
        l = txt_linha_corta(TXT_EX_META, s, 0xC8, 0xD0, 0xE0, 255, r.x + r.w - 20.0f - tx);
        txt_desenhar_alpha(l, tx, r.y + 173.0f - (float)l.h * 0.5f, a);
      }
    }
    gfx_transforma_por(tf);
  }

}

// --- desenho: clima aberto -------------------------------------------------------

static void fileiraClima(int linha, float y, float w, float h, float a) {
  const MapaClima *c = &climas.c[clAberto];
  float x0 = 48.0f, x, gap = 34.0f;
  int i, focada = linha == caLinha;
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { x0 = ajustes_conteudo_x(); gap = EX_CAR_GAP; }
#endif
  if (caN[linha] <= 0) return;
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqueCa[linha], (GfxRect){x0, y, EX_DIR - x0, h}, gfx_escala(),
                   0.0f, caN[linha] * (w + EX_CAR_GAP) - EX_CAR_GAP - (EX_DIR - x0), 0, &caRolar[linha]);
  ponteiro_rolagem(toqueExplorarRolar);
  if (layout_modo_mobile()) gfx_recorte(x0, 0.0f, EX_DIR - x0, NV_TELA_H);
#endif
  x = x0 - caRolar[linha];
  for (i = 0; i < caN[linha]; i++, x += w + gap) {
    const MapaObra *o = &c->itens[caIdx[linha][i]];
    int sel = focada && i == caCol[linha];
    float f;
    GfxRect r = { x, y, w, h };
    if (x + w < 0.0f || x > NV_TELA_W) continue;
    f = foco_vivo(caCol, linha * 1000 + i, sel);
#ifdef NV_TOUCH_UI
    explorarAlvoFileira(r.x, r.y, r.w, r.h, x0, EX_DIR, ponteiroClima, linha, i);
#else
    ponteiro_alvo(r.x, r.y, r.w, r.h, ponteiroClima, NULL, linha, i);
#endif
    { GfxTransforma tr = exItem(caCol, linha * 1000 + i, r, sel, NV_FOCUS_SCALE);
      cartaz(o, r, f, a);
      gfx_transforma_por(tr); }
    if (exNomeA(f) > 0.0f) {   /* W0MO5: nome sob o cartaz focado; so a capa cresce, o nome fica parado */
      TxtLinha t = txt_linha_corta_bruta(TXT_EX_META, o->titulo, 0xF6, 0xF7, 0xFB, 255, w + 120.0f);
      txt_desenhar_alpha(t, x, r.y + r.h + 10.0f, a * exNomeA(f));
    }
  }
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) gfx_sem_recorte();
#endif
}

static void desenharClima(void) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { desenharClimaTelefone(); return; }
#endif
  const MapaClima *c;
  /* F-08 (W0MO5): trilha "Explorar > Climas", titulo 44/600, descricao
     23/400, rotulos 28/500 e duas fileiras de 196 x 294 em y=297 e 711. */
  float x0 = 48.0f, a = exSurge(0.24f), caBase = 240.0f;   /* F-06M: 240 ms */
  char s[120];
  if (clAberto < 0 || clAberto >= climas.n) return;
  c = &climas.c[clAberto];
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { x0 = ajustes_conteudo_x(); caBase = 262.0f; desenharTitulo(NULL); rotuloEspacado(i18n("CLIMA"), x0, 140.0f, a); }
  else
#endif
  { const MapaObra *fo = NULL;
    if (caN[caLinha] > 0) fo = &c->itens[caIdx[caLinha][caCol[caLinha]]];
    else if (c->n > 0) fo = &c->itens[0];
    exFundoArte(fo ? fo->fundo : NULL, a);
    { TxtLinha b1 = txt_linha(TXT_EX_META, i18n("Explorar"), 0xA8, 0xB8, 0xE0, 255);
      TxtLinha b2 = txt_linha(TXT_EX_META, i18n("Climas"), 0xA8, 0xB8, 0xE0, 255);
      txt_desenhar_alpha(b1, x0, 24.0f, a);
      gfx_icone((GfxRect){ x0 + (float)b1.w + 8.0f, 24.0f + ((float)b1.h - 14.0f) * 0.5f, 14.0f, 14.0f }, "aj_chevron-right", GFX_HEXBYTE_F(0xA8), GFX_HEXBYTE_F(0xB8), GFX_HEXBYTE_F(0xE0), a);
      txt_desenhar_alpha(b2, x0 + (float)b1.w + 30.0f, 24.0f, a); } }
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) {
    float y = 168, w = EX_DIR - x0;
    y += txt_bloco_corta(TXT_TITULO3, i18n(mapa_clima_nome(c->id)), 246, 246, 248, x0, y, w, 56, a, 0) + 8;
    y += txt_bloco_corta(TXT_BODY, i18n(mapa_clima_descricao(c->id)), 186, 190, 202, x0, y, w, 36, a, 0) + 24;
    caBase = fmaxf(caBase, y);
  } else
#endif
  { TxtLinha t = txt_linha_corta(TXT_EX_TIT, i18n(mapa_clima_nome(c->id)), 0xF6, 0xF7, 0xFB, 255, 1100.0f);
    TxtLinha d = txt_linha_corta(TXT_EX_SUB, i18n(mapa_clima_descricao(c->id)), 0xD6, 0xDB, 0xE6, 255, EX_DIR - x0);
    txt_desenhar_alpha(t, x0, 52.0f, a);
    txt_desenhar_alpha(d, x0, 52.0f + (float)t.h + 6.0f, a); }
  if (c->carregando) {
    float pulso = ajustes_animacoes_reduzidas() ? 1.0f : 0.55f + 0.45f * sinf(tempo * 3.0f);
    TxtLinha l = txt_linha(TXT_CAPTION2, i18n("Buscando mais títulos…"), 170, 176, 196, 255);
    txt_desenhar_alpha(l, EX_DIR - l.w, 150.0f, pulso * a);
  }
  if (c->n == 0) {
#ifdef NV_TOUCH_UI
    if (telefoneui_ativo()) {
      txt_bloco_corta(TXT_TITULO3, i18n("Nada deste clima no seu catálogo ainda"), 236, 238, 244,
                      x0, 520, EX_DIR - x0, 56, a, 0);
    } else
#endif
    {
    TxtLinha v = txt_linha(TXT_TITULO3, i18n("Nada deste clima no seu catálogo ainda"), 236, 238, 244, 255);
    txt_desenhar_alpha(v, (NV_TELA_W - v.w) * 0.5f, 520.0f, a);
    }
  }
  if (caN[0] > 0) {
    snprintf(s, sizeof s, "%s · %d", i18n("Para descobrir"), caN[0]);
    { TxtLinha l = txt_linha_corta_bruta(TXT_PAPEL_T28M, s, 0xF6, 0xF7, 0xFB, 255, EX_DIR - x0);
      txt_desenhar_alpha(l, x0, caBase, a); }
    fileiraClima(0, caBase + 57.0f, 196.0f, 294.0f, a);
  }
  if (caN[1] > 0) {
    float y = caN[0] > 0 ? caBase + 414.0f : caBase;
    snprintf(s, sizeof s, "%s · %d", i18n("Já vistos"), caN[1]);
    { TxtLinha l = txt_linha_corta_bruta(TXT_PAPEL_T28M, s, 0xF6, 0xF7, 0xFB, 255, EX_DIR - x0);
      txt_desenhar_alpha(l, x0, y, a); }
    fileiraClima(1, y + 57.0f, 196.0f, 294.0f, a);
  }

}

// --- desenho: vizinhanca --------------------------------------------------------

// A trilha: o caminho da raiz ate o foco, com o "porque" de cada degrau entre
// eles. Sem espaco, os degraus mais antigos saem pela esquerda ("…").
/* F-10/F-11: a trilha em texto 18/400, sem pilulas: "Clima > Obra > fio >
 * Obra"; sem espaco os degraus mais antigos viram "...". */
static void desenharTrilha(float a) {
  float x = 48.0f, larg = EX_DIR - 48.0f, total = 0.0f, sep = 30.0f;
  int i, ini = 0;
  char raiz[120] = "";
  if (origem == ORIGEM_CLIMA && clAberto >= 0 && clAberto < climas.n)
    snprintf(raiz, sizeof raiz, "%s", i18n(mapa_clima_nome(climas.c[clAberto].id)));
  for (i = 0; i < nTrilha; i++) {
    total += (float)txt_largura(TXT_EX_SUB, trilha[i].obra.titulo) + sep;
    if (i > 0 && trilha[i].via[0]) total += (float)txt_largura(TXT_EX_SUB, trilha[i].via) + sep;
  }
  if (raiz[0]) total += (float)txt_largura(TXT_EX_SUB, raiz) + sep;
  while (ini < nTrilha - 1 && total > larg) {
    total -= (float)txt_largura(TXT_EX_SUB, trilha[ini].obra.titulo) + sep;
    ini++;
    if (trilha[ini].via[0]) total -= (float)txt_largura(TXT_EX_SUB, trilha[ini].via) + sep;
  }
  #define TRILHA_PASSO(txt, ult) do { \
    TxtLinha l_ = txt_linha_corta_bruta(TXT_EX_SUB, (txt), (ult) ? 0xF6 : 0xC8, (ult) ? 0xF7 : 0xD0, (ult) ? 0xFB : 0xE0, 255, 360.0f); \
    txt_desenhar_alpha(l_, x, 112.0f, a); x += (float)l_.w; \
    if (!(ult)) { gfx_icone((GfxRect){ x + 8.0f, 112.0f + ((float)l_.h - 14.0f) * 0.5f, 14.0f, 14.0f }, \
                            "aj_chevron-right", GFX_HEXBYTE_F(0xA8), GFX_HEXBYTE_F(0xB8), GFX_HEXBYTE_F(0xE0), a); x += sep; } } while (0)
  if (ini > 0) TRILHA_PASSO("…", 0);
  else if (raiz[0]) TRILHA_PASSO(raiz, nTrilha == 0);
  for (i = ini; i < nTrilha; i++) {
    if (i > ini && trilha[i].via[0]) TRILHA_PASSO(trilha[i].via, 0);
    TRILHA_PASSO(trilha[i].obra.titulo, i == nTrilha - 1);
  }
  #undef TRILHA_PASSO
}

#ifdef NV_TOUCH_UI
typedef struct {
  float escala, x, w, topo, baixo, fim, trilhaH, heroY, textoX, textoW;
  GfxRect poster, botao;
  float y[MAPA_VIZ_GRUPOS], cabH[MAPA_VIZ_GRUPOS], cardH[MAPA_VIZ_GRUPOS];
  float tituloH[MAPA_VIZ_GRUPOS][MAPA_CLIMA_ITENS], motivoH[MAPA_VIZ_GRUPOS][MAPA_CLIMA_ITENS];
  int grupos[MAPA_VIZ_GRUPOS], n;
} ExTelefonePlano;
static ExTelefonePlano exPlano;

static float telefoneClimaPasso(void) {
  float w = (EX_DIR - ajustes_conteudo_x()) / gfx_escala_ui();
  return fminf(260, w * .45f) + EX_CAR_GAP;
}
static float telefoneCardPasso(void) {
  return fminf(620, (EX_DIR - ajustes_conteudo_x()) / gfx_escala_ui()) + 24;
}
static float telefoneTexto(const char *s, float x, float y, float w, float a, int r, int g, int b) {
  return climaBlocoTelefone(TXT_HEADLINE, s, r, g, b, x, y, w, 48, a);
}
static void telefoneVisto(GfxRect r,float a) {
  float h=telefoneTexto("Visto",0,0,r.w-36,0,20,20,24);
  GfxRect selo={r.x+6,r.y+6,r.w-12,h+12};
  gfx_cor(selo,18/selo.h,GFX_TOK_RGB(NV_C_HOME21_C_EBEDF2),.92f*a);
  telefoneTexto("Visto",selo.x+12,selo.y+6,selo.w-24,a,20,20,24);
}
static void telefoneTrilha(char *s, size_t n) {
  s[0] = 0;
  int inicio = nTrilha > 2 ? nTrilha - 2 : 0;
  if (inicio > 0) snprintf(s,n,"…  ›  ");
  else if (origem == ORIGEM_CLIMA && clAberto >= 0 && clAberto < climas.n)
    snprintf(s,n,"%s  ›  ",i18n(mapa_clima_nome(climas.c[clAberto].id)));
  for (int i=inicio;i<nTrilha;i++) {
    size_t usado=strlen(s);
    snprintf(s+usado,n-usado,"%s%s%s%s",i>inicio ? "  ›  " : "",
             i>inicio ? trilha[i].via : "",i>inicio && trilha[i].via[0] ? "  ›  " : "",trilha[i].obra.titulo);
  }
}
static float telefoneHeroTexto(ExTelefonePlano *p, float y, float a) {
  float inicio=y; char meta[120];
  float th=climaBlocoTelefone(TXT_TITULO3,viz.foco.titulo,246,246,248,p->textoX,y,p->textoW,58,a);
  y+=th+12;
  metaObra(&viz.foco,meta,sizeof meta);
  float mh=telefoneTexto(meta,p->textoX,y,p->textoW,a,186,190,202);y+=mh+8;
  float gh=0;
  if(viz.generos[0]) {gh=telefoneTexto(viz.generos,p->textoX,y,p->textoW,a,160,166,182);y+=gh+8;}
  if(viz.carregando)y+=telefoneTexto("Cruzando histórias…",p->textoX,y,p->textoW,a,170,176,196)+8;
  return y-inicio;
}
static void telefoneMedir(ExTelefonePlano *p) {
  memset(p,0,sizeof *p);
  p->escala=gfx_escala_ui(); p->x=ajustes_conteudo_x()/p->escala;
  p->w=(EX_DIR-ajustes_conteudo_x())/p->escala;
  p->topo=140; p->baixo=NV_TELA_H/p->escala-40;
  float y=p->topo;
  if(modo==MODO_CLIMA) {
    const MapaClima *c=&climas.c[clAberto];
    y+=telefoneTexto("CLIMA",0,0,p->w,0,170,176,196)+12;
    y+=climaBlocoTelefone(TXT_TITULO3,mapa_clima_nome(c->id),246,246,248,0,0,p->w,58,0)+8;
    y+=telefoneTexto(mapa_clima_descricao(c->id),0,0,p->w,0,186,190,202)+32;
    if(c->carregando)y+=telefoneTexto("Buscando mais títulos…",0,0,p->w,0,170,176,196)+16;
    float pw=telefoneClimaPasso()-EX_CAR_GAP;
    for(int l=0;l<2;l++)if(caN[l]>0) {
      char s[120];snprintf(s,sizeof s,"%s   ·   %d",i18n(l ? "VOCÊ JÁ VIU" : "PARA DESCOBRIR"),caN[l]);
      p->y[l]=y;p->cabH[l]=telefoneTexto(s,0,0,p->w,0,170,176,196);
      p->cardH[l]=pw*1.5f+16;
      for(int i=0;i<caN[l];i++) {
        p->tituloH[l][i]=telefoneTexto(c->itens[caIdx[l][i]].titulo,0,0,pw,0,240,241,245);
        p->cardH[l]=fmaxf(p->cardH[l],pw*1.5f+16+p->tituloH[l][i]);
      }
      y+=p->cabH[l]+16+p->cardH[l]+32; p->n++;
    }
    if(!p->n)y+=climaBlocoTelefone(TXT_TITULO3,"Nada deste clima no seu catálogo ainda",236,238,244,0,0,p->w,58,0);
  } else {
    char trilhaTexto[1024];telefoneTrilha(trilhaTexto,sizeof trilhaTexto);
    p->trilhaH=telefoneTexto(trilhaTexto,0,0,p->w,0,170,176,196);
    y+=p->trilhaH+28;p->heroY=y;
    p->poster=(GfxRect){p->x,y,180,270};p->textoX=p->x+204;p->textoW=p->w-204;
    float textoH=telefoneHeroTexto(p,0,0);
    float botaoH=fmaxf(128,48+telefoneTexto(abrindo ? "Abrindo…" : "Abrir título",0,0,p->textoW-48,0,240,241,245));
    p->botao=(GfxRect){p->textoX,y+textoH+20,p->textoW,botaoH};
    y+=fmaxf(270,textoH+20+botaoH)+40;
    p->n=gruposVisiveis(p->grupos);
    float cw=telefoneCardPasso()-24, tw=cw-204;
    for(int l=0;l<p->n;l++) {
      const MapaVizGrupo *g=&viz.g[p->grupos[l]];char cab[140];cabecalhoGrupo(g,cab,sizeof cab);
      p->y[l]=y;p->cabH[l]=telefoneTexto(cab,0,0,p->w,0,236,238,244);
      if(g->tipo==MAPA_GR_AMIGOS && g->sub[0])p->cabH[l]+=8+telefoneTexto(g->sub,0,0,p->w,0,170,176,196);
      p->cardH[l]=264;
      for(int i=0;i<g->n;i++) {
        char pq[140];porque(g,&g->itens[i],pq,sizeof pq);
        p->tituloH[l][i]=telefoneTexto(g->itens[i].obra.titulo,0,0,tw,0,240,241,245);
        p->motivoH[l][i]=telefoneTexto(pq,0,0,tw,0,170,176,196);
        p->cardH[l]=fmaxf(p->cardH[l],24+p->tituloH[l][i]+12+p->motivoH[l][i]);
      }
      y+=p->cabH[l]+16+p->cardH[l]+32;
    }
    if(!p->n)y+=telefoneTexto("Nenhum vizinho no catálogo ainda",0,0,p->w,0,220,222,230);
  }
  p->fim=y;
}
static void telefoneRetomarFoco(void) {
  if(!toquerol_livre(&toquePagina) || exPlano.n<=0)return;
  float centro=(exPlano.topo+exPlano.baixo)*.5f, melhor=1e9f;int linha=-1;
  for(int l=0;l<MAPA_VIZ_GRUPOS;l++)if(exPlano.cardH[l]>0) {
    float d=fabsf(exPlano.y[l]-exPagina+exPlano.cabH[l]+16+exPlano.cardH[l]*.5f-centro);
    if(d<melhor){melhor=d;linha=l;}
  }
  if(linha>=0) {if(modo==MODO_CLIMA)caLinha=linha;else vzLinha=linha;}
}
static void telefoneAlvo(GfxRect r, PonteiroFn f, int linha, int col) {
  float x0=fmaxf(r.x,exPlano.x),x1=fminf(r.x+r.w,exPlano.x+exPlano.w);
  float y0=fmaxf(r.y,exPlano.topo),y1=fminf(r.y+r.h,exPlano.baixo);
  if(x1>x0 && y1>y0)ponteiro_alvo(x0,y0,x1-x0,y1-y0,f,NULL,linha,col);
}
static void telefoneRecorte(float x,float y,float w,float h) {
  float y0=fmaxf(y,exPlano.topo),y1=fminf(y+h,exPlano.baixo);
  gfx_recorte(x,y0,w,fmaxf(0,y1-y0));
}
static void telefonePaginaVincular(void) {
  float max=fmaxf(0,exPlano.fim-exPlano.baixo);
  if(exPaginaRestaurar) {
    exPagina=exPaginaDesejada;
    int pronto=modo==MODO_CLIMA ? !climas.c[clAberto].carregando :
      nTrilha>0 && !viz.carregando && !strcmp(viz.foco.imdb,trilha[nTrilha-1].obra.imdb) &&
      !strcmp(viz.foco.tipo,trilha[nTrilha-1].obra.tipo) && viz.foco.tmdb==trilha[nTrilha-1].obra.tmdb &&
      !strcmp(viz.foco.titulo,trilha[nTrilha-1].obra.titulo);
    if(pronto)exPaginaRestaurar=0;
  }
  if(exNavegar) {
    int l=modo==MODO_CLIMA ? caLinha : vzLinha;
    float y,h;
    if(l<0){y=exPlano.botao.y;h=exPlano.botao.h;}
    else {y=exPlano.y[l];h=exPlano.cabH[l]+16+exPlano.cardH[l];}
    if(y-exPagina<exPlano.topo)exPagina=y-exPlano.topo;
    if(y+h-exPagina>exPlano.baixo)exPagina=y+h-exPlano.baixo;
    exNavegar=0;
  }
  exPagina=anim_clamp(exPagina,0,max);
  toquerol_vincular(&toquePagina,(GfxRect){exPlano.x,exPlano.topo,exPlano.w,exPlano.baixo-exPlano.topo},
                   exPlano.escala,0,max,1,&exPagina);
  ponteiro_rolagem(toqueExplorarRolar);
}
static float telefoneComecar(void) {
  float anterior=gfx_escala_entrar();telefoneMedir(&exPlano);telefonePaginaVincular();
  if(!menu_pilula_titulo()) {
    TxtLinha titulo=txt_linha(TXT_TITULO2,i18n("Explorar"),246,246,248,255);
    txt_desenhar(titulo,exPlano.x,54);
  }
  return anterior;
}
static void desenharClimaTelefone(void) {
  if(clAberto<0 || clAberto>=climas.n)return;
  float anterior=telefoneComecar(),a=ajustes_animacoes_reduzidas()?1:suave(entrada/.4f);
  const MapaClima *c=&climas.c[clAberto];
  float x=exPlano.x,y=exPlano.topo-exPagina,pw=telefoneClimaPasso()-EX_CAR_GAP,ph=pw*1.5f;
  telefoneRecorte(x,exPlano.topo,exPlano.w,exPlano.baixo-exPlano.topo);
  y+=telefoneTexto("CLIMA",x,y,exPlano.w,a,170,176,196)+12;
  y+=climaBlocoTelefone(TXT_TITULO3,mapa_clima_nome(c->id),246,246,248,x,y,exPlano.w,58,a)+8;
  y+=telefoneTexto(mapa_clima_descricao(c->id),x,y,exPlano.w,a,186,190,202)+32;
  if(c->carregando)y+=telefoneTexto("Buscando mais títulos…",x,y,exPlano.w,a,170,176,196)+16;
  if(!exPlano.n)climaBlocoTelefone(TXT_TITULO3,"Nada deste clima no seu catálogo ainda",236,238,244,x,y,exPlano.w,58,a);
  gfx_sem_recorte();
  for(int l=0;l<2;l++)if(caN[l]>0) {
    char s[120];snprintf(s,sizeof s,"%s   ·   %d",i18n(l ? "VOCÊ JÁ VIU" : "PARA DESCOBRIR"),caN[l]);
    float hy=exPlano.y[l]-exPagina,cy=hy+exPlano.cabH[l]+16;
    if(hy+exPlano.cabH[l]+16+exPlano.cardH[l]<exPlano.topo || hy>exPlano.baixo)continue;
    telefoneRecorte(x,exPlano.topo,exPlano.w,exPlano.baixo-exPlano.topo);
    telefoneTexto(s,x,hy,exPlano.w,a,170,176,196);
    gfx_sem_recorte();
    float max=fmaxf(0,caN[l]*telefoneClimaPasso()-EX_CAR_GAP-exPlano.w);
    caRolar[l]=anim_clamp(caRolar[l],0,max);
    float y0=fmaxf(cy,exPlano.topo),y1=fminf(cy+exPlano.cardH[l],exPlano.baixo);
    if(y1>y0)toquerol_vincular(&toqueCa[l],(GfxRect){x,y0,exPlano.w,y1-y0},exPlano.escala,0,max,0,&caRolar[l]);
    telefoneRecorte(x,cy,exPlano.w,exPlano.cardH[l]);
    for(int i=0;i<caN[l];i++) {
      float px=x+i*telefoneClimaPasso()-caRolar[l];
      if(px+pw<=x || px>=x+exPlano.w)continue;
      const MapaObra *o=&c->itens[caIdx[l][i]];GfxRect r={px,cy,pw,exPlano.cardH[l]};
      telefoneAlvo(r,ponteiroClima,l,i);
      cartaz(o,(GfxRect){px,cy,pw,ph},foco_vivo(caCol,l*1000+i,l==caLinha && i==caCol[l]),a);
      telefoneTexto(o->titulo,px,cy+ph+16,pw,a,240,241,245);
    }
    gfx_sem_recorte();
  }
  gfx_escala_sair(anterior);
}
static void desenharVizTelefone(void) {
  float anterior=telefoneComecar(),a=ajustes_animacoes_reduzidas()?1:suave(entrada/.35f),x=exPlano.x;
  char s[1024];telefoneTrilha(s,sizeof s);
  telefoneRecorte(x,exPlano.topo,exPlano.w,exPlano.baixo-exPlano.topo);
  telefoneTexto(s,x,exPlano.topo-exPagina,exPlano.w,1,170,176,196);
  GfxRect poster=exPlano.poster;poster.y-=exPagina;cartaz(&viz.foco,poster,0,a);
  if(viz.focoVisto)telefoneVisto(poster,a);
  telefoneHeroTexto(&exPlano,exPlano.heroY-exPagina,a);
  GfxRect b=exPlano.botao;b.y-=exPagina;telefoneAlvo(b,ponteiroViz,-1,0);
  float ar,ag,ab;ajustes_acento(&ar,&ag,&ab);
  gfx_cor(b,22/b.h,vzLinha<0?ar:.14f,vzLinha<0?ag:.15f,vzLinha<0?ab:.17f,a);
  const char *rot=abrindo ? "Abrindo…" : "Abrir título";
  float rotH=telefoneTexto(rot,0,0,b.w-48,0,240,241,245);
  telefoneTexto(rot,b.x+24,b.y+(b.h-rotH)*.5f,b.w-48,a,240,241,245);
  gfx_sem_recorte();
  float cw=telefoneCardPasso()-24,tw=cw-204;
  for(int l=0;l<exPlano.n;l++) {
    int grupo=exPlano.grupos[l];const MapaVizGrupo *g=&viz.g[grupo];char cab[140];cabecalhoGrupo(g,cab,sizeof cab);
    float hy=exPlano.y[l]-exPagina,cy=hy+exPlano.cabH[l]+16;
    if(hy+exPlano.cabH[l]+16+exPlano.cardH[l]<exPlano.topo || hy>exPlano.baixo)continue;
    telefoneRecorte(x,exPlano.topo,exPlano.w,exPlano.baixo-exPlano.topo);
    float cabH=telefoneTexto(cab,x,hy,exPlano.w,a,236,238,244);
    if(g->tipo==MAPA_GR_AMIGOS && g->sub[0])telefoneTexto(g->sub,x,hy+cabH+8,exPlano.w,a,170,176,196);
    gfx_sem_recorte();
    float max=fmaxf(0,g->n*telefoneCardPasso()-24-exPlano.w),*offset=&toqueVzOffset[grupo];
    if(!toquerol_livre(&toqueVz[grupo]) && vzLinha==l) {
      float pos=vzCol*telefoneCardPasso();
      if(pos<*offset)*offset=pos;
      if(pos+cw>*offset+exPlano.w)*offset=pos+cw-exPlano.w;
    }
    *offset=anim_clamp(*offset,0,max);
    float y0=fmaxf(cy,exPlano.topo),y1=fminf(cy+exPlano.cardH[l],exPlano.baixo);
    if(y1>y0)toquerol_vincular(&toqueVz[grupo],(GfxRect){x,y0,exPlano.w,y1-y0},exPlano.escala,0,max,0,offset);
    telefoneRecorte(x,cy,exPlano.w,exPlano.cardH[l]);
    for(int i=0;i<g->n;i++) {
      GfxRect r={x+i*telefoneCardPasso()-*offset,cy,cw,exPlano.cardH[l]};
      if(r.x+r.w<=x || r.x>=x+exPlano.w)continue;
      const MapaVizItem *it=&g->itens[i];int sel=l==vzLinha && i==vzCol;
      telefoneAlvo(r,ponteiroViz,l,i);
      if(sel)painel(r,16/r.h,a*.8f);
      GfxRect p={r.x+12,r.y+12,160,240};cartaz(&it->obra,p,foco_vivo(&vzCol,l*1000+i,sel),a);if(it->visto)telefoneVisto(p,a);
      float th=telefoneTexto(it->obra.titulo,r.x+184,r.y+12,tw,a,240,241,245),ty=r.y+12+th+12;
      char pq[140];porque(g,it,pq,sizeof pq);telefoneTexto(pq,r.x+184,ty,tw,a,170,176,196);
    }
    gfx_sem_recorte();
  }
  if(!exPlano.n) {
    telefoneRecorte(x,exPlano.topo,exPlano.w,exPlano.baixo-exPlano.topo);
    telefoneTexto("Nenhum vizinho no catálogo ainda",x,exPlano.botao.y+exPlano.botao.h+40-exPagina,exPlano.w,a,220,222,230);
    gfx_sem_recorte();
  }
  gfx_escala_sair(anterior);
}
#endif

/* F-10/F-11 (i1D18S/zQVU5): a obra em x=48 (cartaz 344 x 516, titulo 44/600,
 * meta 23/400, generos 18/400, Abrir titulo 344 x 60) e os grupos em x=468:
 * rotulo 28/500 e cartazes 196 x 294 de passo 230, grupos de 416 em 416.
 * O cartaz focado mostra o nome e o porque logo abaixo. */
static void desenharVizTV(float a) {
  const MapaObra *o = &viz.foco;
  char meta[120];
  float f = foco_vivo(&vzLinha, 0, vzLinha < 0);
  GfxRect p = { 48.0f, 196.0f, 344.0f, 516.0f };
  float y;
  exFundoArte(o->fundo, a);
  desenharTitulo(NULL);
  desenharTrilha(1.0f);
  cartaz(o, p, 0.0f, a);
  if (viz.focoVisto) seloVisto(p, a);
  y = p.y + p.h + 28.0f;
  y += txt_bloco_corta_bruto(TXT_EX_TIT, o->titulo, 0xF6, 0xF7, 0xFB, 48.0f, y, 344.0f, 52.0f, a, 2) + 6.0f;
  metaObra(o, meta, sizeof meta);
  { TxtLinha l = txt_linha_corta(TXT_EX_SUB, meta, 0xD6, 0xDB, 0xE6, 255, 344.0f);
    txt_desenhar_alpha(l, 48.0f, y, a); y += (float)l.h + 8.0f; }
  if (viz.generos[0]) {
    TxtLinha l = txt_linha_corta(TXT_EX_META, viz.generos, 0xAD, 0xBA, 0xD0, 255, 344.0f);
    txt_desenhar_alpha(l, 48.0f, y, a);
  }
  { const char *rot = i18n(abrindo ? "Abrindo…" : "Abrir título");
    GfxRect bt = { 48.0f, 936.0f, 344.0f, 60.0f };
    TxtLinha l = txt_linha_bruta(TXT_G21B, rot, 255, 255, 255, 255);
    ponteiro_alvo(bt.x, bt.y, bt.w, bt.h, ponteiroViz, NULL, -1, 0);
    GfxTransforma tr = exItem(&vzLinha, 0, bt, vzLinha < 0, NV_FOCUS_SCALE);
    gfx_cor(bt, 0.5f, GFX_HEXBYTE_F(0x2A) + (0xF2 - 0x2A) / 255.0f * f, GFX_HEXBYTE_F(0x2F) + (0xF6 - 0x2F) / 255.0f * f,
            GFX_HEXBYTE_F(0x3D) + (0xFF - 0x3D) / 255.0f * f, 0.95f * a);
    if (f > 0.05f && ajustes_vidro_contorno()) gfx_anel_fora(bt, 0.5f, 3.0f, 2.0f, 1, 1, 1, f * a);
    txt_desenhar_tom(l, bt.x + (bt.w - (float)l.w) * 0.5f, bt.y + (bt.h - (float)l.h) * 0.5f,
                     anim_mistura(0xF6, 0x10, f) / 255.0f, anim_mistura(0xF7, 0x18, f) / 255.0f,
                     anim_mistura(0xFB, 0x27, f) / 255.0f, a);
    gfx_transforma_por(tr); }

  { int g[MAPA_VIZ_GRUPOS], n = gruposVisiveis(g), li, i;
    float x0 = 468.0f, larg = EX_DIR - x0;
    float yOff = vzRolY;
    if (viz.carregando && n == 0) {
      float pulso = ajustes_animacoes_reduzidas() ? 1.0f : 0.55f + 0.45f * sinf(tempo * 3.0f);
      TxtLinha l = txt_linha(TXT_SENSE_TIT, i18n("Cruzando histórias…"), 0xF6, 0xF7, 0xFB, 255);
      exMarcaSense((GfxRect){ x0 + (larg - 56.0f) * 0.5f, 470.0f, 56.0f, 56.0f }, a);
      txt_desenhar_alpha(l, x0 + (larg - (float)l.w) * 0.5f, 548.0f, pulso * a);
      return;
    }
    if (n == 0) {   /* F-13: so a ficha */
      TxtLinha l = txt_linha(TXT_SENSE_TIT, i18n("Nenhum título relacionado no seu catálogo ainda"), 0xF6, 0xF7, 0xFB, 255);
      exMarcaSense((GfxRect){ x0 + (larg - 56.0f) * 0.5f, 470.0f, 56.0f, 56.0f }, a);
      txt_desenhar_alpha(l, x0 + (larg - (float)l.w) * 0.5f, 548.0f, a);
      return;
    }
    for (li = 0; li < n; li++) {
      const MapaVizGrupo *gr = &viz.g[g[li]];
      float e = anim_chegar_item(entrada, li);
      float ae = a * e, gy = 196.0f + (float)li * 416.0f - yOff + (float)NV_MOTION_ENTER_DY * (1.0f - e), off = vzRolX[li];
      char cab[140];
      ae *= anim_clamp((gy - 40.0f) / 120.0f, 0.0f, 1.0f);   // some antes de alcancar a ilha
      if (ae <= 0.01f || gy > NV_TELA_H) continue;
      cabecalhoGrupo(gr, cab, sizeof cab);
      { TxtLinha l = txt_linha_corta(TXT_PAPEL_T28M, cab, 0xF6, 0xF7, 0xFB, 255, larg);
        txt_desenhar_alpha(l, x0, gy, ae); }
      { GfxRecorteAnt ant = gfx_recorte_dentro(x0 - 12.0f, gy + 40.0f, larg + 24.0f, 380.0f);
      for (i = 0; i < gr->n; i++) {
        const MapaVizItem *it = &gr->itens[i];
        int sel = vzLinha == li && vzCol == i;
        float fi;
        GfxRect pp = { x0 + (float)i * 230.0f - off, gy + 56.0f, 196.0f, 294.0f };
        if (pp.x + pp.w < x0 - 12.0f || pp.x > EX_DIR + 12.0f) continue;
        fi = foco_vivo(&vzCol, li * 1000 + i, sel);
        ponteiro_alvo(pp.x, pp.y, pp.w, pp.h, ponteiroViz, NULL, li, i);
        { GfxTransforma tr = exItem(&vzCol, li * 1000 + i, pp, sel, NV_FOCUS_SCALE);
          cartaz(&it->obra, pp, fi, ae);
          if (it->visto) seloVisto(pp, ae);
          gfx_transforma_por(tr); }
        if (exNomeA(fi) > 0.0f) {
          float an = ae * exNomeA(fi);
          char pq[140];
          TxtLinha t = txt_linha_corta_bruta(TXT_EX_META, it->obra.titulo, 0xF6, 0xF7, 0xFB, 255, 300.0f);
          porque(gr, it, pq, sizeof pq);
          txt_desenhar_alpha(t, pp.x, pp.y + pp.h + 10.0f, an);
          { TxtLinha q = txt_linha_corta_bruta(TXT_EX_META, pq, 0xAD, 0xBA, 0xD0, 255, 420.0f);
            txt_desenhar_alpha(q, pp.x + (float)t.w + 18.0f, pp.y + pp.h + 10.0f, an); }
        }
      }
      gfx_recorte_voltar(ant); }
    } }
}

static void desenharViz(void) {
#ifdef NV_TOUCH_UI
  if (telefoneui_ativo()) { desenharVizTelefone(); return; }
#endif
  float a = exSurge(0.24f);   /* F-06M: 240 ms */
  desenharVizTV(a);
}

// --- ciclo ------------------------------------------------------------------------

void explorar_iniciar(void) {
#ifdef NV_TOUCH_UI
  exPagina = caPagina = 0; toquePagina = (ToqueRolagem){0}; toquePaginaAtiva = exNavegar = 0;
  exPaginaRestaurar=0;exPaginaDesejada=0;
  clRolar=0; toqueCl=(ToqueRolagem){0};
#endif
  sair = pediuAbrir = abrindo = pediuRelogio = pediuEpT = pediuEpE = 0;
  tempo = 0.0f;
  memset(&climas, 0, sizeof climas);
  climasRev = 0;
  climasCat = 0;
  clFoco = 0;
  clAberto = -1;
  exDockFoco = -1;
  exSenseConsentPend = 0;
  exSenseConsentArg = 0;
  for (int i = 0; i < EX_DOCK_N; i++) exDockAnim[i] = 0.0f;
  exsvAtivo = EXSV_NADA; exsvFoco = -1; exsvCarregado = 0; exsvFixada[0] = 0;
  nTrilha = 0;
  origem = ORIGEM_NADA;
  trocarModo(MODO_CLIMAS);
  mapa_climas_pedir();
  if (mapa_climas_copiar(&climas, &climasRev)) climasCat = cat_revisao();
  if (paraagoraHabilitado()) paraagora_iniciar();
}

// Na TV a obra entra pela ficha e o selo do Farol pela trilha dele; a toca
// antiga fica no telefone.
static int abrirNaTv(const MapaObra *o, const char *fio, int fioGenero, long fioId) {
  return paraagoraHabilitado() && paraagora_abrir_obra(o, fio, fioGenero, fioId);
}

void explorar_abrir_titulo(const MapaObra *o) {
  pediuRelogio = 0;
  if (abrirNaTv(o, NULL, 0, 0)) return;
  paraagora_encerrar();
  if (!o || !o->titulo[0]) return;
  if (climas.n == 0) {
    mapa_climas_pedir();
    if (mapa_climas_copiar(&climas, &climasRev)) climasCat = cat_revisao();
  }
  clAberto = -1;
  comecarToca(o, ORIGEM_DETALHE, NULL, 0, 0);
}

// Variante do selo do Farol: a toca comeca no titulo ja descendo pelo fio
// (tema ou genero) que o selo carrega — `temaEhGenero` separa os dois e vai
// ate a publicacao remota do Mapa. Fio vazio sem id cai no caminho generico.
void explorar_abrir_titulo_selo(const MapaObra *o, const char *temaFio, int temaEhGenero,
                                long generoId) {
  if ((!temaFio || !temaFio[0]) && (!temaEhGenero || generoId <= 0)) {
    explorar_abrir_titulo(o);
    return;
  }
  pediuRelogio = 0;
  if (abrirNaTv(o, temaFio, temaEhGenero, generoId)) return;
  paraagora_encerrar();
  if (!o || !o->titulo[0]) return;
  if (climas.n == 0) { mapa_climas_pedir(); mapa_climas_copiar(&climas, &climasRev); }
  clAberto = -1;
  comecarToca(o, ORIGEM_DETALHE, temaFio, temaEhGenero, generoId);
}

void explorar_abrir_titulo_fio(const MapaObra *o, const char *temaFio, int temaEhGenero) {
  explorar_abrir_titulo_selo(o, temaFio, temaEhGenero, 0);
}

void explorar_abrir_sense(int modoSense, int arg) {
  if (paraagoraHabilitado() && modoSense != EX_SENSE_PEDIR) {
    paraagora_abrir_aba(modoSense == EX_SENSE_PERGUNTAS ? 0 : modoSense == EX_SENSE_MIXES ? 4
                        : arg == EX_FA_NAO_VI ? 2 : arg == EX_FA_SURPRESA ? 3 : 1, modoSense == EX_SENSE_MIXES ? arg : -1);
    return;
  }
  paraagora_encerrar();
  exDockFoco = (modoSense == EX_SENSE_PEDIR) ? 0
             : (modoSense == EX_SENSE_PERGUNTAS) ? 1
             : (modoSense == EX_SENSE_MIXES) ? 5
             : (arg == EX_FA_NAO_VI ? 3 : arg == EX_FA_SURPRESA ? 4 : 2);
  if ((modoSense == EX_SENSE_PEDIR || modoSense == EX_SENSE_PERGUNTAS) &&
      farolconsent_deve_perguntar && farolconsent_deve_perguntar() == 1 &&
      !(perfil_infantil_ativo && perfil_infantil_ativo()) && farolconsentui_abrir) {
    exSenseConsentPend = modoSense;
    exSenseConsentArg = arg;
    farolconsentui_abrir();
    return;
  }
  exSenseConsentPend = 0;
  exSenseConsentArg = 0;
  // PARIDADE PENCIL (P0 #11): "Ainda não vi"/"Curto"/"Me surpreenda"/"Mixes"
  // abrem a visao INLINE do Explorar, com a dock no topo (refs/zmqSv,
  // refs/dTDdm). A tela cheia do farolachaui continua servindo os resultados
  // dos fluxos de voz e busca, que nao tem mockup nesta fileira.
  if (modoSense == EX_SENSE_ACHAR || modoSense == EX_SENSE_MIXES) {
    exsvAbrir(modoSense, arg);
    return;
  }
  entrarModoSense(modoSense, arg);
}

int explorar_resultados_ativos(void) { return exsvAtivo != EXSV_NADA; }

/* F-04: OK na ilha com uma resposta de titulos pronta abre os resultados aqui;
 * a pilula da ilha (`origem`) vira a barra em 465 ms (F-04M). */
void explorar_abrir_resposta(const char *titulo, const int *catIdx, int n, GfxRect origem) {
  if (paraagoraHabilitado()) { paraagora_abrir_resposta(titulo, catIdx, n); return; }
  paraagora_encerrar();
  int i;
  exsvResN = 0;
  for (i = 0; i < n && exsvResN < EXSV_MAX; i++) {
    const CatItem *ci = catIdx[i] >= 0 && catIdx[i] < cat_n() ? cat_item(catIdx[i]) : NULL;
    if (!ci) continue;
    exsvResIdx[exsvResN] = catIdx[i];
    snprintf(exsvResImdb[exsvResN], sizeof exsvResImdb[0], "%s", ci->imdb);
    exsvResN++;
  }
  snprintf(exsvResTit, sizeof exsvResTit, "%s", titulo && titulo[0] ? titulo : i18n("Resposta do Sense"));
  exsvAtivo = EXSV_RESPOSTA;
  exsvFixada[0] = 0;
  exsvRev = cat_revisao();
  exsvCarregado = 1;
  exsvFoco = exsvResN > 0 ? EXSV_FOCO_GRID : -1;
  exDockFoco = exsvResN > 0 ? -1 : 1;
  trocarModo(MODO_CLIMAS);
  exIlhaR = origem;
  exIlhaMorph = !ajustes_animacoes_reduzidas() && origem.w > 1.0f;
  exsvDaIlha = 1;
}

void explorar_encerrar(void) {
  paraagora_encerrar();
  pediuRelogio = 0;
  pediuAbrir = 0;
  pediuEpT = 0;
  pediuEpE = 0;
  sair = 0;
  exDockFoco = -1;
  exSenseConsentPend = 0;
  exSenseConsentArg = 0;
  exsvAtivo = EXSV_NADA; exsvFoco = -1; exsvCarregado = 0; exsvFixada[0] = 0; exsvDaIlha = 0;
  if (farolescolhaui_fechar) farolescolhaui_fechar();
  if (companionui_busca_reset) companionui_busca_reset();
  if (farolvozui_fechar) farolvozui_fechar();
}

void explorar_atualizar(float dt, Uint32 agora) {
  if (paraagoraHabilitado() && paraagora_ativo()) { paraagora_atualizar(dt, agora); return; }
  int reduzida = ajustes_animacoes_reduzidas();
  (void)agora;
  if (farolconsentui_atualizar) farolconsentui_atualizar(dt);
  verificarPendenciaConsent();
  anim_borda_passo(&exBordaX, dt, reduzida); anim_borda_passo(&exBordaY, dt, reduzida);
  movfoco_passo(&exAcaoMov, exDockFoco < 0 && exsvFoco >= EXSV_FOCO_ACAO && exsvFoco < EXSV_FOCO_GRID ? exsvFoco - EXSV_FOCO_ACAO : -1, 0, dt);
  for (int i = 0; i < EX_DOCK_N; i++) {
    float alvo = (modo == MODO_CLIMAS && exDockFoco == i) ? 1.0f : 0.0f;
    exDockAnim[i] = reduzida ? alvo : anim_mola(exDockAnim[i], alvo, dt, 14.0f);
  }
  if (modo == MODO_SENSE_ACHAR && farolachaui_atualizar) farolachaui_atualizar(dt, agora);
  else if (modo == MODO_SENSE_ESCOLHA) {
    if (farolescolhaui_atualizar) farolescolhaui_atualizar(dt, agora);
    if (farolescolhaui_pediu_fechar && farolescolhaui_pediu_fechar())
      trocarModo(MODO_CLIMAS);
  } else if (modo == MODO_SENSE_VOZ && farolvozui_atualizar) {
    int abriu = 0, voltar = 0;
    if (!companionui_busca_atualizar || !companionui_busca_atualizar(dt, agora, &abriu, &voltar))
      farolvozui_atualizar(dt, agora, &abriu, &voltar);
    if (abriu && farolachaui_definir_expandido) {
      farolachaui_definir_expandido(1);
      trocarModo(MODO_SENSE_ACHAR);
    } else if (voltar) {
      voltarDaVoz();
    }
  }
  // A copia PRIMEIRO: catalogo trocado dispara climaFundir dentro dela, que ja
  // re-resolve e republica os indices — a copia chega conferida. climasRevisar
  // depois so varre de novo se a revisao andou na fresta (CATREVB: antes eram
  // duas varreduras itens x catalogo no quadro seguinte a cada troca).
  if (mapa_climas_copiar(&climas, &climasRev)) {
    climasCat = cat_revisao();
#ifdef NV_TOUCH_UI
    if(telefoneui_ativo() && modo!=MODO_VIZ)
      ponteiro_cancelar_alvo(modo==MODO_CLIMAS ? ponteiroClimas : ponteiroClima);
#endif
    if (clFoco >= climas.n) clFoco = climas.n > 0 ? climas.n - 1 : 0;
    // O /discover do clima aberto chegou: as fileiras crescem, o foco fica.
    climaSeparar();
  }
  climasRevisar();
  if (mapa_vizinhos_copiar(&viz, &vizRev)) {
#ifdef NV_TOUCH_UI
    if(telefoneui_ativo() && modo==MODO_VIZ)ponteiro_cancelar_alvo(ponteiroViz);
#endif
    vizFiltrarTrilha(); vizAjustarFoco();
  }
  tempo += reduzida ? 0.0f : dt;
  entrada += dt;
  if (reduzida) entrada = 10.0f;
  if (abrindo && !desc_titulo_buscando()) abrindo = 0;
  if (modo == MODO_VIZ) {
    // Toca que acabou de abrir nasce na pose; depois disso tudo rola.
    int parada = reduzida || entrada <= dt * 1.5f;
    float larg = EX_DIR - 468.0f, alvoY = vzLinha > 1 ? (float)(vzLinha - 1) * 416.0f : 0.0f;
    vzRolY = anim_mola2_reduzida(&vzVelY, vzRolY, alvoY, dt, NV_MOLA2_SCROLL, parada);
    for (int k = 0; k < MAPA_VIZ_GRUPOS; k++) {
      float alvo = vzLinha == k ? fmaxf(0.0f, (float)(vzCol + 1) * 230.0f - 34.0f - larg) : 0.0f;
      vzRolX[k] = anim_mola2_reduzida(&vzVelX[k], vzRolX[k], alvo, dt, NV_MOLA2_SCROLL, parada);
    }
  }
  // Rolagem das fileiras do clima: o cartaz em foco sempre inteiro na tela.
  if (modo == MODO_CLIMA) {
    int k;
    for (k = 0; k < 2; k++) {
      float w = (k == 1 && caN[0] > 0) ? EX_CB_W : EX_CA_W;
      float visivel = EX_DIR - ajustes_conteudo_x();
#ifdef NV_TOUCH_UI
      if (telefoneui_ativo()) { w = telefoneClimaPasso() - EX_CAR_GAP; visivel /= gfx_escala_ui(); }
#endif
      float alvo = (float)caCol[k] * (w + EX_CAR_GAP) - visivel * 0.35f;
      float max = (float)caN[k] * (w + EX_CAR_GAP) - EX_CAR_GAP - visivel;
      if (alvo > max) alvo = max;
      if (alvo < 0.0f) alvo = 0.0f;
#ifdef NV_TOUCH_UI
      if (toquerol_livre(&toqueCa[k])) caRolar[k] = anim_clamp(caRolar[k], 0.0f, fmaxf(0.0f, max));
      else
#endif
        caRolar[k] = anim_mola2_reduzida(&caVel[k], caRolar[k], alvo, dt, NV_MOLA2_SCROLL, reduzida);
    }
  }
}

void explorar_desenhar(Uint32 agora) {
#ifdef NV_TOUCH_UI
  toqueCl.offset=NULL;
  toquePagina.offset=NULL;
  toqueCa[0].offset = toqueCa[1].offset = NULL;
  for (int i = 0; i < MAPA_VIZ_GRUPOS; i++) toqueVz[i].offset = NULL;
#endif
  (void)agora;
  if (paraagoraHabilitado() && paraagora_ativo()) { paraagora_desenhar(agora); return; }
  if (!exFundoCobre()) desenharFundo();
  if (modo == MODO_SENSE_VOZ && companionui_busca_folha && companionui_busca_folha() &&
      companionui_busca_desenhar) {
    if (vozSobreAchados && farolachaui_desenhar) farolachaui_desenhar(0.0f, 0.0f, 1.0f, agora);
    else desenharClimas();
    companionui_busca_desenhar(agora, 1.0f);
  } else if (modo == MODO_SENSE_ACHAR || modo == MODO_SENSE_ESCOLHA || modo == MODO_SENSE_VOZ) {
    if (modo == MODO_SENSE_VOZ) {
      if (farolvozui_volta_fase && farolvozui_volta_fase() == MODO_SENSE_ACHAR && farolachaui_desenhar)
        farolachaui_desenhar(0.0f, 0.0f, 1.0f, agora);
      else desenharClimas();
      if (farolvozui_desenhar) farolvozui_desenhar(0.0f, 0.0f, 1.0f, agora);
    } else {
      float veu = ajustes_vidro() ? GFX_TOK_A(NV_C_VEU_PERGUNTA_VIDRO) : 0.60f;
      gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, GFX_TOK_RGB(NV_C_VEU_TELA_SOLIDO), veu);
      if (modo == MODO_SENSE_ACHAR && farolachaui_desenhar) farolachaui_desenhar(0.0f, 0.0f, 1.0f, agora);
      else if (modo == MODO_SENSE_ESCOLHA && farolescolhaui_desenhar) farolescolhaui_desenhar(0.0f, 0.0f, 1.0f, agora);
    }
  }
  else if (modo == MODO_CLIMAS) desenharClimas();
  else if (modo == MODO_CLIMA) desenharClima();
  else desenharViz();
  int consentimento = farolconsentui_visivel ? farolconsentui_visivel()
                                            : farolconsentui_aberto && farolconsentui_aberto();
  if (consentimento && farolconsentui_desenhar_tela)
    farolconsentui_desenhar_tela(1.0f);
}

int explorar_quer_sair(void) {
  int v = sair;
  sair = 0;
  return v;
}

int explorar_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

int explorar_pediu_abrir_ep(int *indice, int *temporada, int *episodio) {
  if (paraagoraHabilitado() && paraagora_ativo() && paraagora_pediu_abrir(indice, temporada, episodio)) return 1;
  if (!pediuAbrir) return 0;
  pediuAbrir = 0;
  if (indice) *indice = pediuIndice;
  if (temporada) *temporada = pediuEpT;
  if (episodio) *episodio = pediuEpE;
  pediuEpT = 0;
  pediuEpE = 0;
  if (farolsinal_uso_limpar_alvo) farolsinal_uso_limpar_alvo(NULL);
  return 1;
}

int explorar_pediu_abrir(int *indice) {
  return explorar_pediu_abrir_ep(indice, NULL, NULL);
}

#ifdef NV_SHOT_HOOKS
void explorar_shot_focar_dock(int idx) {
  exDockFoco = (idx >= -1 && idx < EX_DOCK_N) ? idx : -1;
  for (int i = 0; i < EX_DOCK_N; i++)
    exDockAnim[i] = (exDockFoco == i) ? 1.0f : 0.0f;
}
int explorar_shot_dock_foco(void) { return exDockFoco; }
/* F-16/F-18/F-20/F-21: foco dentro da visao inline (5 Sortear, 6 Fixar, 10+i cartaz) */
void explorar_shot_inline_foco(int foco) { exDockFoco = -1; exsvFoco = foco; }
void explorar_shot_embaralhar(void) { exsvEmbaralhar(); }
void explorar_shot_fixar(void) { exsvFixarHome(); }
/* F-06..F-13: volta aos climas e manda teclas pelo caminho real */
void explorar_shot_climas(void) {
  exsvAtivo = EXSV_NADA; exsvFoco = -1; exsvCarregado = 0; exsvFixada[0] = 0;
  modo = MODO_CLIMAS; exDockFoco = -1; clFoco = 0;
}
void explorar_shot_tecla(int k) {
  SDL_Event ev; SDL_zero(ev);
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = (SDL_Keycode)k;
  explorar_evento(&ev);
}
int explorar_shot_inline_ativo(void) { return exsvAtivo; }
void explorar_shot_chip_foco_rgb(int *r, int *g, int *b) {
  if (r) *r = (int)((NV_C_TEXT_PRIMARY >> 24) & 255u);
  if (g) *g = (int)((NV_C_TEXT_PRIMARY >> 16) & 255u);
  if (b) *b = (int)((NV_C_TEXT_PRIMARY >> 8) & 255u);
}
#endif
