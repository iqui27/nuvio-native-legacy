#define NV_TXT_TELA   // antes dos headers: perfis_ui.h tambem mede a tela virtual
#include "escala.h"
#include "perfilsel.h"
#include "login.h"
#include "idioma.h"
#include "perfis.h"
#include "sync.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "horizonte.h"
#include "gif.h"
#include "anim.h"
#include "f07_motion.h"
#include "layout.h"
#include "ajustes.h"
#include "sessao.h"
#include "catalogo.h"
#include "cachearte.h"
#include "ponteiro.h"
#include "plrui.h"
#include "perfilcont.h"
#include "perfilinfantil.h"
#include "perfisedit.h"
#include "perfis_ui.h"
#include "fluxo00_ui.h"
#include "modal21.h"
#include "revela.h"
#include "okgesto.h"
#include "teclavoltar.h"
#include "teclado.h"
#include "psparede.h"
#include "psestilos.h"
#include "perfis8.h"
#include "p8_veu.h"
#include "avatar_store.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>

#if defined(__APPLE__) && (defined(__GNUC__) || defined(__clang__))
#define P8_WEAK __attribute__((weak_import))
#define P8_TEM(fn) ((fn) != NULL)
#elif defined(__GNUC__) || defined(__clang__)
#define P8_WEAK __attribute__((weak))
#define P8_TEM(fn) ((fn) != NULL)
#else
#define P8_WEAK
#define P8_TEM(fn) 1
#endif

#if defined(__GNUC__) || defined(__clang__)
extern void     p8_init(P8 *s, int active) P8_WEAK;
extern P8Action p8_key(P8 *s, P8Input in, P8Key key, bool repeat) P8_WEAK;
extern void     p8_tick(P8 *s, P8Input in, float seconds) P8_WEAK;
extern void     p8_tick_fila(P8 *, P8Input, float, float, bool) P8_WEAK;
extern P8Rect   p8_avatar(const P8 *s, int i) P8_WEAK;
extern P8Rect   p8_manage(const P8 *s) P8_WEAK;
extern P8Rect   p8_logo(const P8 *s, float *opacity) P8_WEAK;
extern void     p8_enter(P8 *s) P8_WEAK;
extern float    p8_home(const P8 *s) P8_WEAK;
extern float    p8_intro(const P8 *s, int order) P8_WEAK;
extern void     p8_veu_desenhar(const P8 *cena, int reduzido, float alfa) P8_WEAK;
extern void     p8_veu_liberar(void) P8_WEAK;
extern GLuint   avatar_store_textura(int indice) P8_WEAK;
extern int      avatar_studio_cobre_tela(void) P8_WEAK;
extern unsigned avatar_studio_reacao_perfil(int indice, Uint32 focoMs) P8_WEAK;
extern int      layout_modo_mobile(void) P8_WEAK;
extern GLuint   tex_obter_hero(const char *caminho) P8_WEAK;
extern int tex_horizonte(const char *caminho, unsigned char *out) P8_WEAK;
extern int gfx_cinema_horizonte(GfxRect r, GLuint tex, float ancora, const unsigned char *hz, int n,
                         const float veu[3], float a) P8_WEAK;
extern GLuint   tex_obter_logo_larg_qualquer(const char *caminho, float largLayout) P8_WEAK;
extern int      tex_falhou(const char *caminho) P8_WEAK;
extern float    tex_aspecto(const char *caminho) P8_WEAK;
extern int      tex_opaca(const char *caminho) P8_WEAK;
extern int      tex_marca_escura(const char *caminho) P8_WEAK;
extern int      tex_logo_tom_unico(const char *caminho) P8_WEAK;
#endif

// --- MEDIDAS -----------------------------------------------------------------
//
// UMA FILEIRA, nunca uma grade. A grade 4x4 que estava aqui obrigava o D-pad a
// ter quatro direcoes numa tela cuja pergunta e linear ("qual destes?"), e com
// 5 perfis deixava um orfao sozinho na segunda linha. Numa fileira o CIMA e o
// BAIXO ficam livres — e e por isso que o teclado do PIN pode nascer embaixo
// sem disputar tecla com nada.
//
// Fluxo 07 G-01. A coluna inclui o respiro do anel de foco.
#define PS_AV_MAX       184.0f
#define PS_AV_TV        224.0f
#define PS_AV_TV_FOCO   264.0f
#define PS_AV_TV_BASE   569.0f
#define PS_GAP_TV       106.0f
#define PS_AV_CHEIO     168.0f
#define PS_GAP_CHEIO     36.0f
#define PS_GAP_PERFIS    92.0f
// Quanto a tela virtual (escala.h) passa da real, e a metade dela: o que e
// centrado em y anda PS_CY. Zero em 100%.
#define PS_DX           (NV_TELA_W - NV_LAYOUT_REAL_W)
#define PS_DY           (NV_TELA_H - NV_LAYOUT_REAL_H)
#define PS_CX           (PS_DX * 0.5f)
#define PS_CY           (PS_DY * 0.5f)
// A caixa ancorada na borda em `v` (px reais) anda isto na camada.
#define PS_ANDA(v)      (ANC(v) - (v))
#define PS_TITULO_Y     (236.0f + PS_CY)
#define PS_FILA_Y       (468.0f + PS_CY)  // centro dos discos
#define PS_CARGA_SAIDA_MS 8000u
#define PS_NOME_GAP ((float)NV_SP_ITEMS)
#define PS_ILHA_H        56.0f
#define PS_ADD_ICONE     56.0f

#define PS_CONT_APAGADO  0.50f  // opacidade sem foco
// 2.1: o cartao "continuar" de cada perfil e o mesmo CARTAO DEITADO da Home
// (continuar.c, 419x236): capa em cover, veu na base, titulo, T/E e a barra de
// progresso. O dono: "renovar o continue playing, que ainda ta meio xoxo" —
// a capa 62x93 e o fio de 2 px liam como legenda, nao como um lugar para
// continuar. O deitado da Home e a linguagem que a pessoa ja conhece.
#define PS_CONT_W      228.0f
#define PS_CONT_H      128.0f   // ~16:9, como o cartao da Home
#define PS_CONT_RAIO    ((float)NV_R_COMPACT / PS_CONT_H)  // raio relativo (o shader mede pela altura)
#define PS_CONT_PAD     NV_SP_ITEMS   // o NV_CW_PAD da Home
#define PS_CONT_BAR     NV_BORDER_FLOW00_EMPHASIS   // o NV_CW_BAR_H da Home
#define PS_CONT_VEU_F    0.62f  // o veu da base cobre titulo e meta
#define PS_CONT_VEU_A     0.78f

// MURAL DE CAPAS. A tela de perfis abre antes de a primeira fileira terminar,
// portanto isto e um efeito de passagem, nao uma nova colecao: os URLs sao
// copiados dos mesmos CatItem.poster que a Home usa e as texturas entram no
// mesmo tex_cache, no mesmo bucket de largura do cartaz vertical da Home.
// Catalogo vazio deixa os pontos e o fundo aparecerem imediatamente; as capas
// entram so quando o catalogo e a textura compartilhada estiverem prontos.
#define PS_MURAL_COLUNAS   9
#define PS_MURAL_MAX      (4 * PS_MURAL_COLUNAS)
#define PS_MURAL_CARD_W_A 216.0f
#define PS_MURAL_CARD_H_A 324.0f
#define PS_MURAL_CARD_W_B 240.0f
#define PS_MURAL_CARD_H_B 360.0f
#define PS_MURAL_GAP      40.0f
#define PS_PART_MAX       32
#define PS_BURST_MAX      24
#define PS_MURAL_RAIO    0.080f

typedef struct {
  char url[NV_ARTE_URL_MAX];
  float fase;
} PSMuralCapa;

typedef struct {
  float x, y, velocidade, tamanho, fase;
  float orbita, angular, profundidade;
  int cor;
} PSParticula;

typedef struct {
  float x, y, vx, vy, tamanho, cor;
} PSBurst;

static void desenharMarcaTV(float a);
static PSMuralCapa muralCapas[PS_MURAL_MAX];
static PSParticula muralParticulas[PS_PART_MAX];
static PSBurst muralBurst[PS_BURST_MAX];
static GLuint muralTexturas[PS_MURAL_MAX];
static float muralFade[PS_MURAL_MAX];
static int muralN;
// Cartao "continuar" de cada perfil: calculado UMA vez por abertura (ou quando a
// lista de perfis muda), nunca por quadro.
typedef struct {
  int tem;
  PerfilCont c;
  char meta[224];       // "T2 · E5 · 23 min" / "Filme · 47 min", ja traduzido
  GLuint tex;          // so e consultada no update
} PSCont;
static PSCont contCard[CONTA_PERFIL_MAX];
static int contQuer = 1;   // ultimo valor de ajustes_ps_continuar() visto por contAtualizar
static int contN = -1;
static int muralPartN;
static int muralBurstN;
#ifdef NV_PERFILSEL_TEST
static int muralBurstDesenhado;
#endif
static unsigned muralRevisao;
static float muralTempo;
static float muralBurstTempo;
static float muralCardW, muralCardH;
static float muralPressao;
static int muralAutoCompacto;
static float muralLuz[6]; /* cor atual RGB + vizinho RGB */
static float muralLuzAlvo[6];
static float muralLuzAlvoAnterior[6];
static float muralLuzInicio[6];
static float muralLuzTempo;

// --- PIN ---------------------------------------------------------------------
//
// Teclado 3x4, na ordem do telefone. O que havia aqui era 5 colunas com 12
// teclas: as duas ultimas (apagar e OK) sobravam sozinhas numa terceira linha
// encostada a esquerda, e o olho procurava o OK no canto errado toda vez.
// #289: profile PINs are ALWAYS 4 digits (PROFILE_PIN_LENGTH in the official
// web app, which also creates them), so the 4th digit verifies by itself and
// the OK key is gone. Bottom row is the phone's: blank, 0, delete.
#define PS_PIN_MAX       8
#define PS_PIN_LEN       4
#define PS_TECLA        96.0f
#define PS_TECLA_GAP    18.0f
#define PS_TECLA_COLS       3
#define PS_TECLA_LINS       4
#define PS_PIN_VAZIO        9   // no key: focus never lands here
#define PS_PIN_ZERO        10
#define PS_PIN_APAGAR      11
#define PS_PIN_INICIO       4   // "5", the middle of the pad
#define PS_PONTO        22.0f    // diametro do ponto que mascara um digito
#define PS_PONTO_PASSO  40.0f
#define PS_PIN_TREMOR_S 0.40f
#define PS_PIN_TREMOR_RAD_S 50.0f

// O índice é só a posição de desenho. A chave de um perfil é profile_index,
// que sobrevive à reordenação da lista. O tile de criação tem chave própria.
enum { PS_SEM_PERFIL = 0, PS_ADICIONAR = -1 };
static int foco, chavePerfil;
static int rostoFoco;
static Uint32 rostoDesde;
static int perfilNosSlots[CONTA_PERFIL_MAX];
static Uint32 cargaDesde;
static int aguardandoLista, cargaDemorada, loginFocado;
static int concluido, sair, repetir;
static uint64_t saidaSessao;
// 1 somente na abertura de arranque que ainda pode dispensar sozinha o perfil
// lembrado. Toda reinicialização zera: um "trocar de perfil" explícito nunca
// herda essa dispensa automática.
static int arranqueAutomatico;
// 1 quando a pessoa pediu "Trocar de perfil": com um perfil so a tela se
// dispensava no quadro seguinte e o botao parecia morto.
static int trocaPedida;
// 2.1: a fileira ganhou um cartao "+" e o rodape ganhou dois botoes —
// "Adicionar perfil" e "Gerenciar perfis" (perfisedit.c). `fase` separa a
// fileira (0) dos botoes (1): BAIXO desce, CIMA volta, e o D-pad continua
// tendo uma pergunta linear por vez — a mesma regra da fileira que a cabecalho
// desta secao defende.
static int fase;              // 0 = fileira, 1 = rodape
static int botao;             // 0 = Adicionar perfil, 1 = Gerenciar perfis
static float animTile;
static float animBotao[2];

// T11 (G-01 ⇄ G-08). Só há uma fileira. Cada inversão parte da última
// pose, inclusive se o OK chegou enquanto o seletor ainda reaparecia.
typedef struct {
  float progresso, fileira, extras, tituloSeletor, tituloGrade, selos;
} T11Pose;

static struct {
  T11Pose de;
  float ms, marco, fim;
  int ativa, entrar, reduzida, reverter, inicio, passou;
  SDL_Keycode tecla, fila;
  uint64_t identidade;
} gestao;

static T11Pose t11Repouso(int editor) {
  return (T11Pose){ editor, 1, !editor, !editor, editor, editor };
}

static float t11Lerp(float a, float b, float p) { return a + (b - a) * p; }

static T11Pose t11Pose(void) {
  if (!gestao.ativa) return t11Repouso(perfisedit_aberto());
  T11Pose de = gestao.de, para = t11Repouso(gestao.entrar);
  float ms = gestao.ms;
  if (gestao.reverter) {
    float p = f07_curva_rev(f07_jan(ms, 0, gestao.fim));
    // Sinal oposto para os títulos preserva o dip ao reverter depois de 120 ms.
    float titulo = t11Lerp(de.tituloGrade - de.tituloSeletor, para.tituloGrade - para.tituloSeletor, p);
    return (T11Pose){
      t11Lerp(de.progresso, para.progresso, p), t11Lerp(de.fileira, 1, p),
      t11Lerp(de.extras, para.extras, p), fmaxf(0, -titulo), fmaxf(0, titulo),
      t11Lerp(de.selos, para.selos, p)
    };
  }
  if (gestao.reduzida) {
    // O foco fica opaco fora do dip. Em M a geometria muda de uma vez.
    T11Pose pose = gestao.passou ? para : de;
    float op = gestao.passou ? f07_jan(ms, gestao.marco, gestao.fim)
                             : 1 - f07_jan(ms, 0, gestao.marco);
    pose.fileira *= op;
    pose.extras *= op;
    pose.tituloSeletor *= op;
    pose.tituloGrade *= op;
    return pose;
  }
  float p = f07_t11_dx(ms, 0) / f07_t11_dx(gestao.fim, 0);
  float u = 1 - f07_t11_alfa(ms, 0, 1);
  float sai = 1 - f07_curva_saida(f07_jan(ms, 0, F07_REDUZIDO_MS));
  float entra = f07_curva_B(f07_jan(ms, F07_REDUZIDO_MS, gestao.fim - NV_MOTION_STAGGER_MS));
  float tituloS = gestao.entrar ? de.tituloSeletor * sai : t11Lerp(de.tituloSeletor, 1, entra);
  float tituloG = gestao.entrar ? t11Lerp(de.tituloGrade, 1, entra) : de.tituloGrade * sai;
  return (T11Pose){ t11Lerp(de.progresso, para.progresso, p), 1,
                    t11Lerp(de.extras, para.extras, u), tituloS, tituloG,
                    t11Lerp(de.selos, para.selos, u) };
}

// PREPARANDO A HOME DO PERFIL ESCOLHIDO. A escolha ja foi feita (concluido), mas
// a tela fica de pe com o indicador girando no cartao escolhido enquanto app.c
// monta a home nova por tras. Ver perfilsel_preparar.
static int preparando;
static int pinDe = -1, pinVisivel = -1;
static float perfilTempo, pinVel, pinCartao, pinPontos[4];

static float perfilGlide(int item) {
  if (ajustes_animacoes_reduzidas()) return 1;
  float t = fmaxf(0, perfilTempo - fminf(item, 7) * NV_MOTION_STAGGER_LG_MS / 1000.0f);
  float x = NV_MOTION_GLIDE_W * t;
  return 1 - (1 + x) * expf(-x);
}
#ifdef NV_TOUCH_UI
static float psToqueX, psToqueMaximo, psToquePasso;
static int psToqueLivre;
static GfxRect psToqueRegiao;
static int psToqueRolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) {
    if (e->eixoY || preparando || pinDe >= 0 || psToqueMaximo <= 0.0f || e->x < psToqueRegiao.x || e->x >= psToqueRegiao.x + psToqueRegiao.w || e->y < psToqueRegiao.y || e->y >= psToqueRegiao.y + psToqueRegiao.h) return 0;
    psToqueLivre = 1; return 1;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = psToqueX;
    psToqueX = anim_clamp(psToqueX - e->delta, 0.0f, psToqueMaximo);
    return fabsf(psToqueX - antes) > 0.001f;
  }
  return 1;
}
#endif
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
static Uint32 preparandoDesde;
#endif
static float animFoco[CONTA_PERFIL_MAX];
static float animEntrada;        // 0..1: a tela sobe e aparece uma vez so
static float animPin;            // 0..1: o veu e o teclado do PIN
static int paredePendente;

// Estado do PIN: -1 = nenhum perfil pedindo PIN.
static char pin[PS_PIN_MAX + 1];
static int pinFoco;
static int pinErrado, pinRede;
#ifdef AJUSTES_TESTE
static int pinStubAtivo;
static ContaPerfil pinStubPerfil;
#endif
static float pinTremor, pinErroAlfa;  // T6: tremor de 400 ms e aviso de 120 ms
static pthread_t fioPin;
static int verificando;
static _Atomic int resultadoPin; // 0 pendente, 1 ok, -1 PIN incorreto, -2 rede
static _Atomic unsigned pinGeracao;
static pthread_mutex_t pinTrava = PTHREAD_MUTEX_INITIALIZER;
static int pinIndice;
static AnimBorda perfilBorda, pinBorda, pinBordaY;
static RevelaArte avRevela[CONTA_PERFIL_MAX], pinRevela;
static char avUrl[CONTA_PERFIL_MAX][sizeof ((ContaPerfil *)0)->avatarUrl];
static int previaCandidata, previaAtual;
static Uint32 previaDesde;
static struct { float x, v; } previaY[CONTA_PERFIL_MAX];
static float previaOp[CONTA_PERFIL_MAX];
typedef struct { unsigned geracao; int indice; uint64_t sessao; char valor[PS_PIN_MAX + 1]; } PinTarefa;
static uint64_t pinIdentidade, pinSessao;
// --- MODO PERFIS 8/8 TV (Fluxo00.pen#k1K8r) ----------------------------------
static P8 p8Cena;
static int p8Ativo = 0;
static uint64_t p8Geracao = 1;
static uint64_t p8IdentidadeVista = 0;
static uint64_t p8EntradaIdentidade = 0;
static int p8SnapshotConfirmadoVisto = -1;
static int p8PinVisto[CONTA_PERFIL_MAX];
static int p8ModalAbertoAntes = 0;

typedef struct {
  uint64_t geracao;
  int      perfilIndice;
  char     contentId[48];
  char     backdropUrl[512];
  char     logoUrl[512];
  GLuint   texBackdrop;
  GLuint   texLogo;
  int      pronto;
} P8Midia;
static P8Midia p8Midia[CONTA_PERFIL_MAX];

static void p8LimparMidia(void) {
  memset(p8Midia, 0, sizeof p8Midia);
}

static void p8BumpGeracao(void) {
  p8Geracao++;
  if (!p8Geracao) p8Geracao = 1;
  p8LimparMidia();
}

static void p8Sair(void) {
  p8Ativo = 0;
  p8EntradaIdentidade = 0;
  p8ModalAbertoAntes = 0;
  p8LimparMidia();
  memset(&p8Cena, 0, sizeof p8Cena);
  p8Cena.preview = -1;
  if (P8_TEM(p8_veu_liberar)) p8_veu_liberar();
}

static int p8EhTv(void) {
#if defined(__GNUC__) || defined(__clang__)
  if (!P8_TEM(layout_modo_mobile)) return !layout_desktop_ativo();
#endif
  return layout_tv_ativo();
}

// So a TV abaixo de 100%: o desktop (perfilsel_desktop.inc) e o celular tem a
// propria geometria, e acima de 100% oito rostos nao cabem na largura.
static float psFator(void) {
  float t = gfx_escala_txt();
  return t < 1.0f && p8EhTv() ? t : 1.0f;
}
#define PS_INI() float psAnt_ = gfx_escala(); gfx_escala_sair(psFator())
#define PS_FIM() gfx_escala_sair(psAnt_)

// perfis8.c fala em 1920x1080 real. Aqui a fila sai centrada na tela virtual, e
// Gerenciar continua na mesma margem da direita e de baixo.
static P8Rect p8Rosto(int i) {
  P8Rect r = p8_avatar(&p8Cena, i);
  r.x += PS_CX; r.y += PS_CY;
  return r;
}
static P8Rect p8Gerenciar(void) {
  P8Rect r = p8_manage(&p8Cena);
  r.x += PS_ANDA(1792.0f); r.y += PS_ANDA(996.0f);
  return r;
}

static int podeAdicionar(void);

// O fundo escolhido nao altera a geometria, os alvos nem a previa da TV.
static int perfilFluxo00(void) {
  return !p8Ativo && p8EhTv() &&
         P8_TEM(p8_init) && P8_TEM(p8_tick_fila) && P8_TEM(p8_manage) &&
         P8_TEM(p8_veu_desenhar);
}

// Gerenciar, adicionar e renomear abrem o modal do Fluxo 00 em qualquer fundo.
static int editorFluxo00(void) { return p8Ativo || perfilFluxo00(); }

static int p8PodeAtivar(void) {
  if (!P8_TEM(p8_init) || !P8_TEM(p8_key) || !P8_TEM(p8_tick) || !P8_TEM(p8_home))
    return 0;
  return p8EhTv() && perfis_n() == CONTA_PERFIL_MAX && !podeAdicionar();
}

static void p8CapturarAssinatura(void) {
  int i, m = perfis_n();
  p8IdentidadeVista = perfis_identidade_geracao();
  p8SnapshotConfirmadoVisto = perfis_pin_snapshot_confirmado();
  for (i = 0; i < CONTA_PERFIL_MAX; i++) {
    const ContaPerfil *p = i < m ? perfis_item(i) : NULL;
    p8PinVisto[i] = p ? (p->temPin ? 1 : 0) : -1;
  }
}

static P8Input p8MontarEntrada(int reduzida) {
  P8Input in;
  int i, m = perfis_n();
  int snapOk = perfis_pin_snapshot_confirmado();
  memset(&in, 0, sizeof in);
  in.generation = p8Geracao;
  in.blocked = (preparando || pinDe >= 0 || perfisedit_aberto() ||
                verificando || !snapOk) ? true : false;
  in.reduced = (reduzida || anim_politica_reduzida) ? true : false;
  in.automatic = false;
  if (snapOk && contQuer) {
    for (i = 0; i < m && i < CONTA_PERFIL_MAX; i++) {
      const ContaPerfil *p = perfis_item(i);
      if (!p || p->temPin || perfis_acesso_protegido(p)) continue;
      if (perfis_acao(i) != PERFIL_ACAO_ENTRAR) continue;
      if (!contCard[i].tem) continue;
      in.allowed |= (1u << i);
      if (p8Midia[i].pronto &&
          p8Midia[i].geracao == p8Geracao &&
          p8Midia[i].perfilIndice == p->indice &&
          strcmp(p8Midia[i].contentId, contCard[i].c.contentId) == 0) {
        in.ready |= (1u << i);
      }
    }
  }
  return in;
}

// O catalogo usa "Filme" ou "Serie" quando ainda nao sabe o nome da obra.
static int tituloDeVerdade(const PerfilCont *c) {
  static const char *const genericos[] = { "Filme", "Filmes", "Série", "Séries" };
  if (!c->titulo[0] || !strcmp(c->titulo, c->contentId) || !strncmp(c->titulo, "tt", 2)) return 0;
  for (unsigned i = 0; i < sizeof genericos / sizeof *genericos; i++)
    if (!strcmp(c->titulo, genericos[i]) || !strcmp(c->titulo, i18n(genericos[i]))) return 0;
  return strcmp(c->titulo, "Movie") && strcmp(c->titulo, "Series");
}

static void p8LevaCapturar(void);
static void p8LevaConfirmar(int indice);
static void p8AtualizarMidia(unsigned allowed, int bloqueado) {
  int i, m = perfis_n();
  for (i = 0; i < CONTA_PERFIL_MAX; i++) {
    if (i >= m || !(allowed & (1u << i))) {
      if (p8Midia[i].geracao || p8Midia[i].texBackdrop || p8Midia[i].texLogo || p8Midia[i].pronto)
        memset(&p8Midia[i], 0, sizeof p8Midia[i]);
      continue;
    }
    const ContaPerfil *p = perfis_item(i);
    const PerfilCont *c = &contCard[i].c;
    if (!p) { memset(&p8Midia[i], 0, sizeof p8Midia[i]); continue; }
    if (p8Midia[i].geracao != p8Geracao ||
        p8Midia[i].perfilIndice != p->indice ||
        strcmp(p8Midia[i].contentId, c->contentId) != 0 ||
        strcmp(p8Midia[i].backdropUrl, c->backdrop) != 0 ||
        strcmp(p8Midia[i].logoUrl, c->logo) != 0) {
      memset(&p8Midia[i], 0, sizeof p8Midia[i]);
      p8Midia[i].geracao = p8Geracao;
      p8Midia[i].perfilIndice = p->indice;
      snprintf(p8Midia[i].contentId, sizeof p8Midia[i].contentId, "%s", c->contentId);
      snprintf(p8Midia[i].backdropUrl, sizeof p8Midia[i].backdropUrl, "%s", c->backdrop);
      snprintf(p8Midia[i].logoUrl, sizeof p8Midia[i].logoUrl, "%s", c->logo);
    }
    if (bloqueado || p8Cena.entering || p8Cena.manage || i != p8Cena.slot) continue;
    int bgOk = 1, lgOk = 1;
    if (p8Midia[i].backdropUrl[0]) {
      p8Midia[i].texBackdrop = P8_TEM(tex_obter_hero) ? tex_obter_hero(p8Midia[i].backdropUrl) : 0;
      bgOk = p8Midia[i].texBackdrop != 0 || (P8_TEM(tex_falhou) && tex_falhou(p8Midia[i].backdropUrl));
    } else {
      p8Midia[i].texBackdrop = 0;
    }
    if (p8Midia[i].logoUrl[0]) {
      p8Midia[i].texLogo = P8_TEM(tex_obter_logo_larg_qualquer)
        ? tex_obter_logo_larg_qualquer(p8Midia[i].logoUrl, 490.0f) : 0;
      lgOk = p8Midia[i].texLogo != 0 || (P8_TEM(tex_falhou) && tex_falhou(p8Midia[i].logoUrl));
    } else {
      p8Midia[i].texLogo = 0;
    }
    // Sem a arte ou sem o nome (logo ou titulo) a previa nao aparece.
    p8Midia[i].pronto = bgOk && lgOk && p8Midia[i].texBackdrop &&
                        (p8Midia[i].texLogo || tituloDeVerdade(c));
  }
}
#ifdef AJUSTES_TESTE
static int pinAdiarTeste;
static int psSyncTeste = -1;
#endif
static SyncEstado estadoSync(void) {
#ifdef AJUSTES_TESTE
  if (psSyncTeste >= 0) return (SyncEstado)psSyncTeste;
#endif
  return sync_estado();
}

static unsigned muralSorteio(unsigned *estado) {
  *estado = *estado * 1664525u + 1013904223u;
  return *estado;
}

// O mural pede uma largura única, baseada no plano maior (1.22x), pelo mesmo
// caminho do poster da Home. Isso permite reaproveitar o item existente do
// tex_cache; o draw nunca promove nem decodifica uma capa.
static float muralPedidoLargura(void) { return muralCardW * 1.22f; }

static void muralConfigurar(void) {
  const char *v = getenv("NUVIO_PERFILSEL_VARIANTE");
  const char *e = getenv("NUVIO_PERFILSEL_EFEITOS");
  int varianteB = v && (!strcmp(v, "B") || !strcmp(v, "b") || !strcmp(v, "240"));
  int compacto = e && (!strcmp(e, "compacto") || !strcmp(e, "20"));
  muralCardW = varianteB ? PS_MURAL_CARD_W_B : PS_MURAL_CARD_W_A;
  muralCardH = varianteB ? PS_MURAL_CARD_H_B : PS_MURAL_CARD_H_A;
  muralPartN = compacto ? 20 : PS_PART_MAX;
  muralBurstN = compacto ? 18 : PS_BURST_MAX;
  muralAutoCompacto = compacto;
}

static int muralTemUrl(const char *url) {
  int i;
  for (i = 0; i < muralN; i++)
    if (!strcmp(muralCapas[i].url, url)) return 1;
  return 0;
}

static int corDe(const char *hex, float *r, float *g, float *b);
static void corLegivel(float *r, float *g, float *b);

static void muralRecriar(void) {
  unsigned rev = cat_revisao();
  // Na TV, a cópia das 36 URLs completas não cabe na pilha de desenho.
  static PSMuralCapa anteriores[PS_MURAL_MAX];
  float fades[PS_MURAL_MAX];
  int anteriorN = muralN, total, i, mesmoConjunto;
  static int limiteAnterior;
  int limite = ajustes_ps_fundo() == PS_FUNDO_FILMES && !layout_desktop_ativo() ? PS_MURAL_MAX : PS_MURAL_COLUNAS;
  if (muralRevisao == rev && limiteAnterior == limite) return;
  limiteAnterior = limite;
  memcpy(anteriores, muralCapas, anteriorN * sizeof anteriores[0]);
  memcpy(fades, muralFade, sizeof fades);
  muralRevisao = rev;
  muralN = 0;
  memset(muralTexturas, 0, sizeof muralTexturas);
  memset(muralFade, 0, sizeof muralFade);
  total = cat_n();
  for (i = 0; i < total && muralN < limite; i++) {
    const CatItem *item = cat_item(i);
    if (!item || !item->poster[0] || muralTemUrl(item->poster)) continue;
    snprintf(muralCapas[muralN].url, sizeof muralCapas[muralN].url, "%s",
             item->poster);
    muralCapas[muralN].fase = (float)muralN * 0.83f;
    { int j;
      for (j = 0; j < anteriorN; j++) {
        if (!strcmp(anteriores[j].url, muralCapas[muralN].url)) {
          muralCapas[muralN].fase = anteriores[j].fase;
          muralFade[muralN] = fades[j];
          break;
        }
      }
    }
    muralN++;
  }
  mesmoConjunto = muralN == anteriorN;
  if (mesmoConjunto) {
    for (i = 0; i < muralN; i++) {
      int j, achou = 0;
      for (j = 0; j < anteriorN; j++)
        if (!strcmp(muralCapas[i].url, anteriores[j].url)) { achou = 1; break; }
      if (!achou) { mesmoConjunto = 0; break; }
    }
  }
  if (!mesmoConjunto) {
    cachearte_limpar_referencias_grupo(NV_CACHE_ARTE_GRUPO_PERFIL);
    for (i = 0; i < muralN; i++) {
      // Reter a variante realmente solicitada, incluindo escala/qualidade.
      // O mural integra o conjunto essencial mesmo fora desta tela.
      tex_cache_marcar_larg(NV_CACHE_ARTE_GRUPO_PERFIL, muralCapas[i].url,
                           muralPedidoLargura(), 1, 0);
    }
  }
}

static void muralAtualizarAlvosLuz(void) {
  int m = perfis_n();
  int idx = foco >= 0 && foco < m ? foco : 0;
  int vizinho = m > 1 ? (idx + 1) % m : idx;
  const ContaPerfil *p = m > 0 ? perfis_item(idx) : NULL;
  const ContaPerfil *q = m > 0 ? perfis_item(vizinho) : NULL;
  float cr = 0.43f, cg = 0.18f, cb = 0.92f;
  float vr = cr, vg = cg, vb = cb;
  if (p && corDe(p->corHex, &cr, &cg, &cb)) corLegivel(&cr, &cg, &cb);
  if (q && corDe(q->corHex, &vr, &vg, &vb)) corLegivel(&vr, &vg, &vb);
  muralLuzAlvo[0] = cr; muralLuzAlvo[1] = cg; muralLuzAlvo[2] = cb;
  muralLuzAlvo[3] = vr; muralLuzAlvo[4] = vg; muralLuzAlvo[5] = vb;
}

static void muralParticulasIniciar(void) {
  unsigned estado = 0x1c7a3d29u;
  int i;
  for (i = 0; i < muralPartN; i++) {
    unsigned r = muralSorteio(&estado);
    muralParticulas[i].x = (float)(r % 1920u);
    muralParticulas[i].y = 96.0f + (float)((r >> 8) % 846u);
    muralParticulas[i].profundidade = 0.34f + (float)((r >> 16) % 67u) * 0.01f;
    muralParticulas[i].velocidade = 9.0f + muralParticulas[i].profundidade * 25.0f;
    muralParticulas[i].tamanho = 2.2f + muralParticulas[i].profundidade * 4.8f;
    muralParticulas[i].fase = (float)(r % 1000u) * 0.001f;
    muralParticulas[i].orbita = 18.0f + (float)((r >> 20) % 72u);
    muralParticulas[i].angular = 0.18f + muralParticulas[i].profundidade * 0.24f;
    muralParticulas[i].cor = (int)((r >> 27) % 4u);
  }
}

static void muralBurstIniciar(void) {
  unsigned estado = 0x7d4a12c3u;
  int i;
  for (i = 0; i < muralBurstN; i++) {
    unsigned r = muralSorteio(&estado);
    float angulo = (float)i * 6.2831853f / (float)muralBurstN
                 + (float)(r % 100u) * 0.0062831853f;
    float velocidade = 150.0f + (float)((r >> 8) % 190u);
    muralBurst[i].x = NV_TELA_W * 0.5f + cosf(angulo) * 8.0f;
    muralBurst[i].y = 332.0f + sinf(angulo) * 8.0f;
    muralBurst[i].vx = cosf(angulo) * velocidade;
    muralBurst[i].vy = sinf(angulo) * velocidade * 0.68f;
    muralBurst[i].tamanho = 3.0f + (float)((r >> 20) % 4u);
    muralBurst[i].cor = (float)((r >> 26) % 4u);
  }
}

static void muralParticulaCor(int cor, float *r, float *g, float *b) {
  static const float paleta[][3] = {
    { 0.43f, 0.18f, 0.92f }, // violeta profundo
    { 0.68f, 0.30f, 1.00f }, // ametista
    { 0.86f, 0.43f, 1.00f }, // lilas
    { 0.31f, 0.12f, 0.66f }  // anil
  };
  *r = paleta[cor & 3][0];
  *g = paleta[cor & 3][1];
  *b = paleta[cor & 3][2];
}

static void muralDesenharParticulas(float alfa, int reduzida) {
  int i;
  for (i = 0; i < muralPartN; i++) {
    const PSParticula *p = &muralParticulas[i];
    float t = reduzida ? 0.0f : muralTempo;
    float angulo = p->fase * 6.2831853f + t * p->angular;
    float ciclo = NV_TELA_W + p->orbita * 2.0f;
    float deriva = fmodf(p->velocidade * t, ciclo);
    float x = p->x + deriva - p->orbita;
    float y;
    float campo;
    float r, g, b;
    x += cosf(angulo) * p->orbita;
    y = p->y + sinf(angulo * 0.91f) * p->orbita * 0.72f
            + cosf(t * 0.24f + p->fase * 6.2831853f) * 18.0f;
    while (x < -p->orbita) x += ciclo;
    while (x > NV_TELA_W + p->orbita) x -= ciclo;
    // O campo continua presente sobre as capas, mas se afasta do scrim onde
    // vivem titulo, subtitulo e avatares para o texto continuar dominante.
    campo = 1.0f;
    if (fabsf(x - NV_TELA_W * 0.5f) < 500.0f && y > 112.0f && y < 714.0f)
      campo = 0.30f;
    muralParticulaCor(p->cor, &r, &g, &b);
    // O rastro acompanha a curva orbital com uma ponta mais baixa; continua
    // vetorial e barato, sem blur, textura ou render target.
    {
      float rastro = 22.0f + p->profundidade * 42.0f;
      float inicio = x - rastro;
      float curva = y + sinf(angulo - 0.55f) * p->orbita * 0.18f;
      while (inicio < -rastro) inicio += ciclo;
      gfx_cor((GfxRect){ inicio, curva, rastro, 1.2f + p->profundidade * 1.8f },
              0.28f, r, g, b, alfa * campo * (0.12f + p->profundidade * 0.10f));
    }
    // Um halo so, amplo e translucido, da profundidade sem transformar o
    // campo em manchas. O nucleo permanece uma forma pequena e nitida.
    gfx_cor((GfxRect){ x - p->tamanho * 0.85f, y - p->tamanho * 0.85f,
                       p->tamanho * 1.7f, p->tamanho * 1.7f },
            0.46f, r, g, b, alfa * campo * (0.06f + p->profundidade * 0.08f));
    gfx_cor((GfxRect){ x, y, p->tamanho, p->tamanho * 0.68f },
            0.38f, r, g, b, alfa * campo * (0.42f + p->profundidade * 0.30f));
  }
}

static void muralDesenharBurst(float alfa, int reduzida) {
  float t = reduzida ? 0.0f : muralBurstTempo;
  int i;
  if (!reduzida && t > 2.6f) return;
  if (t > 2.6f) t = 2.6f;
  for (i = 0; i < muralBurstN; i++) {
    const PSBurst *p = &muralBurst[i];
    float x = p->x + p->vx * t;
    float y = p->y + p->vy * t + 42.0f * t * t;
    float r, g, b;
    float fade = reduzida ? 0.58f : 1.0f - t / 2.6f;
    muralParticulaCor((int)p->cor, &r, &g, &b);
    if (x < -24.0f || x > NV_TELA_W + 24.0f || y < -24.0f || y > NV_TELA_H + 24.0f)
      continue;
    // Boom curto, vetorial e sem FBO: halo leve mais nucleo nitido. Depois de
    // 2.6 s some para o campo orbital assumir a tela.
    gfx_cor((GfxRect){ x - p->tamanho * 0.95f, y - p->tamanho * 0.95f,
                       p->tamanho * 1.9f, p->tamanho * 1.9f },
            0.46f, r, g, b, alfa * fade * 0.13f);
    gfx_cor((GfxRect){ x, y, p->tamanho, p->tamanho * 0.74f },
            0.38f, r, g, b, alfa * fade * 0.84f);
  }
}

// `escala` e `veloc` dao a PROFUNDIDADE: a faixa de baixo e maior, mais
// clara e anda mais rapido (perto), a de cima e menor, mais apagada e lenta
// (longe). Sem isso as tres faixas liam como um papel de parede plano —
// "dar mais o impacto de espaco" (dono, 21/09/2026).
static void muralDesenharFaixa(float alfa, int reduzida, float y, int sentido,
                               float desvio, float escala, float veloc) {
  float cw = muralCardW * escala, ch = muralCardH * escala;
  float passo = cw + PS_MURAL_GAP * escala;
  float ciclo = passo * (float)muralN;
  float deslocamento = fmodf((reduzida ? 0.0f : muralTempo * veloc) + desvio, ciclo);
  int i;
  // As duas faixas repetem as MESMAS capas, em sentidos opostos. O limite
  // fixo cobre 1920 sem criar um vetor novo ou pedir outro item ao catalogo.
  for (i = -2; i < 16; i++) {
    int pos = i % muralN;
    float x, yy;
    GLuint tex;
    GfxRect card;
    if (pos < 0) pos += muralN;
    x = sentido > 0 ? (float)i * passo - deslocamento
                    : NV_TELA_W - (float)(i + 1) * passo + deslocamento;
    if (x > NV_TELA_W + cw || x < -cw) continue;
    yy = y + sinf(muralTempo * 0.45f + muralCapas[pos].fase) * 3.0f * escala;
    tex = muralTexturas[pos];
    if (!tex || muralFade[pos] <= 0.001f) continue;
    card = (GfxRect){ x, yy, cw, ch };
    gfx_tex_aspect_atual = tex_aspecto(muralCapas[pos].url);
    // O SDF do GFX_CARD recorta os quatro cantos sem uma textura ou mascara
    // extra. O raio acompanha o brilho/sombra para nao deixar quinas vivas.
    // O brilho da capa e o `alfa` da faixa: quem chama decide quao perto ela
    // esta (era 0,52 fixo, e a tela inteira lia como apagada).
    gfx_rect(card, tex, GFX_CARD, 0, 0, 0, PS_MURAL_RAIO, 1, 1, 1,
             alfa * muralFade[pos]);
    gfx_tex_aspect_atual = 0;
  }
}

static void muralDesenharCapas(float alfa, int reduzida) {
  if (muralN <= 0) return;
  // Tres planos, do fundo para a frente: capas menores, apagadas e lentas
  // atras; maiores, claras e rapidas na frente. As tres passagens repetem as
  // mesmas capas com desvios diferentes para nao empilharem em colunas.
  muralDesenharFaixa(alfa * 0.55f, reduzida,  64.0f,  1,   0.0f, 0.78f, 13.0f);
  // O plano do meio passa por tras dos avatares: fica o mais apagado, para o
  // nome e o disco continuarem sendo a primeira coisa que o olho encontra.
  muralDesenharFaixa(alfa * 0.30f, reduzida,
                     64.0f + muralCardH * 0.78f + 74.0f,
                     -1, 118.0f, 1.00f, 20.0f);
  muralDesenharFaixa(alfa * 0.92f, reduzida,
                     NV_TELA_H - muralCardH * 1.22f - 15.0f,
                     1, 244.0f, 1.22f, 31.0f);
}

// LUZ AMBIENTE E PROFUNDIDADE por cima das capas e por baixo de tudo o mais:
// dois brilhos difusos na cor dos perfis (o em foco a esquerda do centro, o
// vizinho a direita) tingem o mural — "mais colorido" — e as duas rampas
// escuras no topo e na base fazem as capas sumirem para o preto nas bordas,
// que e o que da a sensacao de espaco em vez de papel de parede.
static void muralDesenharLuz(float alfa) {
  float cr = muralLuz[0], cg = muralLuz[1], cb = muralLuz[2];
  float vr = muralLuz[3], vg = muralLuz[4], vb = muralLuz[5];
  { GfxRect a = { -380.0f, 120.0f, 1500.0f, 1500.0f };
    GfxRect b = {  800.0f, -520.0f, 1500.0f, 1500.0f };
    gfx_rect(a, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, cr, cg, cb, 0.55f * alfa);
    gfx_rect(b, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, vr, vg, vb, 0.38f * alfa); }
  { GfxRect topo = { 0, 0, NV_TELA_W, 250.0f };
    GfxRect base = { 0, NV_TELA_H - 230.0f, NV_TELA_W, 230.0f };
    gfx_rect(topo, 0, GFX_VEU_TOPO,  0, 0, 0, 0, 0, 0, 0, 0.90f * alfa);
    gfx_rect(base, 0, GFX_VEU_BAIXO, 0, 0, 0, 0, 0, 0, 0, 0.90f * alfa); }
  // Sem mancha escura no meio: o dono tirou ("tira esse overlay em volta dos
  // perfis", 21/09/2026). A sombra do titulo e o disco cheio do avatar ja
  // garantem a leitura sobre as capas.
}

static void muralDesenhar(float alfa, int reduzida) {
#ifdef NV_PERFILSEL_TEST
  muralBurstDesenhado = 0;
#endif
  muralDesenharCapas(alfa, reduzida);
  muralDesenharLuz(alfa);
  // As particulas ficam acima do mural e abaixo do texto/avatares, para que
  // o preto continue imersivo mesmo quando os posters estao em movimento.
  muralDesenharParticulas(alfa, reduzida);
  if (!reduzida) {
    muralDesenharBurst(alfa, 0);
#ifdef NV_PERFILSEL_TEST
    muralBurstDesenhado = 1;
#endif
  }
}

static int corDe(const char *hex, float *r, float *g, float *b) {
  unsigned v = 0;
  if (!hex || hex[0] != '#' || strlen(hex) < 7) return 0;
  if (sscanf(hex + 1, "%6x", &v) != 1) return 0;
  *r = ((v >> 16) & 255) / 255.0f;
  *g = ((v >> 8) & 255) / 255.0f;
  *b = (v & 255) / 255.0f;
  return 1;
}

// A cor da conta pode vir escura demais para ser vista contra o #0D0D0D do
// fundo (MEDIDO: ha perfis com #1A1A1A no servidor). Sem um piso de
// luminancia, o avatar desses perfis some e a tela mostra um buraco no lugar
// da pessoa. Clareia proporcionalmente, preservando o matiz.
static void corLegivel(float *r, float *g, float *b) {
  float lum = 0.2126f * *r + 0.7152f * *g + 0.0722f * *b;
  if (lum >= 0.16f) return;
  { float k = lum > 0.001f ? 0.16f / lum : 0.0f;
    if (k > 6.0f) k = 6.0f;
    *r = anim_clamp(*r * k + 0.10f, 0.0f, 1.0f);
    *g = anim_clamp(*g * k + 0.10f, 0.0f, 1.0f);
    *b = anim_clamp(*b * k + 0.10f, 0.0f, 1.0f); }
}

// Primeiro CARACTERE, nao primeiro byte: "Álvaro" tem dois bytes na primeira
// letra e cortar no byte produz um glifo invalido.
static void inicialDe(const char *nome, char *dst, size_t tam) {
  size_t z = 1;
  if (tam < 5) { if (tam) dst[0] = 0; return; }
  if (!nome || !nome[0]) { dst[0] = '?'; dst[1] = 0; return; }
  while (z < 4 && (nome[z] & 0xc0) == 0x80) z++;
  memcpy(dst, nome, z);
  dst[z] = 0;
}

// TAMANHO DOS AVATARES (2.1, Ajustes › Home › "Tamanho dos perfis"): o PISO e
// o TETO da conta andam juntos — com dois perfis, "Grande" da circulos que a
// tela inteira, e com oito, "Pequeno" e o que cabe sem apertar o vao. Medio e
// a conta de sempre (168..288) e o padrao: quem nunca mexeu no ajuste nao ve
// a tela mudar.
#define PS_TAM_P   0.78f
#define PS_TAM_M   1.00f
#define PS_TAM_G   1.22f
static float fatorTamanho(void) {
  switch (ajustes_ps_tamanho()) {
    case 0:  return PS_TAM_P;
    default: return PS_TAM_M;
    case 2:  return PS_TAM_G;
  }
}

static float diametro(int m) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) {
    float k = NV_TELA_W / 1440.0f;
    return fminf(140.0f * k * fatorTamanho(), (NV_TELA_W - 96.0f * k) / fmaxf(1, m) / 1.4f);
  }
#endif
  float normal = perfilFluxo00() ? PS_AV_TV : PS_AV_MAX;
  float d = (m == CONTA_PERFIL_MAX ? PS_AV_CHEIO : normal) * fatorTamanho();
#ifdef NV_TOUCH_UI
  if (layout_modo_mobile()) return d;
#endif
  // Pela largura real: abaixo de 100% a fila encolhe inteira, sem voltar a crescer.
  float util = NV_LAYOUT_REAL_W - 2.0f * NV_SP_TV_SAFE;
  return fminf(d, (util - fmaxf(0, m - 1) * NV_SP_FLOW00_ROW) / fmaxf(m, 1));
}

static float vaoDe(int m, float d) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return fminf(76.0f * NV_TELA_W / 1440.0f,
    (NV_TELA_W - 96.0f * NV_TELA_W / 1440.0f - m * d) / fmaxf(1, m - 1));
#endif
  float gap = m == CONTA_PERFIL_MAX ? PS_GAP_CHEIO :
              perfilFluxo00() ? PS_GAP_TV : PS_GAP_PERFIS;
  if (m < 2) return gap;
  return anim_clamp((NV_LAYOUT_REAL_W - 2.0f * NV_SP_TV_SAFE - m * d) / (m - 1),
                    NV_SP_FLOW00_ROW, gap);
}

// --- O CARTAO "+" E O RODAPE (2.1) -------------------------------------------
// O dono: "podemos colocar no painel de quick switch profile o botao de
// gerenciar e adicionar. Assim como adicionar no profile picker". O cartao
// "+" e o fim da fileira (o padrao de quem escolhe perfil em TV); os botoes
// ficam no rodape, para quem prefere a palavra ao simbolo.
static int podeAdicionar(void) {
  int m = perfis_n();
  return m > 0 && m < CONTA_PERFIL_MAX && perfis_indice_livre() > 0;
}
static int nFila(void) {
  int m = perfis_n();
  return m + (podeAdicionar() ? 1 : 0);
}
// O RODAPE aparece com a lista na tela (sem lista nao ha nada para gerenciar
// e o adicionar morreria sem conta viva).
static int rodapeVisivel(void) {
  return perfis_n() > 0 && !preparando;
}

// --- FUNDOS NOVOS (2.0): Filmes, Luz, Projetor (psestilos.h) -----------------
// Keep the selected background when automatic GPU adaptation changes effects.
// psestilos already omits decorative light and extra veils on lighter tiers.
static float filaY(void) {
#ifdef NV_DESKTOP_UI
  if (layout_desktop_ativo()) return NV_TELA_H * (352.0f / 900.0f);
#endif
  if (perfilFluxo00()) return PS_AV_TV_BASE + PS_CY - diametro(nFila());
  return PS_FILA_Y - diametro(nFila()) * 0.5f;
}

static int modoFundo(void) {
  int modo = ajustes_ps_fundo();
  return modo == PS_FUNDO_FILMES && muralN == 0 ? PS_FUNDO_LISTRAS : modo;
}

static const char *muralUrls[PS_MURAL_MAX];
static void montarCena(PSCena *c, int reduzida) {
  int m = perfis_n(), i;
  const ContaPerfil *p = m > 0 && foco >= 0 && foco < m ? perfis_item(foco) : NULL;
  memcpy(c->luz, muralLuz, sizeof c->luz);
  { int nf = nFila();
    float d = diametro(nf), vao = vaoDe(nf, d), larg = (float)nf * d + (float)(nf - 1) * vao;
    c->xFoco = m > 0 ? (NV_TELA_W - larg) * 0.5f + (float)foco * (d + vao) + d * 0.5f
                     : NV_TELA_W * 0.5f; }
  if (p8Ativo && p && P8_TEM(p8_avatar)) {
    P8Rect r = p8Rosto(foco);
    c->xFoco = r.x + r.w * 0.5f;
  }
  c->xFoco *= gfx_escala();   // psestilos desenha a cena em px reais
  c->perfil = p ? p->indice : 0;
  c->semParede = perfis_acesso_protegido(p);
  for (i = 0; i < muralN && i < PS_MURAL_MAX; i++) muralUrls[i] = muralCapas[i].url;
  c->mural = muralUrls;
  c->muralN = muralN;
  c->reduzida = reduzida;
  c->parado = pinDe >= 0;
}

// --- CONTINUAR SOB O AVATAR (2.0.3, variante D2) -----------------------------
static void contMontar(PSCont *k) {
  const PerfilCont *c = &k->c;
  char tempo[32];
  int mi = c->restanteMin < 1 ? 1 : c->restanteMin;
  if (mi >= 60) snprintf(tempo, sizeof tempo, i18n("%d h %02d"), mi / 60, mi % 60);
  else snprintf(tempo, sizeof tempo, i18n("%d min"), mi);
  if (c->serie && c->t > 0 && c->e > 0)
    snprintf(k->meta, sizeof k->meta, i18n("T%d \xc2\xb7 E%d \xc2\xb7 %s"), c->t, c->e, tempo);
  else if (!layout_desktop_ativo() && c->titulo[0])
    snprintf(k->meta, sizeof k->meta, i18n("%s · %s"), c->titulo, tempo);
  else snprintf(k->meta, sizeof k->meta, i18n("Filme \xc2\xb7 %s"), tempo);
}

static void contAtualizar(void) {
  int i, m = perfis_n(), quer = ajustes_ps_continuar();
  // #303: "Continuar na escolha de perfil" desligado = nenhum cartao montado
  // (nem a textura do cartaz pedida). O aviso discreto de trava (T4) continua
  // sendo preenchido respeitando p->temPin.
  if (contN != m || quer != contQuer) {
    PSCont anterior[CONTA_PERFIL_MAX];
    memcpy(anterior, contCard, sizeof anterior);
    memset(contCard, 0, sizeof contCard);
    if (quer) perfilcont_registrar();
    for (i = 0; i < m && i < CONTA_PERFIL_MAX; i++) {
      int tem = perfilcont_de(perfis_item(i), &contCard[i].c);
      contCard[i].tem = quer ? tem : 0;
      if (contCard[i].tem) contMontar(&contCard[i]);
    }
    if (p8Ativo) {
      int mudou = 0;
      for (i = 0; i < CONTA_PERFIL_MAX; i++) {
        if (anterior[i].tem != contCard[i].tem ||
            strcmp(anterior[i].c.contentId, contCard[i].c.contentId) != 0 ||
            strcmp(anterior[i].c.backdrop, contCard[i].c.backdrop) != 0 ||
            strcmp(anterior[i].c.logo, contCard[i].c.logo) != 0 ||
            fabs(anterior[i].c.posSeg - contCard[i].c.posSeg) > 0.5 ||
            fabs(anterior[i].c.durSeg - contCard[i].c.durSeg) > 0.5) {
          mudou = 1;
          break;
        }
      }
      if (mudou) p8BumpGeracao();
    }
    contN = m;
    contQuer = quer;
  }
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  if (!layout_desktop_ativo()) return;
  // A fila usa a mesma textura do cache de arte. Uma trava local ou de conta
  // vale mesmo quando chegou depois de o cartão entrar no cache.
  for (i = 0; i < m && i < CONTA_PERFIL_MAX; i++)
    contCard[i].tex = perfis_acao(i) == PERFIL_ACAO_ENTRAR && contCard[i].tem && contCard[i].c.poster[0]
      ? tex_obter_larg(contCard[i].c.poster, PS_CONT_W) : 0;
#endif
}

#if defined(NV_DESKTOP_UI) && defined(__APPLE__)

static float contAvisoY(float yTopo) { return yTopo + PS_CONT_PAD; }

static float contAlturaComAviso(float yTopo, float rodapeY) {
  const float minH = PS_CONT_H - 2.0f * NV_SP_IN_BADGE;
  float ch = PS_CONT_H;
  float sobra = yTopo + ch + 30.0f - (rodapeY - NV_SP_ICON_LABEL);
  if (sobra <= 0.0f) return ch;
  if (sobra > PS_CONT_H - minH) sobra = PS_CONT_H - minH;
  ch -= sobra;
  if (ch < minH) ch = minH;
  return ch;
}

#endif

// Desenha o cartao do perfil i centrado em cx, com o topo em yTopo. `f` e o foco
// (0..1): apagado a PS_CONT_APAGADO sem foco, cheio com foco. `larg` e a largura
// da coluna do perfil (diametro + vao), o teto do texto.
static void travaAvisoDesenhar(const char *aviso, float cx, float y, float af, float larg) {
  float ic = 14.0f, gap = 6.0f, maxTxt, totW, lx;
  TxtLinha l;
  if (!aviso || !aviso[0] || af < 0.01f) return;
  maxTxt = (larg > 64.0f ? larg - 16.0f : 240.0f) - ic - gap;
  if (maxTxt < 60.0f) maxTxt = 60.0f;
  l = txt_linha_corta(TXT_MINI, aviso, 196, 202, 216, 255, maxTxt);
  totW = ic + gap + (float)l.w;
  lx = cx - totW * 0.5f;
  gfx_icone((GfxRect){ lx, y + ((float)l.h - ic) * 0.5f, ic, ic },
            "aj_lock", 0.77f, 0.79f, 0.85f, 0.90f * af);
  txt_desenhar_alpha(l, lx + ic + gap, y, 0.90f * af);
}

#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
static void contDesenhar(int i, float cx, float yTopo, float f, float a, float larg,
                         int nada, float rodapeY) {
  const PSCont *k = &contCard[i];
  float af = a * (PS_CONT_APAGADO + (1.0f - PS_CONT_APAGADO) * (f > 1.0f ? 1.0f : f));
  float w = PS_CONT_W, ch = PS_CONT_H, x, y, livre;
  TxtLinha tit, meta;
  if (af < 0.01f) return;
  if (!k->tem) {
    if (nada) {
      TxtLinha l = txt_linha_bruta(F00_TXT(CAPTION), i18n("Nada a continuar"),
                                  GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255);
      if (k->c.travaAviso[0]) {
        float yn = yTopo + PS_CONT_H * 0.25f;
        txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, yn, af);
        travaAvisoDesenhar(k->c.travaAviso, cx, yn + (float)l.h + 10.0f, af, larg);
      } else {
        txt_desenhar_alpha(l, cx - (float)l.w * 0.5f,
                           yTopo + (PS_CONT_H - (float)l.h) * 0.5f, af);
      }
    }
    return;
  }
  // O CARTAO DEITADO DA HOME (continuar.c): capa em cover, veu so na base,
  // titulo, meta e a barra de progresso. Nada de material embaixo — o que o
  // dono reprovou no cartao antigo era ele parecer legenda; agora ele parece
  // o que a Home ja ensinou a pessoa a clicar.
  if (larg - 24.0f < w) w = larg - 24.0f;
  if (k->c.travaAviso[0] && rodapeVisivel())
    ch = contAlturaComAviso(yTopo, rodapeY);
  x = cx - w * 0.5f;
  { GfxRect card = { x, yTopo, w, ch };
    GfxRect sombra = { x - 16.0f, yTopo - 8.0f, w + 32.0f, ch + 32.0f };
    gfx_rect(sombra, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.55f * af);
    if (k->tex) {
      gfx_tex_aspect_atual = tex_aspecto(k->c.poster);
      gfx_card_forcar_cover_atual = 1.0f;
      gfx_rect(card, k->tex, GFX_CARD, 0.0f, 0.0f, 0.0f, PS_CONT_RAIO, 0, 0, 0, af);
      gfx_card_forcar_cover_atual = 0.0f;
      gfx_tex_aspect_atual = 0.0f;
    } else gfx_cor(card, PS_CONT_RAIO, NV_COR_ESQUELETO_R,
                   NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, af);
    gfx_veu_base(card, PS_CONT_RAIO, PS_CONT_VEU_F, PS_CONT_VEU_A * af); }
  // O TEXTO NA BASE, como no cartao da Home: titulo em cima da meta, a barra
  // embaixo dos dois.
  livre = w - PS_CONT_PAD * 2.0f;
  tit = txt_linha_corta_bruta(F00_TXT(CAPTION_STRONG), k->c.titulo,
                              GFX_TOK_BYTES(NV_C_GLASS_FG), 255, livre);
  meta = txt_linha_corta_bruta(F00_TXT(MIN), k->meta, GFX_TOK_BYTES(NV_C_GLASS_FG_88), 255, livre);
  y = yTopo + ch - PS_CONT_PAD - PS_CONT_BAR - 6.0f
      - (float)meta.h - 4.0f - (float)tit.h;
  txt_desenhar_alpha(tit, x + PS_CONT_PAD, y, af);
  y += (float)tit.h + 4.0f;
  txt_desenhar_alpha(meta, x + PS_CONT_PAD, y, af);
  { float pr = k->c.progresso > 1.0f ? 1.0f : (k->c.progresso < 0.0f ? 0.0f : k->c.progresso);
    float h = PS_CONT_BAR, bh = yTopo + ch - PS_CONT_PAD - h;
    gfx_cor((GfxRect){ x + PS_CONT_PAD, bh, livre, h }, 0.5f, 1, 1, 1, 0.25f * af);
    if (pr > 0.0f) {
      float cheio = livre * pr;
      if (cheio < h) cheio = h;
      gfx_cor((GfxRect){ x + PS_CONT_PAD, bh, cheio, h }, 0.5f, 1, 1, 1, 0.98f * af); } }
  if (k->c.travaAviso[0])
    travaAvisoDesenhar(k->c.travaAviso, cx, contAvisoY(yTopo), af, larg);
}

#endif

// --- AMBIENTE DO PERFIL (2.0, variante A) ------------------------------------
//
// Com AJ_PS_FUNDO = 2 o fundo e a arte propria do perfil em foco
// (ContaPerfil.fundoUrl), desfocada e com veu, e a troca de foco e um
// cross-fade de 0,45 s. O desfoque vem de gfx_desfocado (copia 96x54 guardada
// por arte), entao o quadro nao aloca nem refaz nada: so desenha duas texturas.
// #295: a profile WITHOUT background art used to fall back to the poster wall,
// which is exactly the "Filmes" screen — the setting looked broken. The art
// now falls back to the profile's own AVATAR, blurred and enlarged through the
// same gfx_desfocado copy, under a wash of the profile colour; with no avatar
// either, the uncovered part is the "Luz" style (the profile colour as light),
// never the movie wall.
#define PS_AMB_VEU     0.55f   // brilho .6 + veu .34 do mockup, num so preto
// A blurred avatar is a saturated colour field, much brighter than a backdrop:
// it gets a darker veil and a wash of the profile colour on top.
#define PS_AMB_VEU_AV  0.62f
#define PS_AMB_COR_AV  0.22f
#define PS_AMB_LARG    480.0f
static int   ambAtual = -1, ambAnt = -1;
static float ambT = 1.0f;                       // 0..1: de ambAnt para ambAtual
static GLuint ambFonte[CONTA_PERFIL_MAX];       // textura nitida (pedida no update)
static int   ambAtualPronto;                    // o desenho conseguiu a copia desfocada

// The image behind profile i: its background art, else its avatar (#295).
static const char *ambUrl(int i) {
  const ContaPerfil *p = i >= 0 && i < CONTA_PERFIL_MAX ? perfis_item(i) : NULL;
  if (!p || perfis_acesso_protegido(p)) return NULL;
  if (p->fundoUrl[0]) return p->fundoUrl;
  if (p->avatarUrl[0]) return p->avatarUrl;
  return NULL;
}
static int ambEhAvatar(int i) {
  const ContaPerfil *p = i >= 0 && i < CONTA_PERFIL_MAX ? perfis_item(i) : NULL;
  return p && !p->fundoUrl[0] && p->avatarUrl[0];
}

static int ambTemUrl(int i) { return ambUrl(i) != NULL; }

// Copia desfocada pronta de um perfil, ou 0 (sem arte, ainda baixando, ou o
// limite de geracoes por quadro do gfx_desfocado).
static GLuint ambDesfocada(int i) {
  const char *u = ambUrl(i);
  if (!u || !ambFonte[i]) return 0;
  return gfx_desfocado(ambFonte[i], u);
}

// One profile's layer: the blurred image, plus the colour wash on an avatar.
static void ambCamada(int i, GLuint t, float alfa) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float r, g, b;
  const ContaPerfil *p = perfis_item(i);
  // A square (or portrait) avatar would be letterboxed by GFX_CARD's contain
  // rule; the ambient must fill the screen, so it is forced to cover.
  gfx_tex_aspect_atual = tex_aspecto(ambUrl(i));
  gfx_card_forcar_cover_atual = ambEhAvatar(i) ? 1.0f : 0.0f;
  gfx_rect(tela, t, GFX_CARD, 0, 0, 0, 0.0f, 1, 1, 1, alfa);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0;
  if (ambEhAvatar(i) && p && corDe(p->corHex, &r, &g, &b)) {
    corLegivel(&r, &g, &b);
    gfx_cor(tela, 0.0f, r, g, b, PS_AMB_COR_AV * alfa);
  }
}

static void ambTrocar(int novo) {
  if (novo == ambAtual) return;
  ambAnt = ambAtual;
  ambAtual = novo;
  ambT = 0.0f;
}

static void ambAtualizar(float dt, int reduzida) {
  int i, m = perfis_n();
  if (ajustes_ps_fundo() != 2) { ambAtual = ambAnt = -1; ambT = 1.0f; return; }
  // O pedido fica no update, como o do mural: o desenho so consulta GLuint.
  for (i = 0; i < CONTA_PERFIL_MAX; i++) {
    const ContaPerfil *p = i < m ? perfis_item(i) : NULL;
    const char *u = p ? ambUrl(i) : NULL;
#ifdef NV_DESKTOP_UI
    if (layout_desktop_ativo()) { ambFonte[i] = u ? tex_obter_larg_qualquer(u, NV_TELA_W) : 0; continue; }
#endif
    ambFonte[i] = u ? tex_obter_larg_qualquer(u, PS_AMB_LARG) : 0;
  }
  ambTrocar(previaAtual);
  // O relogio so anda com a arte nova pronta: sem isso o fade gastaria os
  // 0,45 s baixando e a arte entraria de repente no fim.
  if (ambT < 1.0f && (!ambTemUrl(ambAtual) || ambAtualPronto)) {
    if (reduzida) ambT = fminf(1, ambT + dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS);
    else ambT = anim_mola(ambT, 1.0f, dt, NV_MOTION_VEIL_K);
  }
}

// Desenha a camada de arte e devolve o quanto dela cobre a tela (0..1), para o
// mural preencher o resto.
static float ambDesenhar(float a) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float te = ambT;
  GLuint ta = ambAnt != ambAtual ? ambDesfocada(ambAnt) : 0;
  GLuint tn = ambDesfocada(ambAtual);
  // A anterior fica por baixo, cheia, quando a nova a cobre; se a nova nao tem
  // arte a anterior SAI (e o mural entra no lugar).
  float pa = ta && te < 1.0f ? (tn ? 1.0f : 1.0f - te) : 0.0f;
  float na = tn ? te : 0.0f;
  float cob = 1.0f - (1.0f - pa) * (1.0f - na);
  ambAtualPronto = tn != 0 || !ambTemUrl(ambAtual);
  if (pa > 0.0f) ambCamada(ambAnt, ta, a * pa);
  if (na > 0.0f) ambCamada(ambAtual, tn, a * na);
  if (cob > 0.0f) {
    // The veil follows whichever layer dominates, so the cross-fade between a
    // backdrop and an avatar does not pump in brightness.
    float vAt = ambEhAvatar(ambAtual) ? PS_AMB_VEU_AV : PS_AMB_VEU;
    float vAn = ambEhAvatar(ambAnt) ? PS_AMB_VEU_AV : PS_AMB_VEU;
    float veu = (pa > 0.0f && na > 0.0f) ? vAn + (vAt - vAn) * te
              : (na > 0.0f ? vAt : vAn);
    gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, veu * a * cob);
  }
  return cob;
}

static void gifReset(void);

static void pinInvalidar(void) {
  pthread_mutex_lock(&pinTrava);
  atomic_fetch_add(&pinGeracao, 1);
  atomic_store(&resultadoPin, 0);
  pthread_mutex_unlock(&pinTrava);
  verificando = 0;
  memset(pinPontos, 0, sizeof pinPontos);
  memset(pin, 0, sizeof pin);
}

static void previaAtualizar(float dt, Uint32 agora, int reduzida) {
  if (pinDe < 0 && !perfisedit_aberto()) {
    const ContaPerfil *p = !fase && !preparando ? perfis_item(foco) : NULL;
    int candidato = p && !p->temPin && perfis_acao(foco) == PERFIL_ACAO_ENTRAR ? foco : -1;
    if (candidato != previaCandidata) {
      previaCandidata = candidato;
      previaDesde = agora;
    }
    if (agora - previaDesde >= NV_VARRE_REPETE_MS) previaAtual = previaCandidata;
  }
  for (int i = 0; i < CONTA_PERFIL_MAX; i++) {
    float alvo = previaAtual == i ? 1.0f : 0.0f;
    if (reduzida) {
      float passo = dt * 1000.0f / NV_MOTION_FADE_REDUCED_MS;
      previaOp[i] += anim_clamp(alvo - previaOp[i], -passo, passo);
      previaY[i].x = alvo;
      previaY[i].v = 0;
    } else {
      if (alvo > 0) {
        previaY[i].x = anim_mola2(&previaY[i].v, previaY[i].x, 1, dt, NV_MOTION_GLIDE_W);
        previaOp[i] = previaY[i].x;
      } else {
        previaOp[i] = anim_mola(previaOp[i], 0, dt, NV_MOTION_FOCUS_K);
        if (previaOp[i] < 0.001f) previaY[i].x = previaY[i].v = 0;
      }
    }
  }
}

// Com o modal de gerenciar aberto, a luz atrás segue o perfil em edição.
static void veuDoEditor(int *slot, int *gerenciar) {
  if (!perfisedit_aberto() || !editorFluxo00()) return;
  int dono = perfisedit_veu();
  *gerenciar = dono == PERFISEDIT_VEU_GERENCIAR;
  if (dono == PERFISEDIT_VEU_ADICIONAR) *slot = perfis_n();
  for (int i = 0; dono > 0 && i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (p && p->indice == dono) *slot = i;
  }
}

// O fundo borrado do modal é uma captura única. Ela só se refaz enquanto a luz
// troca de dono, no passo do véu (até 10 vezes por segundo), e depois para.
static void veuDoModal(float dt) {
  static float cor[3], espera;
  static int antes;
  int modal = (perfisedit_aberto() || pinDe >= 0) && modoFundo() == PS_FUNDO_LISTRAS;
  float dif = 0;
  for (int i = 0; i < 3; i++) dif = fmaxf(dif, fabsf(p8Cena.rgb[i] - cor[i]));
  espera += dt;
  if (modal && (!antes || (dif > 4.0f && espera >= 0.1f))) {
    gfx_modal_blur_invalidar();
    memcpy(cor, p8Cena.rgb, sizeof cor);
    espera = 0;
  }
  antes = modal;
}

static void atualizarFilaTV(float dt, int reduzida) {
  int total = nFila();
  int slot = foco, gerenciar = !perfis_n() || fase != 0;
  veuDoEditor(&slot, &gerenciar);
  float d = diametro(total), passo = d + vaoDe(total, d);
  float centro = 0.5f + (slot - 0.5f * (total - 1)) * passo / NV_TELA_W;
  if (!p8Cena.initialized && !p8Cena.entering) p8_init(&p8Cena, foco);
  p8Cena.slot = slot;
  p8Cena.manage = gerenciar;
  // T13: nao pedir arte nem mostrar o historico antes do foco estabilizar.
  P8Input in = p8MontarEntrada(reduzida);
  int aguardando = previaAtual != foco || previaCandidata != foco;
  p8AtualizarMidia(in.allowed, in.blocked || aguardando);
  in = p8MontarEntrada(reduzida);
  in.blocked = in.blocked || aguardando;
  p8_tick_fila(&p8Cena, in, dt, centro, slot >= perfis_n());
  veuDoModal(dt);
}

static void selecionarSlot(int slot) {
  const ContaPerfil *p = perfis_item(slot);
  foco = slot;
  chavePerfil = p ? p->indice : (podeAdicionar() && slot == perfis_n() ? PS_ADICIONAR : PS_SEM_PERFIL);
}

static void restaurarPerfil(void) {
  int m = perfis_n(), encontrado = -1;
  int mudouSlots = 0, mudouPinOuSnap = 0;
  uint64_t idAtual = perfis_identidade_geracao();
  int snapAtual = perfis_pin_snapshot_confirmado();
  int mudouIdExterna = (p8IdentidadeVista != 0 && idAtual != p8IdentidadeVista);
  if (p8SnapshotConfirmadoVisto >= 0 && snapAtual != p8SnapshotConfirmadoVisto)
    mudouPinOuSnap = 1;
  for (int i = 0; i < CONTA_PERFIL_MAX; i++) {
    const ContaPerfil *p = i < m ? perfis_item(i) : NULL;
    int id = p ? p->indice : PS_SEM_PERFIL;
    int pinFlag = p ? (p->temPin ? 1 : 0) : -1;
    if (p && id == chavePerfil) encontrado = i;
    if (p8PinVisto[i] != pinFlag) {
      p8PinVisto[i] = pinFlag;
      mudouPinOuSnap = 1;
    }
    if (perfilNosSlots[i] != id) {
      perfilNosSlots[i] = id;
      mudouSlots = 1;
      contN = -1;
      previaCandidata = previaAtual = -1;
      previaOp[i] = 0;
      previaY[i].x = previaY[i].v = 0;
      avUrl[i][0] = 0;
      avRevela[i] = (RevelaArte){0};
      if (i == foco) gifReset();
    }
  }
  p8IdentidadeVista = idAtual;
  p8SnapshotConfirmadoVisto = snapAtual;
  if (mudouIdExterna || mudouPinOuSnap) contN = -1;
  if (pinDe >= 0) {
#ifdef AJUSTES_TESTE
    if (pinStubAtivo) return;
#endif
    if (encontrado < 0 || !perfis_identidade_atual(pinIdentidade)) {
      pinInvalidar();
      pinVisivel = pinDe = -1;
    } else pinVisivel = pinDe = encontrado;
  }
  if (encontrado >= 0) foco = encontrado;
  else if (chavePerfil == PS_ADICIONAR && podeAdicionar()) foco = m;
  else if (m) {
    if (chavePerfil == PS_SEM_PERFIL) selecionarSlot(perfis_indice_sugerido());
    else if (p8Ativo || p8PodeAtivar()) selecionarSlot(0);
    else selecionarSlot(foco < m ? foco : m - 1);
  } else { foco = 0; fase = 0; }

  if (p8Cena.entering && idAtual != p8EntradaIdentidade) {
    p8Cena.entering = p8Cena.waitingHome = false;
    p8Cena.landing = 0.0f;
    p8EntradaIdentidade = 0;
    concluido = preparando = 0;
    mudouIdExterna = 1;
  }
  int podeP8 = p8PodeAtivar();
  if (!podeP8) {
    if (perfilFluxo00() && (mudouSlots || mudouPinOuSnap || mudouIdExterna)) {
      p8BumpGeracao();
      previaCandidata = previaAtual = -1;
    }
    if (p8Ativo) {
      p8Sair();
      for (int i = 0; i < CONTA_PERFIL_MAX; i++)
        animFoco[i] = (i == foco && !fase) ? 1.0f : 0.0f;
      animBotao[0] = 0.0f;
      animBotao[1] = fase ? 1.0f : 0.0f;
    }
  } else if (!p8Ativo) {
    p8Ativo = 1;
    p8BumpGeracao();
    p8_init(&p8Cena, foco);
    p8Cena.manage = (fase != 0);
  } else {
    if (mudouSlots || mudouPinOuSnap || mudouIdExterna) p8BumpGeracao();
    if (foco >= 0 && foco < P8_COUNT) p8Cena.slot = foco;
  }
}

static int semConta(void) {
#ifdef AJUSTES_TESTE
  if (psSyncTeste >= 0) return psSyncTeste == SYNC_PARADO;
#endif
  return !sessao_logada();
}

static int cargaComSaida(void) {
  return semConta() || estadoSync() == SYNC_FALHOU || cargaDemorada;
}

static int acaoDaCarga(void) {
  return semConta() || loginFocado;
}

void perfilsel_iniciar(void) {
  int i;
  rostoFoco = 0;
  gifReset();
#ifdef NV_TOUCH_UI
  psToqueX = 0.0f; psToqueLivre = 0;
#endif
  concluido = sair = repetir = 0;
  arranqueAutomatico = trocaPedida = 0;
  preparando = 0;
  pinDe = pinVisivel = -1;
  pinInvalidar();
  pinTremor = pinErroAlfa = 0;
  pinFoco = PS_PIN_INICIO;
  pinErrado = 0;
  pinRede = 0;
  aguardandoLista = cargaDemorada = loginFocado = 0;
#ifdef AJUSTES_TESTE
  pinStubAtivo = 0;
#endif
  verificando = 0;
  perfilTempo = animEntrada = 0.0f;
  animPin = pinVel = pinCartao = 0;
  memset(pinPontos, 0, sizeof pinPontos);
  fase = 0;
  botao = 0;
  animTile = 0.0f;
  animBotao[0] = animBotao[1] = 0.0f;
  memset(&gestao, 0, sizeof gestao);
  perfisedit_fechar();
  cachearte_limpar_referencias_grupo(NV_CACHE_ARTE_GRUPO_PERFIL);
  muralN = 0;
  muralConfigurar();
  muralRevisao = ~0u;
  muralTempo = 0.0f;
  muralBurstTempo = 0.0f;
  muralPressao = 0.0f;
  muralParticulasIniciar();
  muralBurstIniciar();
  memset(avRevela, 0, sizeof avRevela);
  memset(avUrl, 0, sizeof avUrl);
  memset(&perfilBorda, 0, sizeof perfilBorda);
  memset(previaOp, 0, sizeof previaOp);
  memset(previaY, 0, sizeof previaY);
  previaCandidata = previaAtual = -1;
  previaDesde = 0;
  // O cursor nasce no perfil ativo. A regra vive em perfis.c porque e ela que
  // um teste sem SDL consegue provar.
  memset(perfilNosSlots, 0, sizeof perfilNosSlots);
  for (i = 0; i < CONTA_PERFIL_MAX; i++) p8PinVisto[i] = -1;
  p8IdentidadeVista = 0;
  p8SnapshotConfirmadoVisto = -1;
  // A nova abertura começa a frio também em 8/8. Sem descartar a textura
  // anterior, o limite de 20 Hz exibia o véu antigo nos primeiros quadros.
  p8Sair();
  selecionarSlot(perfis_indice_sugerido());
  restaurarPerfil();  // Inicializa a cena certa para a quantidade de perfis.
  p8CapturarAssinatura();
  contN = -1;
  ambAtual = ambAnt = -1; ambT = 1.0f; ambAtualPronto = 0;
  paredePendente = !perfis_pin_snapshot_confirmado();
  if (!paredePendente) psparede_registrar();
  psestilos_iniciar();
  for (i = 0; i < CONTA_PERFIL_MAX; i++) animFoco[i] = (i == foco) ? 1.0f : 0.0f;
  muralAtualizarAlvosLuz();
  memcpy(muralLuz, muralLuzAlvo, sizeof muralLuz);
  memcpy(muralLuzInicio, muralLuzAlvo, sizeof muralLuzInicio);
  memcpy(muralLuzAlvoAnterior, muralLuzAlvo, sizeof muralLuzAlvoAnterior);
  muralLuzTempo = 0.30f;
}

void perfilsel_iniciar_troca(void) {
  perfilsel_iniciar();
  trocaPedida = 1;
}

void perfilsel_iniciar_arranque(void) {
  perfilsel_iniciar();
  arranqueAutomatico = 1;
}

static void *fioVerificar(void *u) {
  PinTarefa *t = u;
  // A verificacao mora em perfis.c, que e o unico lugar que monta o corpo da
  // RPC. Aqui havia uma segunda copia com snprintf, e ela nao escapava o PIN:
  // uma aspa digitada quebrava o JSON e o servidor recusava tudo.
  // Tres respostas: 1 aceitou, 0 recusou, -1 nao deu para perguntar. O ultimo
  // caso vira -2 aqui (o codigo de "sem conexao" desta tela), e nao -1: dizer
  // "PIN incorreto" a quem esta sem rede e acusar a pessoa do erro do aparelho.
  int atual = t->geracao == atomic_load(&pinGeracao) && perfis_sessao_atual(t->sessao);
  int v = atual ? perfis_verificar_pin(t->indice, t->valor) : -1;
  // O PIN sai da memoria assim que deixa de ser necessario. Nao ha log dele em
  // lugar nenhum deste arquivo, e nao pode passar a haver.
  memset(t->valor, 0, sizeof t->valor);
  pthread_mutex_lock(&pinTrava);
  if (t->geracao == atomic_load(&pinGeracao) && perfis_sessao_atual(t->sessao))
    atomic_store(&resultadoPin, v > 0 ? 1 : (v < 0 ? -2 : -1));
  pthread_mutex_unlock(&pinTrava);
  free(t);
  return NULL;
}

// Chamado somente após autorizar a entrada, inclusive ao confirmar o PIN.
// A fila com Adicionar também faz a transição, sem adotar a geometria 8/8.
static void confirmarPerfilManual(int indice) {
  perfis_definir_ativo(indice);
  if ((p8Ativo || perfilFluxo00()) && P8_TEM(p8_enter) && P8_TEM(p8_home)) {
    if (!p8Cena.initialized) p8_init(&p8Cena, foco);
    p8EntradaIdentidade = perfis_identidade_geracao();
    p8IdentidadeVista = p8EntradaIdentidade;
    p8LevaConfirmar(indice);
    p8_enter(&p8Cena);
  }
  concluido = 1;
}

static void escolher(int i) {
  const ContaPerfil *p = perfis_item(i);
  switch (perfis_acao(i)) {
    case PERFIL_ACAO_PIN:
      pinInvalidar();
      pinDe = pinVisivel = i; pinFoco = PS_PIN_INICIO; pinErrado = pinRede = 0;
      pinIdentidade = perfis_identidade_geracao();
      pinTremor = 0;
      pinRevela = (RevelaArte){0};
      pinBorda = pinBordaY = (AnimBorda){0};
      return;
    case PERFIL_ACAO_ENTRAR:
      if (p && perfis_entrada_autorizada(i, 0)) confirmarPerfilManual(p->indice);
      return;
    case PERFIL_ACAO_BLOQUEADA:
      if (!perfis_pin_snapshot_confirmado() && estadoSync() != SYNC_RODANDO)
        repetir = 1;
      return;
    default:
      return;
  }
}

// Starts the async check of the typed PIN (one server round trip, in a thread
// so the screen does not freeze).
static void pinVerificar(void) {
  PinTarefa *t;
  const ContaPerfil *p = perfis_item(pinDe);
  if (strlen(pin) != PS_PIN_LEN) return;
  pinSessao = perfis_sessao_geracao();
  t = malloc(sizeof *t);
  if (!t || !p || p->indice != chavePerfil || !perfis_identidade_atual(pinIdentidade)) {
    free(t); pinInvalidar(); pinRede = 1; return;
  }
  t->geracao = atomic_load(&pinGeracao);
  t->indice = pinIndice = p->indice;
  t->sessao = pinSessao;
  snprintf(t->valor, sizeof t->valor, "%s", pin);
  verificando = 1;
  pinErrado = pinRede = 0;
  atomic_store(&resultadoPin, 0);
#ifdef AJUSTES_TESTE
  if (pinAdiarTeste) { memset(t->valor, 0, sizeof t->valor); free(t); return; }
#endif
  if (pthread_create(&fioPin, NULL, fioVerificar, t) == 0) pthread_detach(fioPin);
  else { memset(t->valor, 0, sizeof t->valor); free(t); pinInvalidar(); pinRede = 1; }
}

// One digit, from the pad or the remote's number keys. The 4th one verifies.
static void pinDigito(int digito) {
  size_t z = strlen(pin);
  if (z >= PS_PIN_LEN) return;
  if (pinErrado) {
    pinTremor = pinErroAlfa = 0;
    pinPontos[0] = 1;
  }
  pin[z] = (char)('0' + digito); pin[z + 1] = 0;
  pinErrado = pinRede = 0;
  if (z + 1 == PS_PIN_LEN) pinVerificar();
}

static int digitoDaTecla(SDL_Keycode k) {
  if (k >= SDLK_0 && k <= SDLK_9) return (int)(k - SDLK_0);
  if (k >= SDLK_KP_1 && k <= SDLK_KP_9) return (int)(k - SDLK_KP_1) + 1;
  return k == SDLK_KP_0 ? 0 : -1;
}

// Sair do PIN por toque (iOS esconde o Voltar nativo no seletor): num gesto só
// invalida a verificação em voo, apaga o que foi digitado e volta ao seletor,
// sem escolher nem autenticar ninguém.
static void pinCancelarToque(int a, int b) {
  (void)a; (void)b;
  if (pinDe < 0 || preparando) return;
  pinInvalidar();
  pinErrado = pinRede = 0;
  pinDe = -1;
}

// «Voltar» em pílula, só no layout mobile com tela de toque: na TV (controle,
// Magic Remote, Android TV) nada é desenhado nem registrado.
static void desenharVoltarToque(float a, PonteiroFn ativar) {
  if (!perfis_ui_voltar_toque_ativo() || gfx_transformado()) return;
  const char *rotulo = i18n("Voltar");
  GfxRect r = { NV_SP_TV_SAFE + nv_inset_e, NV_SP_TV_SAFE + nv_inset_t,
                modal21_botao_largura(rotulo, "aj_arrow-left"), PS_ILHA_H };
  perfis_ui_cor(r, r.h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
  modal21_botao(r, rotulo, "aj_arrow-left", 0, MODAL21_BTN_NORMAL, a);
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ativar, 0, 0);
}

static void eventoPin(SDL_Keycode k) {
  if (verificando) {
    if (k == SDLK_AC_BACK || k == SDLK_ESCAPE) {
      pinInvalidar();
      pinRede = pinErrado = 0;
    }
    return;
  }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE) {
    if (pin[0]) { pin[strlen(pin) - 1] = 0; pinErrado = pinRede = 0; }
    else { pinInvalidar(); pinDe = -1; }
    return;
  }
  // The remote's number keys type straight in, wherever the focus is.
  int digito = digitoDaTecla(k);
  if (digito >= 0) { pinDigito(digito); return; }
  if (k == SDLK_BACKSPACE) { if (pin[0]) { pin[strlen(pin) - 1] = 0; pinErrado = pinRede = 0; } return; }
  if (k == SDLK_LEFT) {
    if (pinFoco % PS_TECLA_COLS > 0 && pinFoco - 1 != PS_PIN_VAZIO) pinFoco--;
    else anim_borda_bater(&pinBorda, -NV_MOTION_SHAKE_PX);
    return;
  }
  if (k == SDLK_RIGHT) {
    if (pinFoco % PS_TECLA_COLS < PS_TECLA_COLS - 1) pinFoco++;
    else anim_borda_bater(&pinBorda, NV_MOTION_SHAKE_PX);
    return;
  }
  if (k == SDLK_UP) {
    if (pinFoco >= PS_TECLA_COLS) pinFoco -= PS_TECLA_COLS;
    else anim_borda_bater(&pinBordaY, -NV_MOTION_SHAKE_PX);
    return;
  }
  if (k == SDLK_DOWN)  {
    if (pinFoco + PS_TECLA_COLS < PS_TECLA_COLS * PS_TECLA_LINS) {
      pinFoco += PS_TECLA_COLS;
      if (pinFoco == PS_PIN_VAZIO) pinFoco = PS_PIN_ZERO;   // "7" goes down to "0"
    } else anim_borda_bater(&pinBordaY, NV_MOTION_SHAKE_PX);
    return;
  }
  if (k != SDLK_RETURN && k != SDLK_KP_ENTER) return;
  if (pinFoco == PS_PIN_APAGAR) { if (pin[0]) pin[strlen(pin) - 1] = 0; return; }
  if (pinFoco == PS_PIN_VAZIO) return;
  pinDigito(pinFoco == PS_PIN_ZERO ? 0 : pinFoco + 1);
}

// As ativações de um quadro anterior continuam na lista do ponteiro até o
// próximo desenho. Um OK em Gerenciar já encerrou a interação com a fileira.
static int t11BloqueiaFileira(void) {
  return gestao.ativa && (gestao.entrar || !gestao.passou);
}

static void perfilFocar(int slot, int indice) {
  if (t11BloqueiaFileira()) return;
  const ContaPerfil *p = perfis_item(slot);
  if (!preparando && pinDe < 0 && !p8Cena.entering && p && p->indice == indice) {
#ifdef NV_TOUCH_UI
    psToqueLivre = 0;
#endif
    selecionarSlot(slot);
    fase = 0;
    if (p8Ativo && slot >= 0 && slot < P8_COUNT) {
      if (p8Cena.slot != slot || p8Cena.manage) {
        p8Cena.preview = -1;
        p8Cena.cinema = 0.0f;
        p8Cena.age = 0.0f;
      }
      p8Cena.slot = slot;
      p8Cena.manage = false;
    }
  }
}
static void perfilAtivar(int slot, int indice) {
  if (t11BloqueiaFileira()) return;
  const ContaPerfil *p = perfis_item(slot);
  if (!preparando && pinDe < 0 && !p8Cena.entering && p && p->indice == indice) {
    selecionarSlot(slot);
    fase = 0;
    if (p8Ativo && slot >= 0 && slot < P8_COUNT) {
      p8Cena.slot = slot;
      p8Cena.manage = false;
      p8Cena.preview = -1;
      p8Cena.cinema = 0.0f;
      p8Cena.age = 0.0f;
    }
    escolher(slot);
  }
}
static void pinFocar(int tecla, int b) {
  (void)b;
  if (pinDe >= 0 && !verificando && !preparando &&
      tecla >= 0 && tecla < PS_TECLA_COLS * PS_TECLA_LINS && tecla != PS_PIN_VAZIO)
    pinFoco = tecla;
}
static void cargaFocar(int login, int b) {
  (void)b;
  if (!perfis_n() && cargaComSaida()) loginFocado = login;
}

static void perfisRetentar(int a, int b) {
  (void)a; (void)b;
  if (preparando || perfis_n() || (!cargaDemorada && estadoSync() != SYNC_FALHOU)) return;
  repetir = 1;
  aguardandoLista = cargaDemorada = loginFocado = 0;
}

static void voltarLogin(int a, int b) {
  (void)a; (void)b;
  if (preparando || perfis_n() || !cargaComSaida()) return;
  pinInvalidar();
  saidaSessao = perfis_sessao_geracao();
  sair = -1;
}

// O "+" da fileira e os dois botoes do rodape, para o toque.
static void tileFocar(int a, int b) {
  if (t11BloqueiaFileira()) return;
  (void)b;
  if (!preparando && !p8Cena.entering && pinDe < 0 && a == perfis_n()) { selecionarSlot(a); fase = 0; }
}
static void tileAtivar(int a, int b) {
  if (t11BloqueiaFileira()) return;
  (void)b;
  if (!preparando && !p8Cena.entering && pinDe < 0 && a == perfis_n() && podeAdicionar()) {
    selecionarSlot(a);
    fase = 0;
    perfisedit_abrir(PERFISEDIT_ADICIONAR | (editorFluxo00() ? PERFISEDIT_FLUXO00 : 0));
  }
}
static void botaoFocar(int i, int b) {
  (void)b;
  if (!preparando && pinDe < 0 && !p8Cena.entering && rodapeVisivel()) {
    fase = 1; botao = i;
    if (p8Ativo && i == 1) {
      p8Cena.manage = true;
      p8Cena.preview = -1;
      p8Cena.cinema = 0.0f;
      p8Cena.age = 0.0f;
    }
  }
}
static void botaoAtivar(int i, int b) {
  (void)b;
  if (!preparando && pinDe < 0 && !p8Cena.entering && rodapeVisivel()) {
    fase = 1;
    if (i == 0 && !podeAdicionar()) return;   // lista cheia: o botao e mudo
    botao = i;
    if (p8Ativo && i == 1) {
      p8Cena.manage = true;
      p8Cena.preview = -1;
      p8Cena.cinema = 0.0f;
      p8Cena.age = 0.0f;
    }
    perfisedit_abrir((i == 0 ? PERFISEDIT_ADICIONAR : 0) |
                     (editorFluxo00() ? PERFISEDIT_FLUXO00 : 0));
  }
}

static void t11Transferir(void) {
  gestao.passou = 1;
  if (gestao.entrar) perfisedit_abrir(0);
  else if (perfisedit_aberto()) perfisedit_fechar();
}

static void t11Iniciar(int entrar) {
  int reduzida = ajustes_animacoes_reduzidas();
  int reversao = gestao.ativa && !gestao.reverter && gestao.entrar != entrar &&
                 (reduzida ? !gestao.passou : !entrar);
  float decorrido = gestao.ms;
  T11Pose de = t11Pose();
  memset(&gestao, 0, sizeof gestao);
  gestao.identidade = perfis_identidade_geracao();
  gestao.de = de;
  gestao.entrar = entrar;
  gestao.inicio = gestao.ativa = 1;
  gestao.reduzida = reduzida;
  gestao.reverter = reversao;
  if (reversao) {
    gestao.fim = decorrido;
    // Antes de M o foco ainda pertence à origem.
    if (reduzida) gestao.passou = 1;
    else t11Transferir();
    if (decorrido <= 0) gestao.ativa = 0;
  } else if (reduzida) {
    // Back após M encurta a saída ao alfa já visível. O OK repetido em
    // M+1 inicia o novo ciclo inteiro de 120 ms (R11.4).
    gestao.marco = F07_REDUZIDO_MS * 0.5f * (entrar ? 1 : de.fileira);
    gestao.fim = gestao.marco + F07_REDUZIDO_MS * 0.5f;
    if (gestao.marco <= 0) t11Transferir();
  } else {
    gestao.fim = NV_MOTION_SETTINGS_DEPTH_MS;
    t11Transferir();
  }
  // Na saída reduzida o aro continua opaco até M. Os discos que somem
  // não podem receber cliques, nem trocar o alvo associado ao OK na fila.
  if (perfisedit_aberto()) perfisedit_suspender_ponteiro_grade(!gestao.passou);
}

static void gerenciarAtivar(int i, int b) {
  // Só o mural abre a grade G-08. Os outros fundos abrem o modal do Fluxo00.
  if (i != 1 || !p8EhTv() || p8Ativo || editorFluxo00()) { botaoAtivar(i, b); return; }
  if (preparando || p8Cena.entering || pinDe >= 0 || !rodapeVisivel() || perfisedit_aberto()) return;
  fase = botao = 1;
  if (gestao.ativa && !gestao.passou) { gestao.tecla = SDLK_RETURN; return; }
  t11Iniciar(1);
}

// O app processa KEYDOWN antes do update. Só o update sabe se este quadro
// alcança M. A tecla do próprio marco vai direto ao novo alvo.
static int t11Evento(const SDL_Event *e) {
  if (e->type != SDL_KEYDOWN) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  int voltar = nv_tecla_voltar(e), ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (gestao.ativa && !gestao.passou) {
    if (e->key.repeat && (voltar || ok)) return 1;
    if (voltar) gestao.tecla = SDLK_ESCAPE;
    else if (gestao.tecla != SDLK_ESCAPE &&
             (ok || k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT))
      gestao.tecla = k;
    return 1;
  }
  if (voltar && fase && botao == 1 && !p8Ativo && p8EhTv() && !editorFluxo00() &&
      perfisedit_aberto() && perfisedit_na_grade()) {
    if (!e->key.repeat) t11Iniciar(0);
    return 1;
  }
  return 0;
}

static void t11Atualizar(float dt) {
  if (!gestao.ativa && !gestao.fila) return;
  if (p8Ativo || !p8EhTv() || editorFluxo00() || !rodapeVisivel() || !perfis_identidade_atual(gestao.identidade) ||
      (perfisedit_aberto() && !perfisedit_na_grade()) || !fase) {
    if (perfisedit_aberto()) perfisedit_suspender_ponteiro_grade(0);
    memset(&gestao, 0, sizeof gestao);
    return;
  }
  int passou = gestao.passou;
  SDL_Keycode repetirTecla = passou ? gestao.fila : 0;
  if (passou) gestao.fila = 0;
  if (!gestao.inicio) gestao.ms += f07_dt(dt) * 1000;
  if (!passou && gestao.ms >= gestao.marco) t11Transferir();
  if (gestao.ms >= gestao.fim) gestao.ativa = 0;
  if (gestao.tecla) {
    SDL_Keycode k = gestao.tecla;
    gestao.tecla = 0;
    if (gestao.passou) repetirTecla = k;
    else if (k == SDLK_ESCAPE) t11Iniciar(!gestao.entrar);
    else gestao.fila = k;
  }
  if (repetirTecla) {
    SDL_Event tecla = { .type = SDL_KEYDOWN };
    tecla.key.keysym.sym = repetirTecla;
    perfilsel_evento(&tecla);
  }
  gestao.inicio = 0;
}

int perfilsel_gesto(const SDL_Event *e, int ativo) {
  static OkGesto gestos;
  int dono = ativo ? 0 : -1, tela = ativo ? 0 : 1;
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)
    return okgesto_filtrar_id(&gestos, e, 0, dono, tela);

  SDL_Keycode k = e->key.keysym.sym;
  int digito = digitoDaTecla(k);
  int id = 0;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) id = okgesto_id(e);
  else if (nv_tecla_voltar(e)) {
    // Escape e AC_BACK podem ser a mesma tecla normalizada em main.c.
    id = 2000 + (k == SDLK_BACKSPACE ? 1 : k == SDLK_DELETE ? 2 : 0);
  } else if (digito >= 0) id = 3000 + digito + (k >= SDLK_KP_1 ? 10 : 0);
  if (id && e->key.keysym.scancode != SDL_SCANCODE_UNKNOWN)
    id = (int)e->key.keysym.scancode;

  int retido = okgesto_filtrar_id(&gestos, e, id, dono, tela);
  // A edição física (inclusive apagar segurado) é do teclado. A posse
  // permanece armada se ele fechar antes do KEYUP.
  if (ativo && e->type == SDL_KEYDOWN && teclado_aberto() &&
      (digito >= 0 || k == SDLK_BACKSPACE || k == SDLK_DELETE)) return 0;
  return retido;
}

static void perfilsel_evento_(const SDL_Event *e) {
  if (p8Cena.automatic) return;
  SDL_Keycode k;
  int m = perfis_n();
  int total;
  // O MODAL DE GERENCIAR/ADICIONAR e dono do teclado enquanto existe (o
  // teclado.c dele incluido) — o mesmo molde de biblioteca.c e ajustes.c.
  if (t11Evento(e)) return;
  if (perfisedit_aberto()) { perfisedit_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  int estavaNoPin = pinDe >= 0;
  int anterior = chavePerfil;
  restaurarPerfil();
  // A tecla ainda era do perfil removido, inclusive se o PIN acabou de fechar.
  if ((estavaNoPin && pinDe < 0) || (anterior != chavePerfil && !fase)) return;
#ifdef NV_TOUCH_UI
  if (psToqueLivre && psToquePasso > 0.0f && m > 0) {
    foco = (int)((psToqueX + (NV_TELA_W - 2.0f * 96.0f) * 0.35f) / psToquePasso);
    selecionarSlot(foco >= nFila() ? nFila() - 1 : foco);
  }
  psToqueLivre = 0;
#endif
  // A escolha ja foi feita: tecla nenhuma muda o cartao enquanto a home do
  // perfil e preparada. O teto de tempo em app.c garante que isto acaba.
  if (preparando) return;
  if (p8Cena.entering) return;
  k = e->key.keysym.sym;
  if (e->key.repeat && (nv_tecla_voltar(e) || k == SDLK_RETURN || k == SDLK_KP_ENTER ||
      (pinDe >= 0 && digitoDaTecla(k) >= 0))) return;
  if (pinDe >= 0) { eventoPin(nv_tecla_voltar(e) ? SDLK_ESCAPE : k); return; }

  if (!m) {
    if (!cargaComSaida()) return;
    if (nv_tecla_voltar(e)) {
      // Com sessão ativa, atraso ou falha de rede exigem OK em Voltar ao login.
      if (!semConta()) cargaFocar(1, 0);
      else voltarLogin(0, 0);
    }
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) cargaFocar(k == SDLK_RIGHT, 0);
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (acaoDaCarga()) voltarLogin(0, 0);
      else perfisRetentar(0, 0);
    }
    return;
  }
  if (nv_tecla_voltar(e)) { pinInvalidar(); sair = 1; return; }
  if (p8Ativo) {
    P8Key tecla;
    if (k == SDLK_LEFT) tecla = P8_LEFT;
    else if (k == SDLK_RIGHT) tecla = P8_RIGHT;
    else if (k == SDLK_UP) tecla = P8_UP;
    else if (k == SDLK_DOWN) tecla = P8_DOWN;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SELECT) tecla = P8_OK;
    else return;
    P8Input entrada = p8MontarEntrada(ajustes_animacoes_reduzidas());
    if (tecla == P8_OK && !e->key.repeat) p8LevaCapturar();   // p8_key esconde a previa
    P8Action acao = p8_key(&p8Cena, entrada, tecla, e->key.repeat != 0);
    selecionarSlot(p8Cena.slot);
    fase = p8Cena.manage ? 1 : 0;
    if (fase) botao = 1;
    if (acao == P8_SELECT) escolher(foco);
    else if (acao == P8_EDIT) botaoAtivar(1, 0);
    return;
  }
  total = nFila();
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  int rodapeDuplo = layout_desktop_ativo();
#else
  int rodapeDuplo = 0;
#endif
  if (fase) {
    // O RODAPE: dois botoes, CIMA volta `a fileira. O de adicionar fica mudo
    // quando a conta encheu (CONTA_PERFIL_MAX): o foco pula direto ao gerenciar.
    if (k == SDLK_LEFT)       { if (rodapeDuplo && podeAdicionar() && botao > 0) botao--; }
    else if (k == SDLK_RIGHT) { if (rodapeDuplo && podeAdicionar() && botao < 1) botao++; }
    else if (k == SDLK_UP)     { fase = 0; }
    else if (k == SDLK_DOWN)   { }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) gerenciarAtivar(botao, 0);
    return;
  }
  if (k == SDLK_RIGHT) {
    if (foco < total - 1) selecionarSlot(foco + 1);
    else anim_borda_bater(&perfilBorda, NV_MOTION_SHAKE_PX);
  } else if (k == SDLK_LEFT) {
    if (foco > 0) selecionarSlot(foco - 1);
    else anim_borda_bater(&perfilBorda, -NV_MOTION_SHAKE_PX);
  }
  else if (k == SDLK_DOWN) {
    if (rodapeVisivel()) { fase = 1; if (!rodapeDuplo || !podeAdicionar()) botao = 1; }
  }
  else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (foco >= m) tileAtivar(foco, 0);
    else escolher(foco);
  }
}

static void pinAtualizarErro(float dt, int reduzida) {
  float tempo = f07_dt(dt);
  pinTremor = reduzida ? 0 : fmaxf(0, pinTremor - tempo);
  pinErroAlfa = pinErrado ? fminf(1, pinErroAlfa + tempo * 1000 / NV_MOTION_FADE_REDUCED_MS) : 0;
}

// O modal do Fluxo00 cobre o seletor. Este relógio só escurece e devolve o
// fundo dele (60 a 220 ms). A troca G-01 ⇄ G-08 do mural usa T11Pose.
static float editorVeuMs;

static float pinDeslocamento(void) {
  return pinTremor > 0 ? f07_shake_x(PS_PIN_TREMOR_S - pinTremor) : 0;
}

static void atualizarFundoSeletor(float dt, int reduzida) {
  int i;
  ambAtualizar(dt, reduzida);
  if (!p8Ativo || ajustes_ps_fundo() == PS_FUNDO_FILMES) {
    muralRecriar();
    // O pedido acontece no ciclo de atualização, nunca no draw. Assim a capa
    // compartilha o tex_cache da Home e o quadro só consulta GLuint pronto.
    for (i = 0; i < muralN; i++) {
      // Revalidar em todo update marca o item como quente no LRU e substitui o
      // GLuint se o cache o despejou. `qualquer` mantém uma versão menor durante
      // a promoção; o hit não aloca nem baixa e a promoção ocorre uma vez.
      muralTexturas[i] = tex_obter_larg_qualquer(muralCapas[i].url,
                                                 muralPedidoLargura());
      if (muralTexturas[i]) {
        if (reduzida) muralFade[i] = 1.0f;
        else if (muralFade[i] < 1.0f) {
          muralFade[i] += dt / 0.30f;
          if (muralFade[i] > 1.0f) muralFade[i] = 1.0f;
        }
      }
    }
  }
  // O visual anda apenas enquanto a tela de escolha esta viva e nao ha PIN na
  // frente. Ao sair, app.c deixa de chamar este ciclo; ao entrar de novo,
  // perfilsel_iniciar zera o relogio. Reduced motion conserva mural e pontos
  // visiveis, mas estaticos.
  if (reduzida) {
    muralTempo = 0.0f;
    muralBurstTempo = 0.0f;
    muralPressao = 0.0f;
  }
  else if (pinDe < 0) {
    muralTempo += dt;
    muralBurstTempo += dt;
  }

  muralAtualizarAlvosLuz();
  { PSCena cena;
    int modo = modoFundo();
    if ((modo == PS_FUNDO_FILMES && layout_desktop_ativo()) || modo == PS_FUNDO_LUZ || modo == PS_FUNDO_PROJETOR) {
      montarCena(&cena, reduzida);
      psestilos_atualizar(dt, &cena, modo);
    } else if (modo == PS_FUNDO_ARTE) {
      // The light behind a profile with no art and no avatar (#295).
      montarCena(&cena, reduzida);
      psestilos_atualizar(dt, &cena, PS_FUNDO_LUZ);
    } }
  { int mudou = 0;
    for (i = 0; i < 6; i++)
      if (fabsf(muralLuzAlvo[i] - muralLuzAlvoAnterior[i]) > 0.0001f) { mudou = 1; break; }
    if (mudou) {
      memcpy(muralLuzInicio, muralLuz, sizeof muralLuzInicio);
      memcpy(muralLuzAlvoAnterior, muralLuzAlvo, sizeof muralLuzAlvoAnterior);
      muralLuzTempo = 0.0f;
    }
  }
  if (reduzida) {
    memcpy(muralLuz, muralLuzAlvo, sizeof muralLuz);
    memcpy(muralLuzInicio, muralLuzAlvo, sizeof muralLuzInicio);
    memcpy(muralLuzAlvoAnterior, muralLuzAlvo, sizeof muralLuzAlvoAnterior);
    muralLuzTempo = 0.30f;
  } else {
    float t;
    muralLuzTempo += dt;
    t = anim_clamp(muralLuzTempo / 0.30f, 0.0f, 1.0f);
    for (i = 0; i < 6; i++)
      muralLuz[i] = muralLuzInicio[i] + (muralLuzAlvo[i] - muralLuzInicio[i]) * t;
  }
}

static int mesmoPerfilDeArranque(void) {
  // A atualização já verificou o PIN local neste quadro. Na composição,
  // confira o snapshot atual sem reler o arquivo a cada camada da Home.
  const ContaPerfil *p = perfis_item_ativo();
  return perfis_identidade_atual(p8EntradaIdentidade) && perfis_pin_snapshot_confirmado() &&
         p && p->indice == chavePerfil && !p->temPin && estadoSync() == SYNC_PRONTO;
}

int perfilsel_escolher_perfil(int indice) {
  int i;
  for (i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (!p || p->indice != indice) continue;
    // Editor, PIN de outro cartao ou entrada ja em curso: comecar de novo.
    if (perfisedit_aberto() || pinDe >= 0 || p8Cena.entering) perfilsel_iniciar();
    arranqueAutomatico = 0;
    trocaPedida = 1;
    fase = 0;
    selecionarSlot(i);
    // A entrada anima o cartao da cena, que ainda esta no perfil sugerido.
    if (p8Ativo && i < P8_COUNT) { p8Cena.slot = i; p8Cena.manage = false; }
    PS_INI(); escolher(i); PS_FIM();
    return 1;
  }
  return 0;
}

// drNzr. A TV usa a mesma cena com ou sem o cartão de adicionar.
// Confirmar a dispensa só no último quadro evita uma escolha pendente
// se a conta mudar ou o perfil ganhar PIN durante a animação.
static int atualizarArranque(float dt, int reduzida) {
  // A dispensa do último perfil vale nos dois modos do seletor. Sem este
  // bloco antes do ramo P8, uma conta cheia (8/8) retornava cedo e nunca
  // concluía o arranque automático já confirmado pelo sync.
  int arranquePronto = arranqueAutomatico && perfis_arranque_automatico_pronto();
  if (p8Cena.automatic) {
    if (!arranquePronto || !mesmoPerfilDeArranque()) {
      perfilsel_iniciar();
      return 1;
    }
    if (concluido) return 1;
  } else {
    if (!arranquePronto || concluido || preparando || perfisedit_aberto() ||
        estadoSync() != SYNC_PRONTO || pinDe >= 0) return 0;
    if ((p8Ativo || perfilFluxo00()) && P8_TEM(p8_tick) && P8_TEM(p8_enter) &&
        P8_TEM(p8_home) && P8_TEM(p8_veu_desenhar)) {
      // A entrada automática pertence ao perfil lembrado, não ao cartão que
      // recebeu foco enquanto o sync confirmava a lista.
      selecionarSlot(perfis_indice_sugerido());
      if (!p8Ativo) p8_init(&p8Cena, foco);
      p8Cena.slot = foco;
      p8Cena.manage = false;
      p8EntradaIdentidade = perfis_identidade_geracao();
      p8Cena.time = fminf(perfilTempo, P8_HOME_AUTO_S);
      p8LevaConfirmar(-1);   // a automatica nao leva a previa de outro cartao
      p8_enter(&p8Cena);
    }
  }
  if (p8Cena.entering) {
    P8Input entrada = { .generation = p8Geracao, .automatic = true, .blocked = true,
                        .reduced = reduzida || anim_politica_reduzida };
    p8_tick(&p8Cena, entrada, dt);
    if (p8_home(&p8Cena) < 1.0f) return 1;
  }
  perfis_arranque_automatico_manter();
  concluido = 1;
  return 1;
}

static void perfilsel_atualizar_(float dt, Uint32 agora) {
  int i, reduzida = ajustes_animacoes_reduzidas();
  float dtCru = dt;
  if (!p8Cena.automatic) restaurarPerfil();
  if (atualizarArranque(dtCru, reduzida)) return;
  if (perfis_n() || semConta() || estadoSync() == SYNC_FALHOU) {
    aguardandoLista = cargaDemorada = 0;
    if (perfis_n()) loginFocado = 0;
  } else {
    if (!aguardandoLista) {
      aguardandoLista = 1;
      cargaDesde = agora;
      loginFocado = 0;
    }
    cargaDemorada = agora - cargaDesde >= PS_CARGA_SAIDA_MS;
  }

  if (!perfis_pin_snapshot_confirmado()) paredePendente = 1;
  else if (paredePendente) {
    psparede_registrar();
    paredePendente = 0;
  }

  // O MODAL DE GERENCIAR/ADICIONAR atualiza antes de qualquer guarda abaixo:
  // a mola dele e o fio da rede tem de andar mesmo com a tela "segurando"
  // (SYNC_RODANDO, lista vazia).
  // O replay pode abrir uma folha. Atualizá-la no mesmo quadro evita
  // desenhar seu destino por um frame antes de começar a animação.
  t11Atualizar(dtCru);
  if (perfisedit_aberto()) perfisedit_atualizar(dt, agora);
  { float passo = f07_dt(dtCru) * 1000.0f, topo = reduzida ? F07_REDUZIDO_MS : NV_MOTION_SETTINGS_DEPTH_MS;
    static int editorAntes;
    int editorAgora = perfisedit_aberto();
    // Abrir e fechar têm janelas diferentes: ao inverter no meio, o relógio vai
    // para o ponto que dá a mesma opacidade na outra janela.
    if (editorAgora != editorAntes && !reduzida && editorVeuMs > 60.0f && editorVeuMs < topo)
      editorVeuMs = 60.0f + (1.0f - f07_t11_alfa(editorVeuMs, 0, editorAntes)) * (editorAgora ? 160.0f : 260.0f);
    editorAntes = editorAgora;
    if (!editorFluxo00()) editorVeuMs = 0.0f;
    else editorVeuMs = editorAgora ? fminf(topo, editorVeuMs + passo) : fmaxf(0.0f, editorVeuMs - passo); }
  pinAtualizarErro(dtCru, reduzida);

  // Medir antes do limite para detectar lentidao real. Um intervalo longo e
  // uma pausa/resume, nao pressao sustentada; ele limpa o acumulador.
  if (dtCru < 0.0f || dtCru >= 0.25f) muralPressao = 0.0f;
  else if (!reduzida && dtCru > (1.0f / 30.0f)) {
    muralPressao += dtCru;
    if (muralPressao >= 1.0f && !muralAutoCompacto) {
      muralAutoCompacto = 1;
      muralPartN = 20;
      muralBurstN = 18;
      muralParticulasIniciar();
      muralBurstIniciar();
    }
  } else {
    muralPressao -= dtCru * 2.0f;
    if (muralPressao < 0.0f) muralPressao = 0.0f;
  }
  // O mesmo dt limitado governa fade, mola, foco, PIN e efeitos. Limitar uma
  // vez na entrada evita que o ramo do teclado receba um salto ao retomar.
  if (dt < 0.0f) dt = 0.0f;
  if (dt > 0.05f) dt = 0.05f;

  anim_borda_passo(&pinBorda, dt, reduzida);
  anim_borda_passo(&pinBordaY, dt, reduzida);
  contAtualizar();

  if (p8Ativo) {
    float alvoPin = pinDe >= 0 ? 1 : 0;
    float passoPin = dt * 1000 / NV_MOTION_FADE_REDUCED_MS;
    animPin = reduzida ? animPin + anim_clamp(alvoPin - animPin, -passoPin, passoPin) :
              anim_mola(animPin, alvoPin, dt, NV_MOTION_VEIL_K);
    pinCartao = reduzida ? animPin : anim_mola2(&pinVel, pinCartao, alvoPin, dt, NV_MOTION_GLIDE_W);
    size_t nPin = strlen(pin);
    for (i = 0; i < 4; i++) pinPontos[i] = anim_mola(pinPontos[i], i < (int)nPin, dt, NV_MOTION_FOCUS_K);
    if (verificando && !perfis_sessao_atual(pinSessao)) { pinInvalidar(); pinDe = -1; }
    { int resultado = atomic_load(&resultadoPin);
      if (verificando && resultado) {
        atomic_store(&resultadoPin, 0);
        verificando = 0;
        if (resultado == 1) {
          const ContaPerfil *p = perfis_item(pinDe);
          int autorizado = p && p->indice == pinIndice && perfis_entrada_autorizada(pinDe, 1);
          pinInvalidar();
          pinDe = -1;
          if (autorizado) confirmarPerfilManual(p->indice);
        } else {
          pinInvalidar();
          pinRede = resultado == -2;
          pinErrado = !pinRede;
          pinTremor = pinErrado && !reduzida ? PS_PIN_TREMOR_S : 0.0f;
        }
      }
    }
    int modalAgora = perfisedit_aberto() || pinDe >= 0;
    if (p8ModalAbertoAntes && !modalAgora) {
      p8Cena.slot = (foco >= 0 && foco < P8_COUNT) ? foco : 0;
      p8Cena.manage = (fase != 0);
    }
    p8ModalAbertoAntes = modalAgora;
    if (modalAgora) {
      int slot = p8Cena.slot, gerenciar = p8Cena.manage;
      veuDoEditor(&slot, &gerenciar);
      p8Cena.slot = slot < P8_COUNT ? slot : p8Cena.slot;
      p8Cena.manage = gerenciar;
    }
    P8Input entrada = p8MontarEntrada(reduzida);
    p8AtualizarMidia(entrada.allowed, entrada.blocked ? 1 : 0);
    entrada = p8MontarEntrada(reduzida);
    p8_tick(&p8Cena, entrada, dtCru);
    veuDoModal(dtCru);
    // A fila cheia tambem respeita o estilo salvo. O veu padrao nao
    // precisa carregar cartazes. A arte privada segue a trava da previa.
    if (ajustes_ps_fundo() != PS_FUNDO_LISTRAS) {
      if (ajustes_ps_fundo() == PS_FUNDO_ARTE) previaAtualizar(dt, agora, reduzida);
      atualizarFundoSeletor(dt, reduzida);
    }
    perfilTempo += dt;
    animEntrada = 1.0f;
    return;
  }

  anim_borda_passo(&perfilBorda, dt, reduzida);
  previaAtualizar(dt, agora, reduzida);
  if (perfilFluxo00()) atualizarFilaTV(dt, reduzida);
  atualizarFundoSeletor(dt, reduzida);

  perfilTempo += dt;
  animEntrada = reduzida ? fminf(1, perfilTempo * 1000 / NV_MOTION_FADE_REDUCED_MS) : perfilGlide(0);
  float alvoPin = pinDe >= 0 ? 1 : 0;
  float passoPin = dt * 1000 / NV_MOTION_FADE_REDUCED_MS;
  animPin = reduzida ? animPin + anim_clamp(alvoPin - animPin, -passoPin, passoPin) :
            anim_mola(animPin, alvoPin, dt, NV_MOTION_VEIL_K);
  pinCartao = reduzida ? animPin : anim_mola2(&pinVel, pinCartao, alvoPin, dt, NV_MOTION_GLIDE_W);
  size_t nPin = strlen(pin);
  for (i = 0; i < 4; i++) pinPontos[i] = anim_mola(pinPontos[i], i < (int)nPin, dt, NV_MOTION_FOCUS_K);
  for (i = 0; i < CONTA_PERFIL_MAX; i++) {
    float alvo = (i == foco && pinDe < 0 && !fase) ? 1.0f : 0.0f;
    animFoco[i] = anim_mola(animFoco[i], alvo, dt,
                            alvo > animFoco[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    if (reduzida) animFoco[i] = alvo;
  }
  // O "+" e os dois botoes do rodape tem as mesmas molas do foco da fileira.
  { float alvo = (foco == perfis_n() && podeAdicionar() && pinDe < 0 && !fase) ? 1.0f : 0.0f;
    animTile = anim_mola(animTile, alvo, dt,
                         alvo > animTile ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    if (reduzida) animTile = alvo; }
  for (i = 0; i < 2; i++) {
    int vivo = rodapeVisivel() && (i == 1 || podeAdicionar());
    float alvo = (fase && i == botao && vivo) ? 1.0f : 0.0f;
    animBotao[i] = anim_mola(animBotao[i], alvo, dt,
                             alvo > animBotao[i] ? NV_MOLA_FOCO : NV_MOLA_DESFOCO);
    if (reduzida) animBotao[i] = alvo;
  }

  if (verificando && !perfis_sessao_atual(pinSessao)) { pinInvalidar(); pinDe = -1; }
  { int resultado = atomic_load(&resultadoPin);
  if (verificando && resultado) {
    atomic_store(&resultadoPin, 0);
    verificando = 0;
    if (resultado == 1) {
      const ContaPerfil *p = perfis_item(pinDe);
      int autorizado = p && p->indice == pinIndice && perfis_entrada_autorizada(pinDe, 1);
      // Gravar o perfil ativo e do fio de desenho, nunca do fio da rede: e ele
      // que escreve em disco e que o resto do app le todo quadro.
      pinInvalidar();
      pinDe = -1;
      if (autorizado) confirmarPerfilManual(p->indice);
    } else {
      pinInvalidar();
      pinRede = resultado == -2;
      pinErrado = !pinRede;
      pinTremor = pinErrado && !reduzida ? PS_PIN_TREMOR_S : 0.0f;
    }
  }
  }
  // NAO concluir enquanto o ciclo que BUSCA os perfis ainda esta rodando E a
  // lista ainda esta vazia.
  //
  // O defeito que isto conserta: app.c troca para esta tela logo depois de
  // chamar sync_iniciar(), que e assincrono. No primeiro quadro perfis_n() e 0
  // porque a resposta nao chegou — e "0 perfis" e indistinguivel de "conta de
  // uma pessoa so". A tela se dispensava sozinha ANTES de existir, e uma conta
  // de duas pessoas caia no perfil 1 em silencio: o app sincronizava e
  // ESCREVIA progresso no perfil errado, sem nunca perguntar.
  //
  // Com o cache em disco a lista costuma existir no primeiro quadro, e ai a
  // tela ja e util enquanto o ciclo confirma — por isso a guarda olha tambem o
  // perfis_n(), e nao so o estado do sync.
  if (!perfis_n() && (semConta() || estadoSync() == SYNC_RODANDO)) return;
  // Terminado o ciclo, "nenhum ou um destravado" e resposta de verdade: seguir
  // direto. Um erro de rede nunca equivale a "uma conta sem perfis", entao so
  // com SYNC_PRONTO. A pergunta e perfis_sem_escolha() — ou o arranque
  // automatico confirmado — e nao perfis_precisa_escolher(): esta tela tambem
  // e aberta DE PROPOSITO pelo "trocar de perfil" do menu, e ali a bandeira de
  // sessao ja esta ligada; arranqueAutomatico so vale na abertura da sessao e
  // perfis_arranque_automatico_pronto() exige que nenhuma escolha tenha sido
  // feita nela.
  // O MODAL ABERTO SEGURA A TELA: dispensa-la por cima dele fecharia a
  // pergunta com a edicao ainda no ar — e o "sem escolha" de um perfil so
  // dispensava a tela exatamente quando quem ia adicionar o segundo chegava.
  if (!perfisedit_aberto() && estadoSync() == SYNC_PRONTO && pinDe < 0 &&
      !(trocaPedida && perfis_n()) && perfis_sem_escolha()) {
    perfis_sem_escolha_manter();
    concluido = 1;
  }
}

// Entradas publicas na camada da interface (escala.h).
void perfilsel_evento(const SDL_Event *e) { PS_INI(); perfilsel_evento_(e); PS_FIM(); }
void perfilsel_atualizar(float dt, Uint32 agora) { PS_INI(); perfilsel_atualizar_(dt, agora); PS_FIM(); }

void perfilsel_preparar(int ligado, Uint32 agora) {
  preparando = ligado;
  // O véu continua vivo enquanto a Home se monta. A transição de 940 ms
  // começa quando o app já pode compor o primeiro quadro da Home.
  p8Cena.waitingHome = ligado && p8Cena.entering && !p8Cena.automatic;
  if (p8Cena.waitingHome) p8Cena.landing = 0.0f;
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  preparandoDesde = agora;
#else
  (void)agora;
#endif
}
int perfilsel_preparando(void) { return preparando; }
float perfilsel_transicao_home(void) {
  if (p8Cena.automatic && !mesmoPerfilDeArranque()) return 0.0f;
  return ((p8Ativo || p8Cena.entering) && P8_TEM(p8_home)) ? p8_home(&p8Cena) : 1.0f;
}
// Com a arte da previa subindo, os dois tempos nao se cruzam: ela assenta em
// 62% da passagem e a Home, com a mesma arte, so aparece a partir dai. Juntas,
// o assunto da arte saia duplicado.
static float p8Trecho(float ini, float fim) {
  float t = anim_clamp((p8Cena.landing / 0.94f - ini) / (fim - ini), 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}
float perfilsel_opacidade_home(void) {
  if (perfilsel_leva_arte()) return p8Trecho(0.60f, 1.0f);
  float h = anim_clamp(perfilsel_transicao_home(), 0.0f, 1.0f);
  // Na escolha manual, a fila sai antes de a Home surgir atrás dela.
  return p8Cena.automatic ? h : anim_clamp((h - 0.30f) / 0.70f, 0.0f, 1.0f);
}
int perfilsel_em_transicao_home(void) {
  return p8Cena.entering && perfilsel_transicao_home() < 1.0f;
}

int perfilsel_quer_sair(void) {
  int destino = sair;
  sair = 0;
  if (destino < 0 && !perfis_sessao_atual(saidaSessao)) return 0;
  return destino;
}
int perfilsel_pediu_repetir(void) { int v=repetir; repetir=0; return v; }
void perfilsel_continuar_ativo(void) {
  // O Voltar so chega aqui depois de perfis_pode_dispensar(): ha um perfil
  // gravado e ele nao esta protegido por PIN. E a mesma conclusao de uma
  // escolha explicita, para que a Home e o trailer nao fiquem em estado
  // intermediario depois de manter o perfil anterior.
  pinInvalidar();
  pinDe = -1;
  perfisedit_fechar();
  concluido = 1;
}

// --- DESENHO -----------------------------------------------------------------

// GIF NO AVATAR (issue #45). A foto de perfil pode ser um .gif subido pela
// conta, e ate aqui ele virava a primeira imagem parada — todo arquivo passa
// pelo decodificador de UM quadro. So o perfil em foco anima (gif.c segura
// UMA animacao por vez) e so no Tizen: no webOS gif_textura devolve 0 e fica
// a foto parada, a mesma regra das capas de colecao (#29).
static const ContaPerfil *gifDono;
static int    gifAnima = -1;
static GLuint gifTex;

static void gifReset(void) {
  gifDono = NULL;
  gifAnima = -1;
  gifTex = 0;
  gif_parar();
}

// O circulo do perfil: soquete escuro, cor da conta por cima e, quando ha,
// a foto. Tres camadas e nao uma porque a cor precisa DIMINUIR fora do foco
// sem virar um buraco preto sobre a arte de fundo — o soquete e o que garante
// que o dimming seja igual com arte e sem arte.
static GLuint texturaAvatar(GfxRect a, const ContaPerfil *p, int focado) {
  GLuint foto = p->avatarUrl[0] ? tex_obter_larg_qualquer(p->avatarUrl, a.w) : 0;
  // Static avatars also end the previous focus session (#660).
  if (focado && gifDono != p) { gifReset(); gifDono = p; }
  if (focado && gif_pode_animar() && !ajustes_animacoes_reduzidas()
      && p->avatarUrl[0] && strstr(p->avatarUrl, ".gif")) {
    // O arquivo e pedido a cada quadro em que este perfil e o foco — fora
    // dele nenhum download comeca (ver a nota de gif_pode_animar em gif.h).
    const char *arq = tex_arquivo(p->avatarUrl);
    if (gifAnima < 0 && arq) gifAnima = gif_animado(arq);
    if (arq && gifAnima > 0) {
      // A cada desenho: o relogio e de gif.c, e sem quadro vencido a chamada
      // nao sobe nada (1.4.7; o passo de 67 ms prendia o GIF a 15 fps).
      GLuint m = gif_textura(arq, (int)a.w);
      if (m) gifTex = m;
      if (gifTex) foto = gifTex;
    }
  }
  return foto;
}

static int fotoOpaca(const ContaPerfil *p) {
  return P8_TEM(tex_opaca) && p->avatarUrl[0] && tex_opaca(p->avatarUrl);
}

// Perfil sem foto: disco na cor da conta com a inicial. O mesmo na fila e na
// lista de 8, para a letra nao ficar solta ao lado dos avatares.
static void discoInicial(GfxRect r, const ContaPerfil *p, TxtEstilo estilo, float op) {
  float cr, cg, cb;
  unsigned cor = NV_C_AVATAR_VIOLET;
  if (corDe(p->corHex, &cr, &cg, &cb)) {
    corLegivel(&cr, &cg, &cb);
    cor = (unsigned)(255 * cr) << 24 | (unsigned)(255 * cg) << 16 | (unsigned)(255 * cb) << 8;
  }
  const float pos[] = {0, 1};
  unsigned cores[] = { (cor & ~255u) | (unsigned)(242 * op), (cor & ~255u) | (unsigned)(140 * op) };
  gfx_degrade(r, r.h * 0.5f, 0, 2, pos, cores);
  gfx_anel(r, 0.5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGBA(NV_C_STROKE_SOFT) * op);
  char ini[8];
  inicialDe(p->nome, ini, sizeof ini);
  perfis_ui_texto(txt_linha_bruta(estilo, ini, GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255), r, op);
}


static GLuint rostoLocal(const ContaPerfil *p, int emFoco, Uint32 agora) {
  GLuint foto = P8_TEM(avatar_store_textura) ? avatar_store_textura(p->indice) : 0;
  if (foto && emFoco && rostoFoco == p->indice && P8_TEM(avatar_studio_reacao_perfil)) {
    GLuint reacao = avatar_studio_reacao_perfil(p->indice, agora - rostoDesde);
    if (reacao) return reacao;
  }
  return foto;
}

static void tilePerfil(GfxRect r, const ContaPerfil *p, int slot, float f, int focado, float a, Uint32 agora) {
  GLuint avLocal = rostoLocal(p, focado && slot >= 0, agora);
  if (avLocal) {
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(r, avLocal, GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    if (f > 0.01f)
      gfx_anel_fora(r, 0.5f, NV_BORDER_FLOW00_EMPHASIS, NV_BORDER_FLOW00_EMPHASIS,
                    GFX_TOK_RGB(NV_C_GLASS_FG), f * a);
    return;
  }
  GLuint foto = texturaAvatar(r, p, focado);
  RevelaArte *revela = slot < 0 ? &pinRevela : &avRevela[slot];
  if (slot >= 0 && strcmp(avUrl[slot], p->avatarUrl)) {
    snprintf(avUrl[slot], sizeof avUrl[slot], "%s", p->avatarUrl);
    *revela = (RevelaArte){0};
  }
  float fotoOp;
  if (foto && revela->esperou && ajustes_animacoes_reduzidas()) {
    if (!revela->chegou) revela->chegou = agora;
    fotoOp = fminf(1.0f, (float)(agora - revela->chegou) / NV_MOTION_FADE_REDUCED_MS);
    if (fotoOp >= 1.0f) *revela = (RevelaArte){0};
  } else fotoOp = revela_arte(revela, foto != 0, agora);
  if (fotoOp < 1.0f) {
    discoInicial(r, p, slot < 0 ? F00_TXT(HERO) : TXT_PAPEL_FLOW00_INITIAL, (1 - fotoOp) * a);
  }
  if (fotoOp > 0.0f) {
    int opaca = !(perfilFluxo00() || p8Ativo) || fotoOpaca(p);
    perfis_ui_foto(r, foto, tex_aspecto(p->avatarUrl), opaca, fotoOp * a);
  }
  if (f > 0.01f)
    gfx_anel_fora(r, 0.5f, NV_BORDER_FLOW00_EMPHASIS, NV_BORDER_FLOW00_EMPHASIS,
                  GFX_TOK_RGB(NV_C_GLASS_FG), f * a);
}

#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
static void disco(GfxRect a, const ContaPerfil *p, float f, float alfa, int focado) {
  GLuint foto = texturaAvatar(a, p, focado);
  float r = 0.12f, g = 0.53f, b = 0.90f;
  float vivo = 0.55f + 0.45f * f;
  corDe(p->corHex, &r, &g, &b);
  corLegivel(&r, &g, &b);
  gfx_rect(a, 0, GFX_DISCO, 0, 0, 0, 0, r, g, b, vivo * alfa);
  if (foto) {
    gfx_tex_aspect_atual = tex_aspecto(p->avatarUrl);
    gfx_rect(a, foto, GFX_AVATAR, 0, 0, 0, 0, 1, 1, 1, vivo * alfa);
    gfx_tex_aspect_atual = 0;
  }
}

// O INDICADOR DE CARREGAMENTO sobre o avatar escolhido: o mesmo anel de doze
// pontos do player (anelCarregando), num veu escuro para ler sobre qualquer
// foto. Com animacoes reduzidas os pontos ficam parados e so o brilho pulsa —
// continua dizendo "esperando" sem movimento de giro.
static void giro(GfxRect av, Uint32 agora, float alfa, int reduzida) {
  float cx = av.x + av.w * 0.5f, cy = av.y + av.h * 0.5f;
  float raio = av.w * 0.24f, ponto = av.w * 0.05f;
  float t = (float)(agora - preparandoDesde);
  float giroAng = reduzida ? 0.0f : t * 0.006f;
  float pulso = reduzida ? 0.75f + 0.25f * sinf(t * 0.004f) : 1.0f;
  float ar, ag, ab;
  int k;
  if (ponto < 6.0f) ponto = 6.0f;
  gfx_rect(av, 0, GFX_DISCO, 0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.70f * alfa);
  ajustes_acento(&ar, &ag, &ab);
  for (k = 0; k < 12; k++) {
    float ang = k * 6.2831853f / 12.0f + giroAng;
    float br = .18f + .82f * k / 11.0f;
    GfxRect pt = { cx + cosf(ang) * raio - ponto * 0.5f,
                   cy + sinf(ang) * raio - ponto * 0.5f, ponto, ponto };
    gfx_cor(pt, .5f, ar, ag, ab, br * pulso * alfa);
  }
}

#endif

static void textoCentro(TxtEstilo estilo, const char *texto, float y, unsigned cor, float a) {
  TxtLinha t = txt_linha_corta_bruta(estilo, texto, GFX_TOK_BYTES(cor), 255,
                                    NV_TELA_W - 2 * NV_SP_TV_SAFE);
  txt_desenhar_alpha(t, (NV_TELA_W - t.w) * 0.5f, y, GFX_TOK_A(cor) * a);
}

static void desenhaPin(Uint32 agora) {
  static const char *const teclas[] = { "1","2","3", "4","5","6", "7","8","9", "","0","" };
  const ContaPerfil *p = perfis_item(pinVisivel);
#ifdef AJUSTES_TESTE
  if (!p && pinStubAtivo) p = &pinStubPerfil;
#endif
  if (!p) return;
  float a = anim_clamp(pinCartao, 0, 1);
  float cx = NV_TELA_W * 0.5f, oy = PS_CY;
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  // O seletor nativo continua desenhado atrás do PIN.
  if (layout_desktop_ativo())
    perfis_ui_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, NV_C_BG, animPin);
#endif
  if (pinDe >= 0) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);
    if (!preparando) desenharVoltarToque(a, pinCancelarToque);
  }
  char titulo[256];
  snprintf(titulo, sizeof titulo, i18n("PIN de %s"), p->nome);
  int modal = perfilFluxo00() || p8Ativo;
  if (modal) {
    GfxRect painel = {cx - 270, 165 + oy, 540, 750};
    // O mural ja usou a captura compartilhada. Uma segunda solicitacao
    // alternaria a chave entre as capas e o seletor, quadro a quadro.
    if (modoFundo() == PS_FUNDO_FILMES)
      perfis_ui_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, NV_C_BG_NEUTRAL, 0.60f * animPin);
    else perfis_ui_veu_fluxo00(animPin, 1);
    desenharMarcaTV(1 - 0.60f * animPin);
    perfis_ui_modal_fluxo00(painel, a);
    tilePerfil((GfxRect){cx - 48, 209 + oy, 96, 96}, p, -1, 0, 1, a, agora);
    const char *status = verificando ? i18n("verificando…") : pinRede ? i18n("Sem conexão. Tente novamente.") :
                         pinErrado ? i18n("PIN incorreto") : i18n("4 dígitos");
    unsigned cor = verificando ? NV_C_GLASS_FG_88 : pinRede || pinErrado ? NV_C_PRESSURE_CRIT : NV_C_GLASS_FG_55;
    float limite = painel.w - 2 * NV_SP_FLOW00_PANEL;
    TxtLinha nome = txt_linha_corta_bruta(F00_TXT(TITLE), titulo, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, limite);
    TxtLinha sub = txt_linha_corta_bruta(F00_TXT(BODY), status, GFX_TOK_BYTES(cor), 255, limite);
    txt_desenhar_alpha(nome, cx - nome.w * 0.5f, 329 + oy, a);
    // T6: o aviso de PIN incorreto entra em 120 ms também no modal.
    float opStatus = !verificando && !pinRede && pinErrado ? a * pinErroAlfa : a;
    txt_desenhar_alpha(sub, cx - sub.w * 0.5f, 371 + oy, GFX_TOK_A(cor) * opStatus);
    perfis_ui_hint(cx, 850 + oy, "Voltar", verificando ? "Cancelar verificação" :
                   pin[0] ? "Apagar dígito" : "Cancelar", 1, a);
  } else {
    tilePerfil((GfxRect){cx - 66, 176 + oy, 132, 132}, p, -1, 0, 1, a, agora);
    textoCentro(F00_TXT(DISPLAY), titulo, 338 + oy, NV_C_GLASS_FG, a);
  }
  float diam = modal ? 18.0f : PS_PONTO;
  float passoPonto = modal ? diam + NV_SP_ITEMS : PS_PONTO_PASSO;
  float px = cx - ((PS_PIN_LEN - 1) * passoPonto + diam) * 0.5f;
  px += pinDeslocamento();                    // T6: sin(50 t) * 18 * (1 - t/0,4), 400 ms
  for (int i = 0; i < PS_PIN_LEN; i++) {
    GfxRect ponto = {px + i * passoPonto, modal ? 421 : 434, diam, diam};
    if (modal && (pinErrado || pinRede)) gfx_arco(ponto, NV_BORDER_FLOW00_FIELD, 0, 1, GFX_TOK_RGB(NV_C_PRESSURE_CRIT), a);
    else {
      perfis_ui_cor(ponto, diam * 0.5f, modal ? NV_C_GLASS_FG_32 : NV_C_SURFACE_ACTIVE, a);
      perfis_ui_cor(ponto, diam * 0.5f, NV_C_GLASS_FG, pinPontos[i] * a);
    }
  }
  if (!modal && verificando) textoCentro(F00_TXT(BODY), i18n("verificando…"), 480 + oy, NV_C_GLASS_FG_88, a);
  else if (!modal && (pinErrado || pinRede)) {
    const char *msg = i18n(pinRede ? "Sem conexão. Tente novamente." : "PIN incorreto");
    TxtLinha aviso = txt_linha_corta_bruta(F00_TXT(BODY), msg, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                           NV_TELA_W - 2 * NV_SP_TV_SAFE - NV_SP_FLOW00_INSET);
    float x = cx - (aviso.w + NV_SP_FLOW00_INSET) * 0.5f;
    float op = pinRede ? a : a * pinErroAlfa;
    perfis_ui_icone((GfxRect){x, 480 + (aviso.h - NV_TXT_LABEL_SIZE) * 0.5f, NV_TXT_LABEL_SIZE, NV_TXT_LABEL_SIZE},
                    pinRede ? "aj_wifi-off" : "aj_circle-alert", pinRede ? NV_C_GLASS_FG_66 : NV_C_PRESSURE_CRIT, op);
    txt_desenhar_alpha(aviso, x + NV_SP_FLOW00_INSET, 480, op * GFX_TOK_A(NV_C_GLASS_FG_88));
  }
  float altura = modal ? 82.0f : PS_TECLA;
  float gap = modal ? NV_SP_BUTTONS : PS_TECLA_GAP;
  float passo = PS_TECLA + gap;
  for (int i = 0; i < PS_TECLA_COLS * PS_TECLA_LINS; i++) {
    if (i == PS_PIN_VAZIO) continue;
    static char focoPin;
    float f = foco_vivo(&focoPin, i, i == pinFoco && (modal || !verificando));   // no modal o foco fica, apagado com as teclas
    GfxRect r = { cx - PS_TECLA * 0.5f + (i % PS_TECLA_COLS - 1) * passo,
                  (modal ? 463 : 540) + oy + (i / PS_TECLA_COLS) * (altura + gap), PS_TECLA, altura };
    if (i == pinFoco) { r.x += pinBorda.x; r.y += pinBordaY.x; }
    float op = a * (verificando ? 0.35f : 1.0f);
    // D31: tecla focada no acento do tema com tinta de contraste.
    unsigned tinta = modal ? NV_C_P8_MANAGE_INK
                           : ajustes_tinta_foco() < 128 ? NV_C_OSK_FOCUS_INK : NV_C_ACCENT_INK;
    tinta = perfis_ui_meio(NV_C_GLASS_FG, tinta, f);
    if (modal) {
      if (f < 1.0f) perfis_ui_cor(r, NV_R_TILE, ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY, op);
      if (f > 0.004f) { fluxo00_elevar(r, NV_R_TILE, op * f); fluxo00_papel(r, NV_R_TILE, op * f); }
    } else {
      if (f < 1.0f) perfis_ui_cor(r, PS_TECLA * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_KEY, op);
      if (f > 0.004f) {
        float ar, ag, ab;
        ajustes_acento(&ar, &ag, &ab);
        gfx_cor(r, 0.5f, ar, ag, ab, op * f);
      }
    }
    if (pinDe >= 0 && !verificando && !preparando && !gfx_transformado())
      ponteiro_alvo(r.x, r.y, r.w, r.h, pinFocar, NULL, i, pinDe);
    if (i == PS_PIN_APAGAR) {
      const float lado = NV_TXT_TITLE_SIZE;
      perfis_ui_icone((GfxRect){ r.x + (r.w - lado) * 0.5f, r.y + (r.h - lado) * 0.5f, lado, lado },
                      "aj_delete", tinta, op);
    } else {
      TxtLinha t = txt_linha_bruta(modal ? F00_TXT(NUM) : F00_TXT(TITLE), teclas[i], 255, 255, 255, 255);
      perfis_ui_tom(t, r.x + (r.w - t.w) * 0.5f, r.y + (r.h - t.h) * 0.5f, tinta, t11Lerp(op, a, f));
    }
  }
}

static void estadoLista(Uint32 agora, float a) {
  int login = semConta(), erro = estadoSync() == SYNC_FALHOU;
  float oy = PS_CY;
  if (login) {
    textoCentro(F00_TXT(BODY), i18n("Os perfis moram na conta Nuvio. Entre para escolher quem está assistindo."),
                330 + oy, NV_C_GLASS_FG_66, a);
  } else if (perfilFluxo00()) {
    float cx = NV_TELA_W * 0.5f;
    if (erro) perfis_ui_icone((GfxRect){cx - 24, 603, 48, 48}, "aj_circle-alert", NV_C_PRESSURE_CRIT, a);
    else perfis_ui_spinner(cx, 627, 48, agora, ajustes_animacoes_reduzidas(), a);
    const char *status = erro ? i18n("Não foi possível carregar os perfis. OK: tentar novamente") :
                         cargaComSaida() ? i18n("Os perfis estão demorando para chegar") :
                         i18n("Carregando os perfis da sua conta…");
    textoCentro(F00_TXT(BODY_L_STRONG), status, 667, erro ? NV_C_PRESSURE_CRIT : NV_C_GLASS_FG_88, a);
    // Na falha a frase ja diz o que o OK faz. As pilulas so aparecem quando a
    // pessoa pede a outra saida (Voltar ou direita: Voltar ao login).
    if (!cargaComSaida() || (erro && !acaoDaCarga())) {
      // Sem a pilula, o ponteiro e o toque acertam a propria mensagem.
      if (erro) ponteiro_alvo(cx - 480, 580 + oy, 960, 140, cargaFocar, perfisRetentar, 0, 0);
      return;
    }
  } else {
    float passo = erro ? 240 : 276;
    for (int i = 0; i < 4; i++) {
      float cx = NV_TELA_W * 0.5f + (i - 1.5f) * passo;
      GfxRect disco = {cx - PS_AV_MAX * 0.5f, 360 + oy, PS_AV_MAX, PS_AV_MAX};
      perfis_ui_cor(disco, PS_AV_MAX * 0.5f, erro ? NV_C_GLASS_INFO : NV_C_GLASS_CHIP, a);
      if (!erro) perfis_ui_cor((GfxRect){cx - 48, 564 + oy, 96, 18}, 9, NV_C_GLASS_CHIP, a);
    }
    if (!cargaComSaida()) {
      perfis_ui_spinner(NV_TELA_W * 0.5f, 722 + oy, 48, agora, ajustes_animacoes_reduzidas(), a);
      return;
    }
    textoCentro(F00_TXT(TITLE), i18n(erro ? "Não foi possível carregar os perfis" :
                "Os perfis estão demorando para chegar"), (erro ? 620 : 700) + oy, NV_C_GLASS_FG, a);
    if (erro) textoCentro(F00_TXT(BODY), i18n("Confira a conexão da TV."), 675 + oy, NV_C_GLASS_FG_66, a);
  }
  const char *nomes[] = {i18n("Tentar novamente"), i18n(login ? "Entrar" : "Voltar ao login")};
  const char *icones[] = {"aj_refresh-cw", login ? "aj_log-in" : "aj_log-out"};
  float w[] = {modal21_botao_largura(nomes[0], icones[0]), modal21_botao_largura(nomes[1], icones[1])};
  float x = (NV_TELA_W - w[1] - (login ? 0 : w[0] + NV_SP_BUTTONS)) * 0.5f;
  for (int i = login; i < 2; i++) {
    GfxRect r = {x, (login ? 386 : erro ? 732 : 764) + oy, w[i], PS_ILHA_H};
    static char focoCarga;
    int focado = acaoDaCarga() == i;
    float f = p8EhTv() ? foco_vivo(&focoCarga, i, focado) : focado;
    unsigned chip = ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
    if (p8EhTv()) {
      if (f < 1.0f) perfis_ui_cor(r, r.h * 0.5f, chip, a);
      perfis_ui_acao(r, nomes[i], icones[i], f, a);
    } else {
      modal21_botao_repouso(chip, 0);
      modal21_botao(r, nomes[i], icones[i], focado, MODAL21_BTN_NORMAL, a);
    }
    ponteiro_alvo(r.x, r.y, r.w, r.h, cargaFocar, i ? voltarLogin : perfisRetentar, i, 0);
    x += r.w + NV_SP_BUTTONS;
  }
}

#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
#include "perfilsel_desktop.inc"
#endif

static size_t p8Utf8Passo(const char *s, uint32_t *cpOut) {
  const unsigned char *u = (const unsigned char *)s;
  uint32_t cp = 0;
  size_t n = 1;
  if (!u[0]) { if (cpOut) *cpOut = 0; return 0; }
  if (u[0] < 0x80u) { cp = u[0]; n = 1; }
  else if ((u[0] & 0xE0u) == 0xC0u && (u[1] & 0xC0u) == 0x80u) {
    cp = ((uint32_t)(u[0] & 0x1Fu) << 6) | (uint32_t)(u[1] & 0x3Fu);
    n = 2;
  } else if ((u[0] & 0xF0u) == 0xE0u && (u[1] & 0xC0u) == 0x80u && (u[2] & 0xC0u) == 0x80u) {
    cp = ((uint32_t)(u[0] & 0x0Fu) << 12) | ((uint32_t)(u[1] & 0x3Fu) << 6) | (uint32_t)(u[2] & 0x3Fu);
    n = 3;
  } else if ((u[0] & 0xF8u) == 0xF0u && (u[1] & 0xC0u) == 0x80u &&
             (u[2] & 0xC0u) == 0x80u && (u[3] & 0xC0u) == 0x80u) {
    cp = ((uint32_t)(u[0] & 0x07u) << 18) | ((uint32_t)(u[1] & 0x3Fu) << 12) |
         ((uint32_t)(u[2] & 0x3Fu) << 6) | (uint32_t)(u[3] & 0x3Fu);
    n = 4;
  } else {
    cp = u[0];
    n = 1;
  }
  if (cpOut) *cpOut = cp;
  return n;
}

static int p8EhExtensaoGrafema(uint32_t cp) {
  return (cp >= 0x0300u && cp <= 0x036Fu) ||
         (cp >= 0x1AB0u && cp <= 0x1AFFu) ||
         (cp >= 0x1DC0u && cp <= 0x1DFFu) ||
         (cp >= 0x20D0u && cp <= 0x20FFu) ||
         (cp >= 0xFE20u && cp <= 0xFE2Fu) ||
         cp == 0xFE0Eu || cp == 0xFE0Fu || cp == 0x200Du ||
         (cp >= 0x1F3FBu && cp <= 0x1F3FFu);
}

static void p8TruncarGrafemas(TxtEstilo estilo, const char *src, float maxW,
                              char *dst, size_t tam) {
  size_t bordas[128];
  int nBordas = 0;
  size_t pos = 0;
  if (!dst || tam == 0) return;
  dst[0] = 0;
  if (!src || !src[0]) return;
  if ((float)txt_largura(estilo, src) <= maxW) {
    snprintf(dst, tam, "%s", src);
    return;
  }
  while (src[pos] && nBordas < 127) {
    uint32_t cp = 0;
    size_t step = p8Utf8Passo(src + pos, &cp);
    if (step == 0) break;
    pos += step;
    while (src[pos]) {
      uint32_t nxt = 0;
      size_t nstep = p8Utf8Passo(src + pos, &nxt);
      if (nstep == 0) break;
      if (nxt == 0x200Du) {
        pos += nstep;
        if (src[pos]) pos += p8Utf8Passo(src + pos, &nxt);
        continue;
      }
      if (p8EhExtensaoGrafema(nxt)) { pos += nstep; continue; }
      break;
    }
    bordas[nBordas++] = pos;
  }
  for (int i = nBordas - 1; i >= 0; i--) {
    size_t n = bordas[i];
    if (n + 4u > tam) continue;
    memcpy(dst, src, n);
    dst[n] = '\xe2'; dst[n + 1] = '\x80'; dst[n + 2] = '\xa6'; dst[n + 3] = 0;
    if ((float)txt_largura(estilo, dst) <= maxW) return;
  }
  snprintf(dst, tam, "\xe2\x80\xa6");
}

// A PREVIA VAI JUNTO PARA A HOME. No OK o motor apaga preview/cinema; a copia
// abaixo mantem na tela o que ja estava nela: a arte sobe ate a tela cheia e a
// Home surge por cima. So copia o que estava visivel (perfil com PIN nao tem
// previa), e nao depende de geracao ou sessao, que mudam durante a espera.
static struct { int ativa; float a; P8Midia md; PSCont k; } p8Leva;
static void p8LevaCapturar(void) {
  int pv = p8Cena.preview;
  memset(&p8Leva, 0, sizeof p8Leva);
  if (pv < 0 || pv >= perfis_n() || pv >= CONTA_PERFIL_MAX || p8Cena.manage || p8Cena.automatic ||
      p8Cena.cinema <= 0.05f) return;
  const ContaPerfil *pp = perfis_item(pv);
  const P8Midia *md = &p8Midia[pv];
  if (!pp || pp->temPin || perfis_acesso_protegido(pp) || !contCard[pv].tem || !md->pronto ||
      md->geracao != p8Geracao || md->perfilIndice != pp->indice ||
      strcmp(md->contentId, contCard[pv].c.contentId) != 0) return;
  p8Leva.ativa = 1;
  p8Leva.a = anim_clamp(p8Cena.cinema, 0.0f, 1.0f);
  p8Leva.md = *md;
  p8Leva.k = contCard[pv];
}
// Na confirmacao: so segue se a copia e do perfil que entrou, ainda sem PIN.
// -1 (entrada automatica) descarta. O OK do 8/8 ja escondeu a previa e a copia
// foi feita antes da tecla; nos outros caminhos ela ainda esta visivel aqui.
static void p8LevaConfirmar(int indice) {
  int i, serve = 0;
  if (p8Cena.preview >= 0) p8LevaCapturar();
  if (!p8Leva.ativa) return;
  for (i = 0; i < perfis_n(); i++) {
    const ContaPerfil *pp = perfis_item(i);
    if (pp && pp->indice == indice) serve = !pp->temPin && !perfis_acesso_protegido(pp);
  }
  if (!serve || indice < 0 || p8Leva.md.perfilIndice != indice) p8Leva.ativa = 0;
}
int perfilsel_leva_arte(void) { return p8Leva.ativa && p8Cena.entering; }

static void p8CinemaPintar(const P8Midia *md, const PSCont *k, float cinA, float h);
static void p8LevaDesenhar(void) {
  if (!perfilsel_leva_arte()) return;
  // Pedida a cada quadro: a espera da Home pode durar segundos e o cache
  // despejaria uma textura que ninguem pede.
  p8Leva.md.texBackdrop = P8_TEM(tex_obter_hero) ? tex_obter_hero(p8Leva.md.backdropUrl) : 0;
  if (!p8Leva.md.texBackdrop) return;
  if (p8Leva.md.logoUrl[0])
    p8Leva.md.texLogo = P8_TEM(tex_obter_logo_larg_qualquer)
      ? tex_obter_logo_larg_qualquer(p8Leva.md.logoUrl, 490.0f) : 0;
  p8CinemaPintar(&p8Leva.md, &p8Leva.k, p8Leva.a, p8Trecho(0.0f, 0.62f));
}

// SO O DESENHO do selo. Na entrada a sessao e revalidada e, sem o snapshot dos
// PINs, todo perfil conta como protegido (e o acesso segue assim): o selo piscava
// em quem nao tem PIN. Ate a resposta chegar vale o ultimo estado conhecido.
static int seloPin(const ContaPerfil *p, int i) {
  if (p8Cena.entering && !perfis_pin_snapshot_confirmado()) return perfis_acao(i) == PERFIL_ACAO_PIN;
  return perfis_acesso_protegido(p);
}

static void p8DesenharCinema(float a) {
  int pv = p8Cena.preview;
  int m = perfis_n();
  if (pv < 0 || pv >= m || pv >= CONTA_PERFIL_MAX) return;
  if (preparando || p8Cena.cinema <= 0.002f || p8Cena.entering || p8Cena.manage ||
      pinDe >= 0 || perfisedit_aberto()) return;
  const ContaPerfil *pp = perfis_item(pv);
  const PSCont *k = &contCard[pv];
  const P8Midia *md = &p8Midia[pv];
  if (!pp || pp->temPin || perfis_acesso_protegido(pp) ||
      perfis_acao(pv) != PERFIL_ACAO_ENTRAR || !k->tem) return;
  if (!md->pronto || md->geracao != p8Geracao || md->perfilIndice != pp->indice ||
      strcmp(md->contentId, k->c.contentId) != 0) return;

  p8CinemaPintar(md, k, anim_clamp(p8Cena.cinema * a, 0.0f, 1.0f), 0.0f);
}

// h = 0 no seletor; ate 1 na entrada da Home (a arte sobe e o ceu dela fecha).
static void p8CinemaPintar(const P8Midia *md, const PSCont *k, float cinA, float h) {
  if (cinA <= 0.002f) return;

  // Ponte suave a partir de Y=630. Como em martian-fade, a arte passa
  // de transparente a opaca nos primeiros 62% e deixa o veu vivo por baixo.
  float asp = P8_TEM(tex_aspecto) ? tex_aspecto(md->backdropUrl) : (16.0f / 9.0f);
  if (asp <= 0.01f) asp = 16.0f / 9.0f;
  // Altura da arte na largura da tela e o topo dela atras do painel. Fora de
  // ~16:9 ela nao fecha a tela subindo: ai so a Home surge por cima.
  float altura = 1920.0f / asp, topo = 630.0f - 0.59f * (altura - 450.0f);
  float sobe = asp > 1.6f && asp < 1.9f ? topo * h : 0.0f;
  GfxRect painel = { 0.0f, 630.0f - sobe, 1920.0f, 450.0f + sobe };
  float ancora = sobe > 0.0f ? fminf(1.0f, 0.59f * (altura - 450.0f) / fmaxf(altura - painel.h, 1.0f)) : 0.59f;
  // A arte vira a tela cheia da Home: ela fica em px reais; so o texto encolhe.
  ESCALA_REAL_INI();
  gfx_tex_aspect_atual = asp;
  const float veu[3] = { GFX_TOK_A(NV_C_P8_CINEMA_SCRIM_L), GFX_TOK_A(NV_C_P8_CINEMA_SCRIM_R),
                         GFX_TOK_A(NV_C_P8_CINEMA_SCRIM_B) };
  unsigned char hz[HORIZ_N];
  int temHz = P8_TEM(tex_horizonte) && tex_horizonte(md->backdropUrl, hz);
  if (sobe > 0.0f) {
    gfx_rect((GfxRect){ 0.0f, topo - sobe, 1920.0f, 1080.0f }, md->texBackdrop, GFX_VITRINE,
             0.0f, 0.5f, -fmaxf(0.001f, 0.7f * (1.0f - h)), 0.0f, veu[0], veu[1], veu[2], cinA * anim_clamp(h / 0.6f, 0.0f, 1.0f));
    // As alturas sao fracao do painel, que cresceu.
    for (int i = 0; temHz && i < HORIZ_N; i++)
      hz[i] = (unsigned char)((float)hz[i] * 450.0f / painel.h + 0.5f);
  }
  // Com ceu, a paisagem e recortada no horizonte e o veu continua atras dela.
  // Sem horizonte claro (rosto, interior), um degrade longo.
  if (!temHz || !P8_TEM(gfx_cinema_horizonte) ||
      !gfx_cinema_horizonte(painel, md->texBackdrop, ancora, hz, HORIZ_N, veu, cinA))
    gfx_rect(painel, md->texBackdrop, GFX_VITRINE, 0.0f, ancora, -0.62f * 450.0f / painel.h, 0.0f,
             veu[0], veu[1], veu[2], cinA);
  gfx_tex_aspect_atual = 0.0f;
  ESCALA_REAL_FIM();
  // O texto fica no mesmo canto: esquerda em 128 e base da linha em 992.
  const float ex = ANC(128.0f);
  sobe = ANC(sobe) - PS_ANDA(992.0f);

  // Nome, tempo e linha sobem com a arte e saem antes do texto da Home.
  cinA *= 1.0f - anim_clamp(h / 0.45f, 0.0f, 1.0f);
  if (cinA <= 0.002f) return;

  // Kicker em X=128, Y=805
  txt_tracking(fluxo00_txt(17, 700), i18n("CONTINUAR ASSISTINDO"),
               GFX_TOK_BYTES(NV_C_P8_CINEMA_KICKER),
               ex, 805.0f - sobe, cinA * GFX_TOK_A(NV_C_P8_CINEMA_KICKER), 2.1f);

  // Logotipo em X=128, Y=844 (490x82 contain) ou fallback titulo 40/700
  GLuint texLg = md->texLogo;
  if (texLg) {
    float lasp = (P8_TEM(tex_aspecto) && md->logoUrl[0]) ? tex_aspecto(md->logoUrl) : 3.0f;
    if (lasp <= 0.01f) lasp = 3.0f;
    float lw = 490.0f, lh = 82.0f;
    if (lw / lh > lasp) lw = lh * lasp;
    else lh = lw / lasp;
    GfxRect lr = { ex, 844.0f - sobe + (82.0f - lh) * 0.5f, lw, lh };
    int escura = (P8_TEM(tex_marca_escura) && P8_TEM(tex_logo_tom_unico) && md->logoUrl[0])
      ? (tex_marca_escura(md->logoUrl) && tex_logo_tom_unico(md->logoUrl) == 1) : 0;
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect(lr, texLg, escura ? GFX_MARCA : GFX_ARTE, 0.0f, 0.0f, 0.0f, 0.0f,
             GFX_TOK_RGB(NV_C_TEXT_PRIMARY), cinA);
  } else {
    TxtLinha tit = txt_linha_corta_bruta(F00_TXT(DISPLAY), k->c.titulo,
                                         GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255, 490.0f);
    txt_desenhar_alpha(tit, ex, 844.0f - sobe + (82.0f - (float)tit.h) * 0.5f,
                       cinA * GFX_TOK_A(NV_C_TEXT_PRIMARY));
  }

  // Metadados em Y=946 + % alinhado a direita em X=618
  char metaTxt[256];
  char tempoTxt[32];
  int mi = k->c.restanteMin < 1 ? 1 : k->c.restanteMin;
  if (mi >= 60) snprintf(tempoTxt, sizeof tempoTxt, i18n("%d h %02d"), mi / 60, mi % 60);
  else snprintf(tempoTxt, sizeof tempoTxt, i18n("%d min"), mi);
  if (k->c.serie && k->c.t > 0 && k->c.e > 0)
    snprintf(metaTxt, sizeof metaTxt, i18n("T%d \xc2\xb7 E%d \xc2\xb7 %s"), k->c.t, k->c.e, tempoTxt);
  else
    snprintf(metaTxt, sizeof metaTxt, i18n("Filme \xc2\xb7 %s"), tempoTxt);

  float pctW = 0.0f;
  int temDur = isfinite(k->c.durSeg) && k->c.durSeg > 0.0;
  double frac = 0.0;
  if (temDur) {
    frac = k->c.posSeg / k->c.durSeg;
    if (!isfinite(frac) || frac < 0.0) frac = 0.0;
    if (frac > 1.0) frac = 1.0;
    char pctTxt[16];
    snprintf(pctTxt, sizeof pctTxt, "%d%%", (int)(frac * 100.0 + 0.5));
    TxtLinha pctL = txt_linha_bruta(txt_papel_vod(20, 600), pctTxt,
                                    GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);
    pctW = (float)pctL.w + 16.0f;
    txt_desenhar_alpha(pctL, ex + 490.0f - (float)pctL.w, 946.0f - sobe, cinA);
  }
  {
    float maxMeta = 490.0f - pctW;
    if (maxMeta < 80.0f) maxMeta = 80.0f;
    TxtLinha metaL = txt_linha_corta_bruta(txt_papel_vod(20, 500), metaTxt,
                                           GFX_TOK_BYTES(NV_C_GLASS_FG), 255, maxMeta);
    txt_desenhar_alpha(metaL, ex, 946.0f - sobe, cinA * GFX_TOK_A(NV_C_GLASS_FG_88));
  }

  // Trilho Y=986 (490x6) somente quando durSeg > 0
  if (temDur) {
    GfxRect trilho = { ex, 986.0f - sobe, 490.0f, 6.0f };
    gfx_cor(trilho, 0.5f, GFX_TOK_RGB(NV_C_FLOW00_PROGRESS_TRACK),
            (64.0f / 255.0f) * cinA);
    float fillW = 490.0f * (float)frac;
    if (fillW > 0.5f) {
      GfxRect barra = { ex, 986.0f - sobe, fillW, 6.0f };
      gfx_cor(barra, 0.5f, GFX_TOK_RGB(NV_C_P8_CINEMA_FILL),
              GFX_TOK_A(NV_C_P8_CINEMA_FILL) * cinA);
    }
  }
}

static void desenharMarcaTV(float a) {
  // 2. Logo Nuvio via p8_logo (desenhado 1 vez)
  if (P8_TEM(p8_logo)) {
    float logoOp = 0.0f;
    P8Rect lr = p8_logo(&p8Cena, &logoOp);
    // Px reais, como no login: do tamanho do boot no meio, do da interface no canto.
    float k = 1.0f - (1.0f - psFator()) * anim_clamp(2.0f - lr.w / 64.0f, 0.0f, 1.0f);
    lr.w *= k; lr.h *= k;
    float opLogo = logoOp * a;
    if (opLogo > 0.004f) {
      ESCALA_REAL_INI();
      GfxRect gr = { lr.x, lr.y, lr.w, lr.h };
      // O brilho acompanha a abertura e desaparece com a entrada do título.
      float brilho = P8_TEM(p8_intro) ? 1.0f - p8_intro(&p8Cena, 0) : 0.0f;
      if (brilho > 0.0f && !gfx_efeitos_minimos()) {
        float pad = lr.w * 0.42f;
        GfxRect glow = { lr.x - pad, lr.y - pad, lr.w + 2.0f * pad, lr.h + 2.0f * pad };
        gfx_rect(glow, 0, GFX_SOMBRA, 1.0f, pad, 0.0f, 0.5f,
                 GFX_TOK_RGB(NV_C_P8_LOGO_GLOW),
                 GFX_TOK_A(NV_C_P8_LOGO_GLOW) * opLogo * brilho);
      }
      login_logo_desenhar_em(gr, opLogo);
      ESCALA_REAL_FIM();
    }
  }
}

// Texto de uma linha centrado numa caixa da prancha (x central, topo, altura).
static void linhaTracking(TxtEstilo estilo, const char *s, unsigned cor, float cy, float tracking, float a) {
  float w = txt_tracking(estilo, s, GFX_TOK_BYTES(cor), -1.0f, 0, 1.0f, tracking);
  int corpo;
  txt_estilo_medidas(estilo, &corpo, NULL);
  txt_tracking(estilo, s, GFX_TOK_BYTES(cor), (NV_TELA_W - w) * 0.5f, cy - corpo * 0.605f,
               a * GFX_TOK_A(cor), tracking);
}

static void cabecalhoPerfisTV(float a) {
  // 1. Painel Cinema (atras da fila/logo/cabecalho/gerenciar)
  p8DesenharCinema(a);

  // Com o PIN ou o editor na frente, a marca vai nitida por cima do desfoque.
  if (pinDe < 0 && !(pinVisivel >= 0 && pinCartao > 0.004f) && !perfisedit_aberto() && editorVeuMs <= 0.5f)
    desenharMarcaTV(a);

  // 3. Cabecalho (p8_intro 0). A fila traz o titulo maior no alto; sem perfis
  // (carregando e falha) o mesmo texto desce para o meio, no corpo de titulo.
  if (!P8_TEM(p8_intro)) return;
  float intro0 = p8Ativo ? p8_intro(&p8Cena, 0) : perfilGlide(0);
  float hOp = p8Ativo ? intro0 * a : a;
  if (hOp <= 0.004f) return;
  int fila = perfis_n() > 0;
  float y = (fila ? ANC(98.0f) : 387.0f + PS_CY) + 22.0f * (1.0f - intro0);
  linhaTracking(fila ? fluxo00_txt(17, 700) : F00_TXT(LABEL_S), i18n("BEM-VINDO DE VOLTA"),
                NV_C_GLASS_FG_55, y + 10.5f, fila ? 3.4f : (float)NV_TRACKING_FLOW00_KICKER, hOp);
  linhaTracking(fila ? fluxo00_txt(66, 600) : F00_TXT(HERO), i18n("Quem está assistindo?"),
                NV_C_GLASS_FG, y + (fila ? 74.0f : 65.5f), fila ? -2.4f : (float)NV_TRACKING_FLOW00_HERO, hOp);
  unsigned cor = fila ? NV_C_P8_SUBTITLE : NV_C_GLASS_FG_66;
  const float larg = 1120.0f;
  txt_bloco_centro_bruto(fila ? fluxo00_txt(23, 500) : F00_TXT(BODY_L),
                         i18n("Cada perfil tem sua própria lista e seu próprio progresso."),
                         GFX_TOK_BYTES(cor), (NV_TELA_W - larg) * 0.5f, y + (fila ? 127.0f : 109.0f),
                         larg, 28.0f, hOp * GFX_TOK_A(cor), 2);
}

static void haloPerfilTV(GfxRect ar, const ContaPerfil *p, int i, float f, float opBase) {
  static const unsigned haloPal[P8_COUNT] = {
    NV_C_P8_HALO_WARM, NV_C_P8_HALO_CYAN, NV_C_P8_HALO_VIOLET, NV_C_P8_HALO_CYAN,
    NV_C_P8_HALO_WARM, NV_C_P8_HALO_VIOLET, NV_C_P8_HALO_CYAN, NV_C_P8_HALO_WARM
  };
  // Halo radial atras da imagem (inset -38% -46%, alfa max 0.25*f*intro)
  if (f > 0.01f && !gfx_efeitos_minimos()) {
    float hr, hg, hb;
    if (corDe(p->corHex, &hr, &hg, &hb)) corLegivel(&hr, &hg, &hb);
    else {
      unsigned tok = haloPal[i & 7];
      hr = GFX_TOK_R(tok); hg = GFX_TOK_G(tok); hb = GFX_TOK_B(tok);
    }
    GfxRect halo = {
      ar.x - ar.w * 0.46f,
      ar.y - ar.h * 0.38f,
      ar.w * (1.0f + 2.0f * 0.46f),
      ar.h * (1.0f + 2.0f * 0.38f)
    };
    gfx_rect(halo, 0, GFX_SOMBRA, 1.0f, 0.0f, 0.0f, 0.5f,
             hr, hg, hb, 0.25f * f * opBase);
  }
}

static void rodapePerfisTV(Uint32 agora, float a) {
  // Na espera o rodapé continua no lugar, em repouso e sem alvo.
  if (preparando) {
    float cx = NV_TELA_W * 0.5f;
    perfis_ui_spinner(cx, 748 + PS_CY, 48, agora, ajustes_animacoes_reduzidas(), a);
    textoCentro(F00_TXT(BODY_L_STRONG), i18n("Preparando o perfil…"), 786 + PS_CY, NV_C_GLASS_FG_88, a);
  }
  // 5. Botao Gerenciar perfis (p8_manage + p8_intro 9)
  if (perfis_n() > 0 && P8_TEM(p8_manage)) {
    float introM = p8Ativo ? (P8_TEM(p8_intro) ? p8_intro(&p8Cena, 9) : 1.0f)
                           : perfilGlide(nFila() + 1);
    float mOp = introM * a;
    if (mOp > 0.004f) {
      P8Rect mr = p8Gerenciar();
      GfxRect r = { mr.x, mr.y, mr.w, mr.h };
      if (!p8Ativo) r.y += (1.0f - introM) * NV_MOTION_ENTER_DY;
      float mf = p8Cena.weight[P8_MANAGE];
      // O papel do botão apaga com o véu do modal, em vez de sumir no quadro do OK.
      if (perfisedit_aberto() || editorVeuMs > 0.5f)
        mf *= editorFluxo00() ? f07_t11_alfa(editorVeuMs, ajustes_animacoes_reduzidas(), perfisedit_aberto()) : 0.0f;
      if (mf > 0.996f) mf = 1.0f;
      if (mf > 0.01f) fluxo00_luz(r, mf * mOp);
      if (mf < 1.0f) {
        fluxo00_sombra(r, r.h * 0.5f, 8, 18, NV_C_FLOW00_SHADOW, 0x22 / 92.0f * mOp * (1.0f - mf));
        gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_P8_MANAGE_BG), GFX_TOK_A(NV_C_P8_MANAGE_BG) * mOp);
      }
      if (mf > 0.004f) fluxo00_papel(r, r.h * 0.5f, mf * mOp);
      unsigned tinta = perfis_ui_meio(NV_C_P8_MANAGE_FG, NV_C_P8_MANAGE_INK, mf);
      const float ic = 22.0f, gap = NV_SP_BUTTONS;
      TxtLinha rot = txt_linha_corta_bruta(F00_TXT(LABEL), i18n("Gerenciar perfis"),
                                           255, 255, 255, 255, r.w - ic - gap - 32.0f);
      float totW = ic + gap + (float)rot.w;
      float rx = r.x + (r.w - totW) * 0.5f;
      perfis_ui_icone((GfxRect){ rx, r.y + (r.h - ic) * 0.5f, ic, ic }, "aj_pencil", tinta, mOp);
      perfis_ui_tom(rot, rx + ic + gap, r.y + (r.h - (float)rot.h) * 0.5f, tinta, mOp);
      if (!preparando && pinDe < 0 && !perfisedit_aberto() && !p8Cena.entering && !gfx_transformado()) {
        ponteiro_alvo(r.x, r.y, r.w, r.h, botaoFocar, gerenciarAtivar, 1, 0);
      }
    }
  }
}

static void desenharP8(Uint32 agora, float a) {
  int m = perfis_n();
  if (a <= 0.002f) return;

  cabecalhoPerfisTV(a);
  const float base = 553.0f + PS_CY, nomeY = 584.0f + PS_CY;

  // 4. 8 Avatares (p8_avatar + p8_intro 1..8) — sem disco circular e sem aro
  for (int i = 0; i < P8_COUNT && i < m; i++) {
    const ContaPerfil *p = perfis_item(i);
    if (!p) continue;
    float intro = P8_TEM(p8_intro) ? p8_intro(&p8Cena, 1 + i) : 1.0f;
    float opBase = intro * a;
    if (opBase <= 0.004f) continue;
    P8Rect ar = p8Rosto(i);
    float f = p8Cena.weight[i];
    float avOp = (0.76f + 0.24f * f) * opBase;

    haloPerfilTV((GfxRect){ ar.x, ar.y, ar.w, ar.h }, p, i, f, opBase);

    // Hierarquia: (1) avatar_store_textura -> (2) avatarUrl -> (3) iniciais
    GfxRect caixa = { ar.x, ar.y, ar.w, ar.h };
    GLuint texLocal = rostoLocal(p, i == p8Cena.slot && !p8Cena.manage, agora);
    GLuint texUrl = texLocal ? 0 : texturaAvatar(caixa, p, i == p8Cena.slot && !p8Cena.manage);
    GLuint avTex = texLocal ? texLocal : texUrl;
    if (avTex) {
      float asp = texLocal ? 1.0f
        : ((P8_TEM(tex_aspecto) && p->avatarUrl[0]) ? tex_aspecto(p->avatarUrl) : 1.0f);
      if (asp <= 0.01f) asp = 1.0f;
      float dw = ar.w, dh = ar.h;
      if (asp > 1.0f) dh = dw / asp;
      else if (asp < 1.0f) dw = dh * asp;
      GfxRect dst = { ar.x + (ar.w - dw) * 0.5f, base - dh, dw, dh };
      if (!texLocal && fotoOpaca(p)) perfis_ui_foto(caixa, avTex, asp, 1, avOp);
      else perfis_ui_foto(dst, avTex, asp, 0, avOp);
    } else {
      discoInicial(caixa, p, TXT_PAPEL_FLOW00_INITIAL, avOp);
    }

    // Nome em Y=584, centrado em 202 + 216*i (w=192): selo PIN medido primeiro
    float cxCol = 202.0f + 216.0f * (float)i + PS_CX;
    unsigned corNome = perfis_ui_meio(NV_C_P8_NAME_REST, NV_C_TEXT_PRIMARY, f);
    float pinW = seloPin(p, i) ? perfis_ui_largura_pin(0) + NV_SP_ITEMS : 0.0f;
    TxtLinha nomes[2];
    for (int k = 0; k < 2; k++) {
      char nomeBuf[128];
      TxtEstilo estNome = fluxo00_txt(26, k ? 600 : 500);
      p8TruncarGrafemas(estNome, p->nome, fmaxf(24.0f, 192.0f - pinW), nomeBuf, sizeof nomeBuf);
      nomes[k] = txt_linha_bruta(estNome, nomeBuf, 255, 255, 255, 255);
    }
    TxtLinha nomeL = nomes[0];
    float nomeW = t11Lerp((float)nomes[0].w, (float)nomes[1].w, f);
    float nx = cxCol - (nomeW + pinW) * 0.5f;
    perfis_ui_peso(nomes[0], nx, nomes[1], nx, nomeY, corNome, f, opBase);
    if (pinW > 0) perfis_ui_selo_pin(nx + nomeW + NV_SP_ITEMS, nomeY + nomeL.h * 0.5f, 1, 0, opBase);

    if (!preparando && pinDe < 0 && !perfisedit_aberto() && !p8Cena.entering && !gfx_transformado()) {
      ponteiro_alvo(ar.x, ar.y, ar.w, (nomeY + (float)nomeL.h) - ar.y,
                    perfilFocar, perfilAtivar, i, p->indice);
    }
  }

  rodapePerfisTV(agora, a);
}

static void desenharSeletor(Uint32 agora, float a, float subida) {
  int m = perfis_n(), total = nFila();
  float cx = NV_TELA_W * 0.5f;
  int fluxo00 = perfilFluxo00() && (m > 0 || !semConta());
  if (preparando && !p8Ativo && (!fluxo00 || !m)) {
    const ContaPerfil *p = perfis_item(foco);
    if (p) tilePerfil((GfxRect){cx - 108, 300 + PS_CY, 216, 216}, p, foco, 0, 1, a, agora);
    textoCentro(F00_TXT(TITLE), i18n("Preparando o perfil…"), 544 + PS_CY, NV_C_GLASS_FG, a);
    int ativo = ajustes_animacoes_reduzidas() ? 0 : (agora / 320) % 3;
    for (int i = 0; i < 3; i++) {
      GfxRect ponto = {cx - 5 + (i - 1) * NV_SP_FLOW00_COMPACT, 606 + PS_CY, 10, 10};
      perfis_ui_cor(ponto, 5, NV_C_GLASS_FG, a * (ativo == i ? 1 : 0.35f));
    }
    return;
  }
  if (p8Ativo && m == CONTA_PERFIL_MAX) {
    desenharP8(agora, a);
    return;
  }
  T11Pose pose = t11Pose();
  int tv = p8EhTv();
  int transicao = gestao.ativa && m > 0;
  int editor = transicao && perfisedit_aberto();
  if (!transicao || pose.tituloSeletor > 0) {
    float opTitulo = transicao ? pose.tituloSeletor : a;
    if (fluxo00) cabecalhoPerfisTV(opTitulo);
    else textoCentro(F00_TXT(DISPLAY), i18n(!m && semConta() ? "Nenhuma conta conectada" : "Quem está assistindo?"),
                     PS_TITULO_Y + subida, NV_C_GLASS_FG, opTitulo);
  }
  if (!m) { estadoLista(agora, a); return; }
  float d = diametro(total), gap = vaoDe(total, d);
  float y = filaY();
  float rodapeY = 856.0f + PS_CY + subida;
  float largura = total * d + (total - 1) * gap;
  float x = (NV_TELA_W - largura) * 0.5f;
  if (transicao) {
    float limiteNome = d + gap - NV_SP_IN_BADGE;
    // Interpolar entre layouts mantém a coluna de cada perfil alinhada à
    // sua legenda mesmo quando o tamanho escolhido não é o padrão.
    PerfisGrade destino = perfisedit_grade(m);
    d = t11Lerp(d, destino.diametro, pose.progresso);
    gap = t11Lerp(gap, destino.vao, pose.progresso);
    x = t11Lerp(x, destino.x, pose.progresso);
    // A fila do Fluxo00 repousa em outra base. Sem ela, y já é o centro de G-08.
    y = t11Lerp(y, destino.y - destino.diametro * 0.5f, pose.progresso);
    float repouso = fluxo00 ? t11Lerp(0.76f, 1, pose.progresso) : 1;
    PerfisFila fila = { TXT_VOD_30M, TXT_VOD_30S, NV_C_P8_NAME_REST, NV_C_TEXT_PRIMARY,
                        limiteNome, pose.progresso, pose.fileira, pose.extras };
    PerfisGrade grade = { x, d, gap, pose.fileira * repouso, pose.tituloGrade, pose.selos,
                          gestao.reduzida, y + d * 0.5f, fluxo00 ? &fila : NULL };
    perfisedit_desenhar_grade(&grade);
  }
#ifdef NV_TOUCH_UI
  psToqueMaximo = fmaxf(0, largura - (NV_TELA_W - 2 * 96.0f));
  psToquePasso = d + gap;
  psToqueX = anim_clamp(psToqueX, 0, psToqueMaximo);
  if (psToqueMaximo > 0) {
    if (!psToqueLivre) {
      float esquerda = foco * psToquePasso;
      psToqueX = anim_clamp(psToqueX, fmaxf(0, esquerda + d - (NV_TELA_W - 2 * 96.0f)), esquerda);
    }
    x = 96.0f - psToqueX;
    psToqueRegiao = (GfxRect){ 96.0f, y - NV_SP_COLUMNS, NV_TELA_W - 2 * 96.0f, 430 };
    if (pinDe < 0) ponteiro_rolagem(psToqueRolar);
  }
#endif
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  for (int i = 0; i < total; i++) {
    const ContaPerfil *p = i < m ? perfis_item(i) : NULL;
    float f = transicao ? 0 : (p ? animFoco[i] : animTile);
    float extra = fluxo00 ? fminf(gap, d * (PS_AV_TV_FOCO / PS_AV_TV - 1.0f))
                          : d * NV_SP_ITEMS / PS_AV_MAX;
    float lado = d + extra * f;
    float coluna = x + i * (d + gap) + d * 0.5f;
    float entra = transicao ? 1 : perfilGlide(i + 1);
    float op = transicao ? pose.extras : (ajustes_animacoes_reduzidas() ? a : fminf(a, entra));
    float topo = y + (d - lado) * (fluxo00 ? 1.0f : 0.5f) + (1 - entra) * NV_MOTION_ENTER_DY;
    if (fluxo00) topo -= 2 * f;   // a base do rosto em foco sobe de 569 para 567
    GfxRect av = { coluna - lado * 0.5f, topo, lado, lado };
    if (i == foco) av.x += perfilBorda.x;
    if (p) {
      // Em T11 os discos dos perfis pertencem à grade compartilhada.
      if (!transicao && fluxo00) {
        haloPerfilTV(av, p, i, f, op);
        tilePerfil(av, p, i, 0, i == foco, op * (0.76f + 0.24f * f), agora);
      } else if (!transicao) tilePerfil(av, p, i, f, i == foco, op, agora);
    } else if (fluxo00) {
      // O sinal cresce do centro dele, 5 px acima do meio da celula.
      float esc = d / PS_AV_TV, ic = (102.0f + 18.0f * f) * esc;
      GfxRect mais = { av.x + (lado - ic) * 0.5f, y + (61.0f - 23.0f * f) * esc + (1 - entra) * NV_MOTION_ENTER_DY, ic, ic };
      perfis_ui_icone(mais, "aj_plus", NV_C_GLASS_FG_88, (1 - f) * op);
      if (f > 0.004f) perfis_ui_icone(mais, "aj_plus", NV_C_TEXT_PRIMARY, f * op);
    } else {
      perfis_ui_cor(av, lado * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, op);
      gfx_anel(av, 0.5f, NV_BORDER_FLOW00_HAIRLINE, GFX_TOK_RGBA(NV_C_STROKE_SOFT) * op);
      if (f > 0.01f) gfx_anel_fora(av, 0.5f, NV_BORDER_FLOW00_EMPHASIS, NV_BORDER_FLOW00_EMPHASIS,
                                   GFX_TOK_RGB(NV_C_GLASS_FG), f * op);
      perfis_ui_icone((GfxRect){av.x + (av.w - PS_ADD_ICONE) * 0.5f, av.y + (av.h - PS_ADD_ICONE) * 0.5f,
                                PS_ADD_ICONE, PS_ADD_ICONE}, "aj_plus", NV_C_GLASS_FG_88, op);
    }
    if (!transicao && p && perfil_infantil(p->indice)) {
      TxtLinha kids = txt_linha_bruta(F00_TXT(MIN), i18n("Infantil"), GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
      GfxRect selo = {av.x + lado * 0.7f, av.y + lado * 0.75f, kids.w + NV_SP_FLOW00_COMPACT, 32};
      perfis_ui_cor(selo, NV_R_BADGE, NV_C_GLASS_SOLID, op);
      perfis_ui_texto(kids, selo, op);
    }
    float limite = d + gap - NV_SP_IN_BADGE;
    int comPin = p && seloPin(p, i);
    const float seloVao = NV_SP_ITEMS + NV_SP_FLOW00_HAIRLINE;
    float seloW = fluxo00 && comPin ? perfis_ui_largura_pin(1) + seloVao : 0;
    TxtEstilo estilo = fluxo00 ? TXT_VOD_30S : F00_TXT(BODY_L);
    unsigned cor = fluxo00 ? perfis_ui_meio(NV_C_P8_NAME_REST, NV_C_TEXT_PRIMARY, f) : NV_C_GLASS_FG;
    const char *rotulo = p ? p->nome : (fluxo00 ? i18n("Adicionar perfil") : i18n("Adicionar"));
    if (fluxo00 && !p && txt_largura(estilo, rotulo) > limite)
      rotulo = i18n("Adicionar");
    TxtLinha nome = txt_linha_corta_bruta(fluxo00 ? TXT_VOD_30M : estilo, rotulo, 255, 255, 255, 255, limite - seloW);
    TxtLinha forte = fluxo00 ? txt_linha_corta_bruta(estilo, rotulo, 255, 255, 255, 255, limite - seloW) : nome;
    float nomeW = t11Lerp(nome.w, forte.w, f);
    float ny = y + d + NV_SP_FLOW00_INSET - (fluxo00 ? NV_SP_FLOW00_HAIRLINE : 0) + (1 - entra) * NV_MOTION_ENTER_DY;
    float nx = coluna - (nomeW + seloW) * 0.5f;
    // Em T11 a grade leva o nome e o selo da fila até o lugar deles.
    if (!transicao || !p) {
      float aNome = p ? GFX_TOK_A(NV_C_GLASS_FG_88) : GFX_TOK_A(NV_C_GLASS_FG_66);
      if (fluxo00) perfis_ui_peso(nome, nx, forte, nx, ny, cor, f, op);
      else txt_desenhar_tom(nome, nx, ny, GFX_TOK_RGB(cor), op * (tv ? t11Lerp(aNome, 1, f) : 1));
    }
    if (seloW > 0 && !transicao)
      perfis_ui_selo_pin(nx + nomeW + seloVao, ny + nome.h * 0.5f, 1, 1, op);
    float metaY = ny + nome.h + PS_NOME_GAP;
    if (!preparando && !p8Cena.entering && pinDe < 0 && !editor &&
        (!transicao || (gestao.passou && op > 0)))
      ponteiro_alvo(av.x, av.y, av.w, metaY + NV_SP_FLOW00_ROW - av.y,
                    p ? perfilFocar : tileFocar, p ? perfilAtivar : tileAtivar, i, p ? p->indice : 0);
    if (!p) continue;
    if (comPin) {
      if (!fluxo00) perfis_ui_selo_pin(coluna, metaY, 0, 0, op);
      continue;
    }
    if (!fluxo00 && contQuer && perfis_acao(i) == PERFIL_ACAO_ENTRAR) {
      const PSCont *k = &contCard[i];
      const char *meta = k->tem ? k->meta : i18n("Nada a continuar");
      float ic = k->tem ? NV_TXT_MIN_SIZE + NV_SP_ICON_LABEL : 0;
      TxtLinha l = txt_linha_corta_bruta(F00_TXT(CAPTION), meta, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, limite - ic);
      float lx = coluna - (l.w + ic) * 0.5f;
      if (k->tem) perfis_ui_icone((GfxRect){lx, metaY + (l.h - NV_TXT_MIN_SIZE) * 0.5f, NV_TXT_MIN_SIZE, NV_TXT_MIN_SIZE},
                                  "aj_play", NV_C_GLASS_FG_66, op);
      float opMeta = GFX_TOK_A(NV_C_GLASS_FG_66) + previaOp[i] *
                     (GFX_TOK_A(NV_C_GLASS_FG_88) - GFX_TOK_A(NV_C_GLASS_FG_66));
      txt_desenhar_alpha(l, lx + ic, metaY, op * opMeta);
      metaY += l.h + NV_SP_ICON_LABEL;
    }
    travaAvisoDesenhar(contCard[i].c.travaAviso, coluna, metaY, op, limite);
  }
  if (fluxo00) {
    rodapePerfisTV(agora, transicao ? (editor ? pose.extras : 1) : a);
  } else if (rodapeVisivel()) {
    float f = transicao ? !editor : animBotao[1];
    float entra = transicao ? 1 : perfilGlide(total + 1);
    float op = transicao ? (editor ? pose.extras : 1) : (ajustes_animacoes_reduzidas() ? a : fminf(a, entra));
    unsigned tinta = perfis_ui_meio(NV_C_GLASS_FG, (ajustes_tinta_sobre_acento() << 8) | 255u, f);
    const float icone = tv ? NV_SP_BLOCKS : NV_TXT_LABEL_SIZE;
    const float pad = tv ? NV_SP_FLOW00_INSET : NV_SP_FLOW00_ROW;
    TxtLinha rot = txt_linha_corta_bruta(TXT_PAPEL_BODY_L, i18n("Gerenciar perfis"), 255, 255, 255,
                                         255, NV_TELA_W - 4 * NV_SP_TV_SAFE);
    TxtLinha forte = tv ? txt_linha_corta_bruta(TXT_PAPEL_BODY_L_STRONG, i18n("Gerenciar perfis"), 255, 255, 255,
                                                255, NV_TELA_W - 4 * NV_SP_TV_SAFE) : rot;
    float w = t11Lerp(rot.w, forte.w, f) + icone + NV_SP_BUTTONS + 2 * pad;
    GfxRect r = { cx - w * 0.5f, rodapeY + (1 - entra) * NV_MOTION_ENTER_DY, w, PS_ILHA_H };
    if (f < 0.996f) perfis_ui_cor(r, r.h * 0.5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, op);
    if (f > 0.004f) {
      perfis_ui_brilho(r, r.h * 0.5f, NV_SP_FLOW00_IME, NV_TXT_LABEL_S_SIZE, f * op);
      gfx_cor(r, 0.5f, ar, ag, ab, f * op);
    }
    perfis_ui_icone((GfxRect){ r.x + pad, r.y + (r.h - icone) * 0.5f, icone, icone },
                    "aj_pencil", tinta, op);
    { float rx = r.x + pad + icone + NV_SP_BUTTONS;
      perfis_ui_peso(rot, rx, forte, rx, r.y + (r.h - rot.h) * 0.5f, tinta, f, op); }
    if (pinDe < 0 && !editor) ponteiro_alvo(r.x, r.y, r.w, r.h, botaoFocar, gerenciarAtivar, 1, 0);
  }

}

#ifdef AJUSTES_TESTE
static int muralRaioTeste;
int perfilsel_lote4_teste_mural(int *raio) {
  int prontas = 0;
  for (int i = 0; i < muralN; i++) {
    if (muralTexturas[i] && muralFade[i] >= 1.0f) prontas++;
  }
  *raio = muralRaioTeste;
  return prontas;
}
#endif

static void muralSeletor(float a) {
#ifdef AJUSTES_TESTE
  muralRaioTeste = 0;
#endif
  GfxRect tela = {0, 0, NV_TELA_W, NV_TELA_H};
  perfis_ui_cor(tela, 0, NV_C_BG, 1);
  // Deslocar a copia pronta preserva o cache das 36 capas. O PIN congela
  // muralTempo e a politica de movimento reduzido fixa a origem.
  int vidro = ajustes_vidro() && !gfx_efeitos_leves() && !gfx_efeitos_minimos();
  int mover = (perfilFluxo00() || p8Ativo) && !ajustes_animacoes_reduzidas() &&
              !anim_politica_reduzida && !gfx_efeitos_minimos();
  float dx = mover ? 12.0f * sinf(muralTempo * 0.18f) : 0.0f;
  float dy = mover ? 8.0f * sinf(muralTempo * 0.24f) : 0.0f;
  // Abaixo de 100% as capas encolhem: mais uma coluna e uma fileira fecham a tela.
  int colunas = PS_MURAL_COLUNAS + (int)ceilf(PS_DX / 230.0f);
  int capas = PS_MURAL_MAX / PS_MURAL_COLUNAS + (int)ceilf(PS_DY / 300.0f);
  capas *= colunas;
  for (int i = 0; i < capas && muralN; i++) {
    int pos = i % muralN;
    if (!muralTexturas[pos]) continue;
    GfxRect capa = {-40 + (i % colunas) * 230, -40 + (i / colunas) * 300, 210, 280};
    if (!vidro) { capa.x += dx; capa.y += dy; }
    gfx_tex_aspect_atual = tex_aspecto(muralCapas[pos].url);
    gfx_rect(capa, muralTexturas[pos], GFX_CARD, 0, 0, 0, NV_R_COMPACT / capa.h,
             1, 1, 1, 0.5f * a * muralFade[pos]);
  }
  gfx_tex_aspect_atual = 0;
  if (vidro) {
    GLuint blur = gfx_modal_blur_obter();
    if (blur) {
      // A textura do modal é reusada mesmo quando muda o conteúdo. Só gerar
      // a cópia com raio final depois que o mural estabilizar entre quadros.
      static unsigned revisao;
      static char chave[48];
      GLuint fundo = 0;
      if (gfx_modal_blur_capturas)
        snprintf(chave, sizeof chave, "perfilsel-mural-%u", ++revisao);
      else if (chave[0])
        // O modal já aplicou o primeiro filtro. A redução para 96×54
        // complementa a suavização, com metade do raio na última passada.
        fundo = gfx_desfocado_tela(blur, chave, NV_BLUR_SURFACE * 0.5f);
#ifdef AJUSTES_TESTE
      if (fundo) muralRaioTeste = NV_BLUR_SURFACE / 2;
#endif
      GfxRect destino = tela;
      if (mover) {
        destino.x = dx - 16; destino.y = dy - 9;
        destino.w += 32; destino.h += 18;
      }
      gfx_rect(destino, fundo ? fundo : blur, GFX_SNAP, 0, fundo ? 2 : 0, 1, 0, 0, 0, 0, 1);
    }
  }
  const float pos[] = {0, 1};
  const unsigned cores[] = { (NV_C_BG & ~255u) | 179u, (NV_C_BG & ~255u) | 242u };
  gfx_degrade(tela, 0, 0, 2, pos, cores);
}

// O veu mede pela tela real e a luz segue o rosto. Na lista de 8 o motor a poe
// na coluna de 100%; as colunas daqui estao mais perto do centro.
static void veuTV(int parado, float alfa) {
  P8 cena = p8Cena;
  if (p8Ativo && !cena.automatic)
    cena.x += (0.5f - cena.x) * (1.0f - psFator()) * (1.0f - cena.weight[P8_MANAGE]);
  ESCALA_REAL_INI();
  p8_veu_desenhar(&cena, parado, alfa);
  ESCALA_REAL_FIM();
}

static void psestilosReal(const PSCena *cena, int modo, float alfa) {
  ESCALA_REAL_INI();
  psestilos_desenhar(cena, modo, alfa);
  ESCALA_REAL_FIM();
}

static void perfilsel_desenhar_(Uint32 agora) {
  int reduzida = ajustes_animacoes_reduzidas(), modo = modoFundo();
  const ContaPerfil *atual = perfis_item(p8Ativo ? p8Cena.slot : foco);
  int indice = atual && !reduzida && !anim_politica_reduzida && !perfisedit_aberto() &&
      !concluido && !preparando && pinDe < 0 && !(p8Ativo && p8Cena.manage) ? atual->indice : 0;
  if (rostoFoco != indice) {
    rostoFoco = indice;
    rostoDesde = agora;
  }
  float a = animEntrada, subida = reduzida ? 0 : (1 - a) * NV_MOTION_ENTER_DY;
  int acentoAnterior = ajustes_acento_entrada(AJ_ACENTO_ENTRADA_CONTRASTE);
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);

  if (p8Cena.automatic) {
    // A Home já cobre o véu à medida que ganha opacidade. Esmaecer as
    // duas camadas ao mesmo tempo escureceria a imagem no meio da entrada.
    veuTV(reduzida || anim_politica_reduzida, 1.0f);
    desenharMarcaTV(1.0f);
    ajustes_acento_entrada(acentoAnterior);
    return;
  }

  // Evita rasterizar e enviar o véu do seletor por baixo do Studio 3D.
  if (perfisedit_em_studio() && P8_TEM(avatar_studio_cobre_tela) && avatar_studio_cobre_tela()) {
    perfisedit_desenhar(agora);
    ajustes_acento_entrada(acentoAnterior);
    return;
  }

  float fundoA = a;
  if (p8Ativo || p8Cena.entering) {
    float h = p8Cena.entering ? perfilsel_transicao_home() : 0.0f;
    fundoA = p8Cena.entering ? anim_clamp(1.0f - h, 0.0f, 1.0f) : 1.0f;
    a = p8Cena.entering ? anim_clamp(1.0f - h / 0.34f, 0.0f, 1.0f) : 1.0f;
    subida = 0.0f;
  }

  if (modo == PS_FUNDO_LISTRAS && (p8Ativo || perfilFluxo00()) && P8_TEM(p8_veu_desenhar)) {
    veuTV(reduzida || anim_politica_reduzida, p8Ativo || p8Cena.entering ? fundoA : 1.0f);
  } else if (modo == PS_FUNDO_FILMES && !layout_desktop_ativo()) {
    muralSeletor(fundoA);
  } else if (modo == PS_FUNDO_FILMES || modo == PS_FUNDO_LUZ || modo == PS_FUNDO_PROJETOR ||
             (modo == PS_FUNDO_ARTE && (p8Ativo || perfilFluxo00()))) {
    PSCena cena;
    montarCena(&cena, reduzida);
    if (modo == PS_FUNDO_ARTE) {
      psestilosReal(&cena, PS_FUNDO_LUZ, fundoA);
      ambDesenhar(fundoA);
    } else psestilosReal(&cena, modo, fundoA);
  } else {
    login_fundo_spec_desenhar(1.0f);
    perfis_ui_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, NV_C_BG_NEUTRAL, 0.5f);
    if (modo == PS_FUNDO_ARTE) ambDesenhar(a);
    else if (modo != PS_FUNDO_LISTRAS) muralDesenhar(a, reduzida);
  }
  p8LevaDesenhar();
#if defined(NV_DESKTOP_UI) && defined(__APPLE__)
  if (layout_desktop_ativo()) {
    if (!perfis_n() && cargaComSaida()) {
      desktop_native_profile_text(i18n(semConta() ? "Nenhuma conta conectada" : "Quem está assistindo?"),
                                  NV_TELA_W * 0.5f, PS_TITULO_Y + subida, 56, 1, 1, a);
      estadoLista(agora, a);
    } else psDesktopDesenhar(agora, a, subida);
  } else
#endif
  {
    if (gestao.ativa && (!perfisedit_aberto() || perfisedit_na_grade()))
      desenharSeletor(agora, 1, 0);
    else if (perfisedit_aberto() || editorVeuMs > 0.5f) {
      // O seletor permanece como contexto do modal do Fluxo00. A camada superior
      // é dona dos alvos. O Studio ocupa a tela inteira, inclusive na entrada.
      int contexto = editorFluxo00() && !perfisedit_em_studio() && !preparando;
      float solto = f07_t11_alfa(editorVeuMs, reduzida, perfisedit_aberto());
      if (contexto) desenharSeletor(agora, a * (0.64f + 0.36f * solto), subida);
      perfisedit_sem_desfoque(modo == PS_FUNDO_FILMES);
      if (perfisedit_aberto()) perfisedit_desenhar(agora);
      // O modal e o véu saem juntos; o modal some antes, para não ficar sobre a fila.
      else if (contexto) {
        perfis_ui_veu_fluxo00(1 - solto, modo != PS_FUNDO_FILMES);
        perfisedit_desenhar_saida(agora, 1 - fminf(1, 1.6f * solto));
      }
      if (contexto) desenharMarcaTV(a * (0.40f + 0.60f * solto));
    }
    else if (!preparando && (pinDe >= 0 || (pinVisivel >= 0 && pinCartao > 0.004f))) {
      float transicao = anim_clamp(pinCartao, 0, 1);
      if (perfilFluxo00() || p8Ativo) desenharSeletor(agora, a * (1 - 0.36f * transicao), subida);
      else if (transicao < 0.996f) desenharSeletor(agora, a * (1 - transicao), subida);
      desenhaPin(agora);
    }
    else desenharSeletor(agora, a, subida);
  }
  ajustes_acento_entrada(acentoAnterior);
}
void perfilsel_desenhar(Uint32 agora) { PS_INI(); perfilsel_desenhar_(agora); PS_FIM(); }

#ifdef AJUSTES_TESTE
// A fila em repouso, no mesmo formato da grade de destino do T11.
PerfisGrade perfilsel_teste_fila(void) {
  int total = nFila();
  float d = diametro(total), gap = vaoDe(total, d);
  return (PerfisGrade){ .x = (NV_TELA_W - (total * d + (total - 1) * gap)) * 0.5f,
                        .diametro = d, .vao = gap, .y = filaY() + d * 0.5f };
}

PerfilSelTesteMovimento perfilsel_teste_movimento(void) {
  T11Pose pose = t11Pose();
  return (PerfilSelTesteMovimento){
    pose.progresso, pose.fileira, pose.extras, pose.tituloSeletor, pose.tituloGrade, pose.selos,
    pinDeslocamento(), pinErroAlfa, pinPontos[0], gestao.ativa, gestao.fila != 0
  };
}

void perfilsel_lote4_teste_rede(int sync, int pendente) { psSyncTeste = sync; pinAdiarTeste = pendente; }
void perfilsel_lote4_teste_pin(int resultado) { atomic_store(&resultadoPin, resultado); }
void perfilsel_lote4_teste_foco(int *slot, int *camada, int *tecla, int *previa, int *digitos) {
  *slot = p8Ativo ? p8Cena.slot : foco;
  *camada = preparando || (!perfis_n() && !pinStubAtivo) ? -1
          : pinDe >= 0 ? 2 : (p8Ativo ? (p8Cena.manage ? 1 : 0) : fase);
  if (!preparando && !perfis_n() && !pinStubAtivo && cargaComSaida()) {
    *camada = 3;
    *slot = acaoDaCarga();
  }
  *tecla = verificando ? -1 : pinFoco;
  *previa = p8Ativo ? p8Cena.preview : previaAtual;
  *digitos = (int)strlen(pin);
}
int perfilsel_teste_p8_ativo(void) { return p8Ativo; }
void perfilsel_teste_p8_estado(int *slot, int *manage, int *preview, float *cinema,
                               int *entering, float *home, uint64_t *geracao) {
  if (slot) *slot = p8Cena.slot;
  if (manage) *manage = p8Cena.manage ? 1 : 0;
  if (preview) *preview = p8Cena.preview;
  if (cinema) *cinema = p8Cena.cinema;
  if (entering) *entering = p8Cena.entering ? 1 : 0;
  if (home) *home = perfilsel_transicao_home();
  if (geracao) *geracao = p8Geracao;
}
void perfilsel_teste_motion(float *tempo, float *ent, float *f0, float *borda,
                            float *pinVeu, float *pinCard, float *pinPt0,
                            float *tremor, float *prevOp, float *prevY) {
  if (tempo) *tempo = perfilTempo;
  if (ent) *ent = animEntrada;
  if (f0) *f0 = animFoco[0];
  if (borda) *borda = perfilBorda.x;
  if (pinVeu) *pinVeu = animPin;
  if (pinCard) *pinCard = pinCartao;
  if (pinPt0) *pinPt0 = pinPontos[0];
  if (tremor) *tremor = pinTremor;
  if (prevOp) *prevOp = previaOp[0];
  if (prevY) *prevY = previaY[0].x;
}
void perfilsel_teste_f01_f02(const char *nome, int digitosPreenchidos, int errado, int tentativas, int teclaFoco) {
  pinInvalidar();
  pinStubAtivo = 1;
  memset(&pinStubPerfil, 0, sizeof pinStubPerfil);
  pinStubPerfil.indice = 1;
  pinStubPerfil.temPin = 1;
  snprintf(pinStubPerfil.nome, sizeof pinStubPerfil.nome, "%s", nome && nome[0] ? nome : "Ana");
  snprintf(pinStubPerfil.corHex, sizeof pinStubPerfil.corHex, "#%06X", (unsigned)(NV_C_AVATAR_VIOLET >> 8));
  pinDe = pinVisivel = 0;
  animEntrada = 1.0f;
  animPin = pinCartao = 1.0f;
  pinErrado = errado ? 1 : 0;
  pinErroAlfa = pinErrado;
  pinRede = 0;
  (void)tentativas;
  pinFoco = (teclaFoco >= 0 && teclaFoco <= PS_PIN_APAGAR && teclaFoco != PS_PIN_VAZIO) ? teclaFoco : PS_PIN_INICIO;
  memset(pin, 0, sizeof pin);
  int nd = digitosPreenchidos < 0 ? 0 : digitosPreenchidos > PS_PIN_LEN ? PS_PIN_LEN : digitosPreenchidos;
  if (errado) nd = 0;
  for (int i = 0; i < nd; i++) pin[i] = '1';
  for (int i = 0; i < PS_PIN_LEN; i++) pinPontos[i] = i < nd ? 1.0f : 0.0f;
}
#endif

#ifdef NV_PERFILSEL_TEST
void perfilsel_teste_estado(PerfilSelTesteEstado *e) {
  int i;
  if (!e) return;
  memset(e, 0, sizeof *e);
  for (i = 0; i < 8; i++) e->foco[i] = animFoco[i];
  e->pin = animPin;
  memcpy(e->luz, muralLuz, sizeof e->luz);
  memcpy(e->luz_alvo, muralLuzAlvo, sizeof e->luz_alvo);
  memcpy(e->fade, muralFade, sizeof e->fade);
  e->mural_tempo = muralTempo;
  e->burst_tempo = muralBurstTempo;
  e->mural_n = muralN;
  e->particulas = muralPartN;
  e->burst = muralBurstN;
#ifdef NV_PERFILSEL_TEST
  e->burst_desenhado = muralBurstDesenhado;
#endif
  for (i = 0; i < 8; i++) e->cont_tem[i] = contCard[i].tem;
  e->amb_t = ambT; e->amb_atual = ambAtual; e->amb_ant = ambAnt;
  e->amb_fonte = !ambTemUrl(ambAtual) ? 0 : ambEhAvatar(ambAtual) ? 2 : 1;
}
#endif

int perfilsel_concluido(void) { return concluido; }
