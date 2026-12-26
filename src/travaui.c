// Trava de serie — as telas. Ver travaui.h.
//
// O MATERIAL E O DAS ILHAS (recenviar.c, ctxmenu.c): vidro com a opacidade e o
// Frost configurados (ou o solido equivalente), linhas sem miolo em repouso e
// a superficie um degrau mais clara no foco, pilula cheia no acento so para o
// botao em foco. Em S-04 a folha escala no próprio centro, sem translação.
//
// FLUXO 07 (S-01..S-05, S-32, S-33, T-04 r3): grade 2x2 de travas, modais em
// 1040/760 px, Pergunta S-05 840x488 que NASCE DA ILHA (relogio proprio, M=160
// ms, fecho 180 ms x g0), veu 45%/42%, blur de captura fixa (0 blur por quadro)
// e rolagem com mola de 2a ordem.
//
// REMOTE-FIRST: setas + OK + Voltar fazem tudo. Uma parada de foco por bloco
// (Pessoas, Modo, PIN, Botoes). Numeros do controle digitam o PIN; sem eles,
// setas navegam no teclado S-33 e OK confirma. P-23 mantém o seletor original.
#include "f07_fita.h"
#include "f07_social.h"
#include "travaui.h"
#include "relogiocap.h"
#include "trava.h"
#include "travarede.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "socialvis.h"
#include "vistoep.h"
#include "detail.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "focovivo.h"
#include "f07_motion.h"
#include "layout.h"
#include "ajustes.h"
#include "idioma.h"
#include "tex_cache.h"
#include "plrui.h"
#include "ponteiro.h"
#include "recomenda.h"
#include "pessoas.h"
#include "ilha.h"
#include "player.h"
#include "juntos_mov.h"
#include "juntos_regras.h"
#define NV_ESCALA_TELA_ATIVA
#include "escala.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern void diarioui_desenhar_foco_trava(void);
extern void conquistas_desenhar_foco_trava(void);
extern int  juntos_no_player(void);
extern void juntos_sair_por_trava(const char *imdb, int t, int e, const char *donoNome);
extern int  juntos_trava_bloqueado(char *imdb, size_t ni, int *t, int *e, char *donoNome, size_t nd);
extern void juntos_trava_pedir_licenca(void);
extern int  juntos_trava_pode_reproduzir(void);
extern void juntos_trava_limpar(void);
extern void juntosui_desenhar_relogio(float rightEdge, float y, float a);
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
#ifndef NV_F10_TRAVA_JUNTOS_WEAK
#define NV_F10_TRAVA_JUNTOS_WEAK
__attribute__((weak)) int juntos_no_player(void) { return 0; }
__attribute__((weak)) void juntos_sair_por_trava(const char *imdb, int t, int e, const char *donoNome) {
  (void)imdb; (void)t; (void)e; (void)donoNome;
}
__attribute__((weak)) int juntos_trava_bloqueado(char *imdb, size_t ni, int *t, int *e,
                                                 char *donoNome, size_t nd) {
  if (imdb && ni > 0u) imdb[0] = 0;
  if (t) *t = 0;
  if (e) *e = 0;
  if (donoNome && nd > 0u) donoNome[0] = 0;
  return 0;
}
__attribute__((weak)) void juntos_trava_pedir_licenca(void) {}
__attribute__((weak)) int juntos_trava_pode_reproduzir(void) { return 0; }
__attribute__((weak)) void juntos_trava_limpar(void) {}
__attribute__((weak)) void juntosui_desenhar_relogio(float rightEdge, float y, float a) {
  (void)rightEdge; (void)y; (void)a;
}
#endif
#endif

#ifdef NV_TRAVA_STUBS_TESTE
int trava_tem_amigo(const Trava *tv);
int trava_criar_com_amigos(const char *serie, const char *titulo, const char *poster,
                           int modo, int pin, const int *perfis, int nPerfis,
                           const char *const *amigos, const char *const *nomes, int nAmigos);
int trava_definir_membros_ext(const char *id, const int *perfis, int nPerfis,
                              const char *const *amigos, const char *const *nomes, int nAmigos);
int trava_sair(const char *id);
int trava_licenca_ativa(const Trava *tv, const char *pessoa, int t, int e, long long agora);
void travarede_sair(const char *travaId);
void travarede_pedir_licenca(const char *travaId, int t, int e);
#endif

#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) void diarioui_desenhar_foco_trava(void) {}
__attribute__((weak)) void conquistas_desenhar_foco_trava(void) {}
// O teste unitário liga só o modelo das travas. No app as iniciais e
// fotografias usam o mesmo componente que a página de Pessoas.
__attribute__((weak)) void pessoas_avatar(GfxRect r, const char *url, const char *nome, unsigned cor,
                                           TxtEstilo estilo, float a) {
  (void)cor;
  rec_avatar_estilo(r, url, nome, nome, a, estilo);
}
__attribute__((weak)) void gfx_vidro(GfxRect r, float raio, int tipo, float cinza, float dens, float a) {
  (void)tipo; (void)cinza; (void)dens;
  plrui_material(r, raio * r.h, 1, a);
}
__attribute__((weak)) int socialvis_n_amigos(void) { return 0; }
__attribute__((weak)) const SvAmigo *socialvis_amigo(int i) { (void)i; return NULL; }
__attribute__((weak)) int socialvis_amigo_indice(const char *id) { (void)id; return -1; }
__attribute__((weak)) void ponteiro_ocultar(void) {}
#ifndef NV_TRAVA_STUBS_TESTE
__attribute__((weak)) int trava_tem_amigo(const Trava *tv) { (void)tv; return 0; }
__attribute__((weak)) int trava_criar_com_amigos(const char *serie, const char *titulo,
                                                  const char *poster, int modo, int pin,
                                                  const int *perfis, int nPerfis,
                                                  const char *const *amigos,
                                                  const char *const *nomes, int nAmigos) {
  (void)serie; (void)titulo; (void)poster; (void)modo; (void)pin;
  (void)perfis; (void)nPerfis; (void)amigos; (void)nomes; (void)nAmigos;
  return 0;
}
__attribute__((weak)) int trava_definir_membros_ext(const char *id, const int *perfis,
                                                     int nPerfis, const char *const *amigos,
                                                     const char *const *nomes, int nAmigos) {
  (void)id; (void)perfis; (void)nPerfis; (void)amigos; (void)nomes; (void)nAmigos;
  return 0;
}
__attribute__((weak)) int trava_sair(const char *id) { (void)id; return 0; }
__attribute__((weak)) int trava_licenca_ativa(const Trava *tv, const char *pessoa,
                                              int t, int e, long long agora) {
  (void)tv; (void)pessoa; (void)t; (void)e; (void)agora;
  return 0;
}
__attribute__((weak)) void travarede_sair(const char *travaId) { (void)travaId; }
__attribute__((weak)) void travarede_pedir_licenca(const char *travaId, int t, int e) {
  (void)travaId; (void)t; (void)e;
}
#endif
#endif

// Os testes que linkam so um pedaco de src/ nao trazem estas pecas do gfx; a
// versao forte (gfx.c) vence no linker do app.
#if defined(__GNUC__) || defined(__clang__)
__attribute__((weak)) int gfx_vidro_camada = 0;
__attribute__((weak)) int gfx_transformado(void) { return 0; }
__attribute__((weak)) void gfx_transformar(float x, float y, float s, float dx, float dy) {
  (void)x; (void)y; (void)s; (void)dx; (void)dy;
}
__attribute__((weak)) void gfx_sem_transformar(void) {}
__attribute__((weak)) GfxRecorteAnt gfx_recorte_dentro(float x, float y, float w, float h) {
  gfx_recorte(x, y, w, h);
  return (GfxRecorteAnt){0};
}
__attribute__((weak)) void gfx_recorte_voltar(GfxRecorteAnt ant) { (void)ant; gfx_sem_recorte(); }
__attribute__((weak)) int gfx_efeitos_leves(void) { return 0; }
__attribute__((weak)) int gfx_efeitos_minimos(void) { return 0; }
__attribute__((weak)) GLuint gfx_modal_blur_obter(void) { return 0; }
__attribute__((weak)) GLuint gfx_vidro_fonte_fixa(GLuint tex) { (void)tex; return 0; }
__attribute__((weak)) void gfx_vidro_cobrir(void) {}
__attribute__((weak)) float plrui_botao_largura(const char *rotulo, const char *icone) {
  return (float)txt_largura(TXT_ILHA_NOME, rotulo) + (icone ? 84.0f : 56.0f);
}
#endif

enum { TU_NADA = 0, TU_CRIAR, TU_GERENCIAR, TU_ESPERA };
enum { R_PESSOAS = 0, R_AMIGOS, R_MODO, R_PIN, R_ACOES };
enum { PIN_NADA = 0, PIN_DIGITANDO, PIN_CONFERINDO, PIN_ERRADO, PIN_SEM_REDE, PIN_INDISPONIVEL };
enum { PIN_ALVO_NADA = 0, PIN_ALVO_ASSISTIR, PIN_ALVO_GERENCIAR, PIN_ALVO_DESFAZER, PIN_ALVO_SAIR };

#ifdef NV_TOUCH_UI
#define TU_TV layout_tv_ativo()
#else
#define TU_TV 1
#endif
// A TV usa os pesos Inter do desenho. Os outros formatos resolvem o papel local.
#define TU_TXT_TITLE   (TU_TV ? TXT_VOD_28B : TXT_PAPEL_TITLE)
#define TU_TXT_BODY_L  (TU_TV ? TXT_VOD_22M : TXT_PAPEL_BODY_L)
#define TU_TXT_BODY    (TU_TV ? TXT_VOD_21R : TXT_PAPEL_BODY)
#define TU_TXT_CAPTION (TU_TV ? TXT_VOD_16M : TXT_PAPEL_CAPTION)
#define TU_TXT_T22B    (TU_TV ? TXT_VOD_22B : TXT_PAPEL_T22B)
#define TU_TXT_DISPLAY (TU_TV ? TXT_VOD_40B : TXT_PAPEL_DISPLAY)
#define TU_TXT_14B     (TU_TV ? TXT_VOD_14B : TXT_G14B)

#define TU_CRIAR_AV  ((float)NV_SP_FLOW00_QR_COLUMNS)
#define TU_PAD        ((float)NV_SP_TV_SAFE)
#define TU_RAIO       ((float)NV_R_ISLAND)
#define TU_AMIGOS_MAX 12
// S-05 Pergunta da trava (T-04 r3, JQG5w): 840x488 em (540,296), raio 36, pad 48.
#define TU_ESP_W     780.0f
#define TU_ESP_H     espAltura()
static float espAltura(void);
#define TU_ESP_X     (TU_ILHA_X + TU_ILHA_W - TU_ESP_W)
#define TU_ESP_Y     TU_ILHA_Y
#define TU_ESP_BTN_H  64.0f
// S-32 Desfazer trava: 760 em (580,300).
#define TU_DES_W     920.0f
#define TU_DES_X     ((NV_TELA_W - TU_DES_W) * .5f)
#define TU_DES_Y     270.0f
#define TU_DES_H     470.0f
#define TU_BOTAO_H   ((float)NV_SP_FLOW00_QR_COLUMNS)
#define TU_PIN_TELA_W 640.0f
#define TU_PIN_TELA_Y 100.0f
#define TU_PIN_TELA_H 635.0f
#define TU_PIN_TECLA  (2.f * NV_SP_COLUMNS)
#define TU_CAPA_H     108.f
// A Ilha-relogio em repouso (origem do morph).
#define TU_ILHA_X   (NV_TELA_W - NV_SP_TV_SAFE - TU_ILHA_W)
#define TU_ILHA_Y     31.0f
#define TU_ILHA_W    REL_W
#define TU_ILHA_H     64.0f
// Tempos T-04 r3 (ms): abrir expo, marco M, fecho 180 x g0, reduzido fixo 120.
#define TU_ABRIR_MS  320.0f
#define TU_M_MS      160.0f
#define TU_FECHA_MS  ((float)NV_MOTION_EXIT_MS)
#define TU_RED_MS    ((float)NV_MOTION_FADE_REDUCED_MS)
#define TU_RED_M_MS  (TU_RED_MS * .5f)
// Pergunta: CTA de foco e tinta (spec cta-focus-base / tinta).
#define TU_ILHA_SOLIDA NV_C_ISLAND_SOLID_FILL   // p3-solid-surface (a Ilha no Solido)

typedef struct {
  char id[TRAVA_PESSOA_MAX];
  char nome[64];
  char avatar[512];
  int  agora;
  int  convidado;
  int  t, e;
} TuAmigo;

static int tela;                  // TU_*
static float anim, troca = 1.0f;
static F07Folha folhaCriacao;
static int linha, coluna;
static float focoAnim[5][16];
static int idx = -1;              // catalogo da serie
static char serie[24], titulo[160], poster[400], arte[400];
static char idTrava[TRAVA_ID_MAX];
static int sel[TRAVA_PERFIS_MAX]; // por slot de trava_perfil(i)
static TuAmigo modalAmigos[TU_AMIGOS_MAX];
static int nModalAmigos;
static int selAmigos[TU_AMIGOS_MAX];
static int escModo = TRAVA_SEPARADOS, escPin;
static int confirmarApagar, confirmarSair, pinDesbloqueado;
static char aviso[200];
// Folha de espera
static int espT, espE, espQuem[TRAVA_MEMBROS], espN, espComPin, espTemAmigo;
// Pedidos pelo servidor só existem para travas sincronizadas. Uma trava
// local mantém as ações offline de assistir (com PIN, se houver) e gerenciar.
static int licPedidaEsp, espPedeLicenca;
static int pinTecla;  // S-33: posição (0..11) no teclado de três colunas.
static char espFeedback[180];
static int espModoF10;
static char espF10Dono[64];
// A IDENTIDADE DA ESPERA aberta pela pagina do titulo: o id do titulo e o ciclo
// da pagina (detail_ciclo) de quando a trava segurou. "Assistir mesmo assim" so
// vale para ESSA pagina; a liberacao sai com ela (travaui_pediu_liberacao).
static char espImdb[64];
static unsigned espCiclo;
static int libTem, libT, libE;
static char libImdb[64];
static unsigned libCiclo;
static int pinEstado, pinPos, pinAlvo;
static char pin[5];  // cópia imutável enquanto pinFio trabalha
static char pinDigitado[sizeof pin];
// O pedido de PIN no fio
static SDL_mutex *mtx;
static int pinResposta = -2;   // -2 nada, -1 sem rede, 0 errado, 1 ok
static int pinFioVivo;
static int pinMembros[TRAVA_MEMBROS], nPinMembros;
static int retomarIdx = -1, retomarT, retomarE;
static int foraIdx = -1, foraT, foraE;
static int ultimoLibIdx = -1, ultimoLibT, ultimoLibE;
static int pedJuntos, pedJuntosT, pedJuntosE, pedJuntosN;
static char pedJuntosImdb[24], pedJuntosAmigos[TRAVA_MEMBROS][96];
static int pediuNovaTrava, pediuPessoas;
static TravaLiberarFn liberarCb;
static void *liberarCtx;
// Episodios liberados por "Assistir mesmo assim" nesta sessao.
static struct { char serie[24]; int t, e; } liberados[16];
static int nLiberados;
static unsigned autorizacaoGeracao;
static void fechar(void);
static void fecharAnimado(void);
static int alcancouPerfis[TRAVA_MEMBROS], nAlcancou, alcT, alcE;
static char alcSerie[24];
static unsigned uiAutorizacaoGeracao;

// ================================================================ movimento
// Curvas cubic-bezier locais (o anim.h e da Trilha A): bissecao em x, barata e
// sem estado. expo (.16,1,.3,1) · B (.2,.8,.2,1) · saida (.4,0,1,1).
static inline float tuClamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static float tuBez(float x1, float y1, float x2, float y2, float x) {
  float lo = 0.0f, hi = 1.0f, t = x;
  int i;
  if (x <= 0.0f) return 0.0f;
  if (x >= 1.0f) return 1.0f;
  for (i = 0; i < 18; i++) {
    float u = 1.0f - t;
    float cx = 3.0f * u * u * t * x1 + 3.0f * u * t * t * x2 + t * t * t;
    if (cx < x) lo = t; else hi = t;
    t = (lo + hi) * .5f;
  }
  { float u = 1.0f - t;
    return 3.0f * u * u * t * y1 + 3.0f * u * t * t * y2 + t * t * t; }
}
static inline float tuExpo(float x) { return tuBez(.16f, 1.0f, .3f, 1.0f, x); }
static inline float tuCurvaB(float x) { return tuBez(.2f, .8f, .2f, 1.0f, x); }
static inline float tuSaida(float x) { return tuBez(.4f, 0.0f, 1.0f, 1.0f, x); }

// RELOGIO UNICO da Pergunta S-05 (T-04 r3). Tudo o que se ve — superficie,
// relogio, veu, material, conteudo — sai de espVisual(), funcao pura do relogio.
typedef struct {
  int vivo;         // a superficie esta na tela (abrindo, aberta ou fechando)
  int fechando;
  int fantasma;     // fechou por fechar(): so desenha, ja nao captura nada
  int reduzido;     // 120 ms fixos, sem morph
  int mFeito;       // foco e input passaram ao alvo novo (marco M)
  int temFila;      // fila de 1 pre-M: a ultima tecla vence e roda em M+1
  SDL_Keycode fila;
  SDL_Keycode aposMarco[8]; // eventos recebidos enquanto a tecla pre-M aguarda M+1
  int nAposMarco;
  GLuint fundo;     // textura do compositor, uma captura por abertura de S-05
  float t;          // ms decorridos da abertura (0..duracao)
  float g0;         // fracao de TEMPO de abertura decorrida ao iniciar o fecho
  float tf, durF;   // relogio do fecho (ms)
  float p0, c0, v0, m0;   // superficie/conteudo/veu/material no inicio do fecho
} EspMov;
static EspMov esp;

typedef struct {
  float p;     // 0 Ilha .. 1 Pergunta (geometria, relogio)
  float veu;   // fator do veu de tela inteira
  float mat;   // 0 material da Ilha .. 1 material do modal (alfa pre-multiplicado)
  float cont;  // alfa do conteudo (recortado na superficie)
  float sup;   // alfa da superficie (so o reduzido a esconde antes de M)
} EspVis;

static float espDuracao(const EspMov *m) { return m->reduzido ? TU_RED_MS : TU_ABRIR_MS; }
static float espMarco(const EspMov *m) { return m->reduzido ? TU_RED_M_MS : TU_M_MS; }

static EspVis espVisualAbrindo(const EspMov *m) {
  EspVis v;
  float t = m->t;
  if (m->reduzido) {
    v.p = 1.0f;
    v.veu = tuClamp01(t / TU_RED_MS);                       // veu linear 120 ms
    v.mat = 1.0f;
    v.sup = t >= TU_RED_M_MS ? 1.0f : 0.0f;                   // no M entra inteiro
    v.cont = tuClamp01((t - TU_RED_M_MS) / (TU_RED_MS - TU_RED_M_MS));
    return v;
  }
  v.p = tuExpo(tuClamp01(t / TU_ABRIR_MS));
  v.veu = v.p;
  v.mat = tuClamp01(t / TU_M_MS);                            // 0-160 ms
  v.sup = 1.0f;
  v.cont = tuCurvaB(tuClamp01((t - 120.0f) / 160.0f));       // 120-280 ms
  return v;
}

static EspVis espVisual(const EspMov *m) {
  EspVis v;
  float s;
  if (!m->fechando) return espVisualAbrindo(m);
  s = m->durF > 0.0f ? tuClamp01(m->tf / m->durF) : 1.0f;
  v.mat = m->m0;
  v.sup = 1.0f;
  v.veu = m->v0 * (1.0f - s);
  if (m->reduzido) {                    // o material do modal nao vaza sob o texto
    v.p = 1.0f;
    v.sup = m->mFeito && s < .5f ? 1.0f : 0.0f;
    v.cont = m->c0 * tuClamp01(1.0f - s * 2.0f);
    return v;
  }
  if (s < .5f) {                        // 1a metade: conteudo sai, superficie parada
    v.p = m->p0;
    v.cont = m->c0 * (1.0f - tuSaida(s * 2.0f));
  } else {                              // 2a metade: superficie vazia volta a Ilha
    float volta = 1.0f - tuSaida((s - .5f) * 2.0f);
    v.p = m->p0 * volta;
    v.mat = m->m0 * volta;
    v.cont = 0.0f;
  }
  return v;
}

static void espAbrir(EspMov *m, int reduzido) {
  memset(m, 0, sizeof *m);
  m->vivo = 1;
  m->reduzido = reduzido;
  m->mFeito = 0;
}

// Back/Voltar: fecha em 180 ms x g0 (reduzido: 120 fixos) a partir do valor
// visual de agora — nunca sobre p, para nao dar salto.
static void espComecarFecho(EspMov *m) {
  EspVis v;
  if (!m->vivo || m->fechando) return;
  v = espVisualAbrindo(m);
  m->g0 = tuClamp01(m->t / espDuracao(m));
  m->p0 = v.p; m->c0 = v.cont; m->v0 = v.veu; m->m0 = v.mat;
  m->durF = m->reduzido ? TU_RED_MS : TU_FECHA_MS * m->g0;
  m->tf = 0.0f;
  m->fechando = 1;
  m->temFila = m->nAposMarco = 0;
}

// Anda `dtMs`. Devolve 1 no quadro em que o fecho termina.
static int espAvancar(EspMov *m, float dtMs) {
  if (!m->vivo) return 0;
  if (dtMs < 0.0f) dtMs = 0.0f;
  if (m->fechando) {
    m->tf += dtMs;
    if (m->tf >= m->durF) { m->vivo = 0; m->fechando = 0; return 1; }
    return 0;
  }
  if (m->t < espDuracao(m)) {
    m->t += dtMs;
    if (m->t > espDuracao(m)) m->t = espDuracao(m);
  }
  if (!m->mFeito && m->t >= espMarco(m)) m->mFeito = 1;
  return 0;
}

// Geometria da superficie em `p` (Ilha -> Pergunta).
static inline GfxRect espRect(float p) {
  return (GfxRect){ TU_ILHA_X + (TU_ESP_X - TU_ILHA_X) * p, TU_ILHA_Y + (TU_ESP_Y - TU_ILHA_Y) * p,
                    TU_ILHA_W + (TU_ESP_W - TU_ILHA_W) * p, TU_ILHA_H + (TU_ESP_H - TU_ILHA_H) * p };
}
static inline float espRaio(float p) { return TU_ILHA_H * .5f + (TU_RAIO - TU_ILHA_H * .5f) * p; }

#define REF_AMIGOS_MAX 32
static struct {
  char pessoa[TRAVA_PESSOA_MAX];
  char nome[64];
  char avatar[512];
} refAmigos[REF_AMIGOS_MAX];
static int nRefAmigos;

static void serieDe(const char *s, char *d, size_t tam) {
  size_t k = 0;
  d[0] = 0;
  if (!s) return;
  while (s[k] && s[k] != ':' && k + 1 < tam) { d[k] = s[k]; k++; }
  d[k] = 0;
}

static int teclaOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE; }
static int teclaVolta(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  return k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
         e->key.keysym.scancode == (SDL_Scancode)NV_SCANCODE_BACK;
}

static int ativoInfantil(void) {
  const TravaPerfil *p = trava_perfil_indice(trava_perfil_ativo());
  return perfil_infantil_ativo() || (p && p->infantil);
}

// ================================================================ dados

int travaui_disponivel(void) {
  return !ativoInfantil() && (trava_n_perfis() >= 2 || socialvis_n_amigos() >= 1);
}

int travaui_tem_trava(const char *imdb) {
  return trava_da_serie(imdb, trava_perfil_ativo(), NULL, 0) > 0;
}

static int nEpsCat(void *ctx, int temporada) {
  int i, n, k = 0, ic = (int)(intptr_t)ctx;
  if (ic < 0) return 0;
  n = cat_n_episodios(ic);
  for (i = 0; i < n; i++) {
    const CatEp *ep = cat_episodio(ic, i);
    if (ep && ep->temporada == temporada && ep->episodio > k) k = ep->episodio;
  }
  return k;
}

static const char *membroAmigoNome(const TravaMembro *m) {
  int si;
  if (!m) return NULL;
#ifndef NV_TRAVA_STUBS_TESTE
  if (m->nome[0]) return m->nome;
#endif
  si = socialvis_amigo_indice(m->pessoa);
  if (si >= 0) {
    const SvAmigo *a = socialvis_amigo(si);
    if (a && a->apelido[0]) return a->apelido;
    if (a && a->nome[0]) return a->nome;
  }
  return m->pessoa[0] ? m->pessoa : NULL;
}

static const char *membroAmigoAvatar(const TravaMembro *m) {
  int si;
  if (!m) return "";
#ifndef NV_TRAVA_STUBS_TESTE
  if (m->avatar[0]) return m->avatar;
#endif
  si = socialvis_amigo_indice(m->pessoa);
  if (si >= 0) {
    const SvAmigo *a = socialvis_amigo(si);
    if (a && a->avatar[0]) return a->avatar;
  }
  return "";
}

static int refAmigo(const TravaMembro *m) {
  int i, slot = -1;
  const char *nome, *av;
  if (!m || !m->pessoa[0]) return 0;
  nome = membroAmigoNome(m);
  av = membroAmigoAvatar(m);
  for (i = 0; i < nRefAmigos; i++) {
    if (!strcmp(refAmigos[i].pessoa, m->pessoa)) {
      if (nome && nome[0]) snprintf(refAmigos[i].nome, sizeof refAmigos[0].nome, "%s", nome);
      if (av && av[0]) snprintf(refAmigos[i].avatar, sizeof refAmigos[0].avatar, "%s", av);
      return -1 - i;
    }
  }
  if (nRefAmigos < REF_AMIGOS_MAX) slot = nRefAmigos++;
  else {
    memmove(&refAmigos[0], &refAmigos[1], sizeof refAmigos[0] * (REF_AMIGOS_MAX - 1));
    slot = REF_AMIGOS_MAX - 1;
  }
  snprintf(refAmigos[slot].pessoa, sizeof refAmigos[0].pessoa, "%s", m->pessoa);
  snprintf(refAmigos[slot].nome, sizeof refAmigos[0].nome, "%s", nome ? nome : m->pessoa);
  snprintf(refAmigos[slot].avatar, sizeof refAmigos[0].avatar, "%s", av ? av : "");
  return -1 - slot;
}

static int identidadeMudou(void) {
  unsigned atual = trava_identidade_geracao();
  if (autorizacaoGeracao == atual) return 0;
  autorizacaoGeracao = atual;
  nLiberados = 0;
  return 1;
}

static int liberado(const char *s, int t, int e) {
  int i;
  identidadeMudou();
  for (i = 0; i < nLiberados; i++)
    if (liberados[i].t == t && liberados[i].e == e && !strcmp(liberados[i].serie, s)) return 1;
  return 0;
}
static void liberar(const char *s, int t, int e) {
  if (liberado(s, t, e)) return;
  if (nLiberados == 16) { memmove(&liberados[0], &liberados[1], sizeof liberados[0] * 15); nLiberados--; }
  snprintf(liberados[nLiberados].serie, sizeof liberados[0].serie, "%s", s);
  liberados[nLiberados].t = t; liberados[nLiberados].e = e;
  nLiberados++;
}

// O pedido na conta não é uma autorização. A resposta deve vir da mesma
// trava e identificar tanto o membro ativo quanto o episódio. A regra de
// licença de amigos e do player (F10) continua no fluxo próprio.
static int membroDaConta(const Trava *tv, int eu) {
  if (!tv || tv->local || eu < 0 || eu >= tv->n || tv->m[eu].estado != TRAVA_DENTRO ||
      tv->m[eu].perfil != trava_perfil_ativo() || !tv->m[eu].pessoa[0] ||
      ativoInfantil() || trava_tem_amigo(tv)) return 0;
  char pessoa[TRAVA_PESSOA_MAX];
  trava_pessoa_do_perfil(trava_perfil_ativo(), pessoa, sizeof pessoa);
  return pessoa[0] && !strcmp(tv->m[eu].pessoa, pessoa);
}

static int licencaDaConta(const Trava *tv, int eu, int t, int e) {
  if (!tv || tv->nLic < 1 || !membroDaConta(tv, eu)) return 0;
  char ep[32];
  const TravaLicenca *lic = NULL;
  snprintf(ep, sizeof ep, "T%dE%d", t, e);
  for (int k = 0; k < tv->nLic && k < TRAVA_LICENCAS; ++k) {
    const TravaLicenca *l = &tv->lic[k];
    if (strcmp(l->de, tv->m[eu].pessoa) || strcmp(l->ep, ep)) continue;
    if (lic) return 0; // resposta ambígua não concede licença
    lic = l;
  }
  if (!lic || lic->resposta == 0) return 0;
  if (!lic->geracaoServidor || lic->geracaoServidor != trava_identidade_geracao()) return -1;
  for (int i = 0; i < trava_fila_n(); ++i) {
    TravaOp op;
    if (!trava_fila_ver(i, &op) || !strcmp(op.id, tv->id)) return -1;
  }
  // O prazo só vale para a pendência devolvida pelo serviço, na mesma
  // sessão, sem PIN. Uma resposta explícita tampouco dispensa o PIN.
  if (tv->pin && lic->resposta == -1) return -1;
  return trava_licenca_ativa(tv, lic->de, t, e, 0);
}

// No fecho acionado por Pedir licença, a fila já tem a operação. O
// fantasma conserva a pergunta do quadro anterior até o fim da saída.
static int estadoVisualLicenca(const Trava *tv, int eu) {
  if (esp.fantasma && licPedidaEsp) return 0;
  return licencaDaConta(tv, eu, espT, espE);
}

static int autorizadoNaConta(const Trava *tv, int eu, int t, int e) {
  return tv && !tv->pin && licencaDaConta(tv, eu, t, e) == 1 && !juntos_no_player() &&
         !juntos_trava_bloqueado(NULL, 0, NULL, NULL, NULL, 0);
}

int travaui_segura(const char *imdb, int idxCat, int t, int e, int *perfis, int *n) {
  char s[24];
  int ix[TRAVA_MAX], ni, i, k, tot = 0, ativo = trava_perfil_ativo();
  if (n) *n = 0;
  serieDe(imdb, s, sizeof s);
  if (!s[0] || t <= 0 || e <= 0) return 0;
  ni = trava_da_serie(s, ativo, ix, TRAVA_MAX);
  if (!ni || liberado(s, t, e)) return 0;
  // O LIMITE EFETIVO e o mais restritivo entre as travas da serie (plano 5.5).
  for (i = 0; i < ni; i++) {
    const Trava *tv = trava_i(ix[i]);
    int quem[TRAVA_MEMBROS], nq = 0, eu = trava_membro_do_perfil(tv, ativo);
    if (trava_liberado(tv, eu, t, e, vistoep_estado(s, t, e) == 1, nEpsCat,
                       (void *)(intptr_t)idxCat, quem, &nq) || autorizadoNaConta(tv, eu, t, e)) continue;
    for (k = 0; k < nq; k++) {
      int p = tv->m[quem[k]].perfil > 0 ? tv->m[quem[k]].perfil : refAmigo(&tv->m[quem[k]]);
      int j, dup = 0;
      for (j = 0; perfis && j < tot && j < TRAVA_MEMBROS; j++) if (perfis[j] == p) dup = 1;
      if (dup) continue;
      if (perfis && tot < TRAVA_MEMBROS) perfis[tot] = p;
      tot++;
    }
    if (!perfis && !tot) tot = 1;
  }
  if (n) *n = tot < TRAVA_MEMBROS ? tot : TRAVA_MEMBROS;
  return tot > 0;
}

static int sincronizarIdentidade(void) {
  unsigned atual = trava_identidade_geracao();
  int m = identidadeMudou();
  if (!m && uiAutorizacaoGeracao == atual) return 0;
  uiAutorizacaoGeracao = atual;
  // Nunca prolongar a Pergunta, a fila ou um destino do perfil anterior.
  memset(&esp, 0, sizeof esp);
  folhaCriacao = (F07Folha){0};
  memset(pinDigitado, 0, sizeof pinDigitado);
  anim = 0.f;
  pinPos = libTem = pediuPessoas = nAlcancou = 0;
  retomarIdx = -1;
  foraIdx = -1;
  ultimoLibIdx = -1;
  pedJuntos = 0;
  pediuNovaTrava = 0;
  pinAlvo = PIN_ALVO_NADA;
  pinDesbloqueado = 0;
  nRefAmigos = 0;
  return 1;
}

static const char *nomeDoPerfil(int indice) {
  if (indice < 0) {
    int slot = -1 - indice;
    if (slot >= 0 && slot < nRefAmigos && refAmigos[slot].nome[0])
      return refAmigos[slot].nome;
    return i18n("Amigo");
  }
  { const TravaPerfil *p = trava_perfil_indice(indice);
    return p && p->nome[0] ? p->nome : i18n("Perfil"); }
}
static const char *nomeIdx(void *ctx, int i) {
  const int *v = (const int *)ctx;
  return nomeDoPerfil(v[i]);
}

void travaui_esperando(const int *perfis, int n, char *dst, size_t tam) {
  int ord[TRAVA_MEMBROS], i;
  for (i = 0; i < n && i < TRAVA_MEMBROS; i++) ord[i] = i;
  trava_esperando_texto(ord, n, nomeIdx, (void *)perfis, dst, (unsigned)tam);
}

static unsigned tuMisturaTok(unsigned c0, unsigned c1, float k);
static void rostoPerfilEm(GfxRect r, int indice, float a, int relogio) {
  if (indice < 0) {
    int slot = -1 - indice;
    const char *av = (slot >= 0 && slot < nRefAmigos) ? refAmigos[slot].avatar : "";
    const char *nm = (slot >= 0 && slot < nRefAmigos && refAmigos[slot].nome[0]) ? refAmigos[slot].nome : "?";
    const char *id = (slot >= 0 && slot < nRefAmigos && refAmigos[slot].pessoa[0]) ? refAmigos[slot].pessoa : "amigo";
    rec_avatar_estilo(r, av, nm, id, a, r.w >= 70.0f ? -1 : TXT_ILHA_INICIAL);
    return;
  }
  { const TravaPerfil *p = trava_perfil_indice(indice);
    char id[24];
    // O perfil local sem foto conserva a cor escolhida também na Ilha,
    // no grupo sobreposto e na confirmação de PIN.
    unsigned cor;
    if (p && strlen(p->cor) == 7 && p->cor[0] == '#' &&
        strspn(p->cor + 1, "0123456789abcdefABCDEF") == 6 && sscanf(p->cor + 1, "%6x", &cor) == 1) {
      cor = (cor << 8) | 255u;
      if (relogio) cor = tuMisturaTok(NV_C_GLASS_ISLAND, cor, GFX_TOK_A(NV_C_GLASS_FG_55));
      pessoas_avatar(r, p->avatar, p->nome, cor, relogio ? TU_TXT_CAPTION :
                     r.w <= NV_SP_COLUMNS ? TU_TXT_14B : r.w >= 96.f ? TU_TXT_DISPLAY : r.w >= 60.f ? TU_TXT_TITLE : TU_TXT_BODY_L, a);
      return;
    }
    snprintf(id, sizeof id, "perfil:%d", indice);
    rec_avatar_estilo(r, p ? p->avatar : "", p ? p->nome : "?", id, a,
                      r.w >= 70.0f ? -1 : TXT_ILHA_INICIAL); }
}

static void rostoPerfil(GfxRect r, int indice, float a) {
  rostoPerfilEm(r, indice, a, 0);
}

void travaui_rostos(float x, float y, float d, const int *perfis, int n, float a) {
  int i;
  for (i = n - 1; i >= 0; i--) {
    GfxRect r = { x + (float)i * d * 0.72f, y, d, d };
    // O aro escuro separa um rosto do outro na sobreposicao.
    gfx_cor((GfxRect){ r.x - 3.0f, r.y - 3.0f, d + 6.0f, d + 6.0f }, 0.5f, .055f, .059f, .071f, a);
    rostoPerfil(r, perfis[i], a);
  }
}

int travaui_chip_texto(const char *imdb, char *dst, size_t tam,
                       int *perfis, int *nPerfis) {
  char s[24];
  int ix[TRAVA_MAX], ni, i, k, tot = 0, juntos = 1, ativo = trava_perfil_ativo();
  if (dst && tam > 0) dst[0] = 0;
  if (nPerfis) *nPerfis = 0;
  serieDe(imdb, s, sizeof s);
  if (!s[0]) return 0;
  ni = trava_da_serie(s, ativo, ix, TRAVA_MAX);
  if (ni <= 0) return 0;
  for (i = 0; i < ni; i++) {
    const Trava *tv = trava_i(ix[i]);
    if (!tv) continue;
    if (tv->modo != TRAVA_JUNTOS) juntos = 0;
    for (k = 0; k < tv->n; k++) {
      int p, j, dup = 0;
      if (tv->m[k].estado != TRAVA_DENTRO) continue;
      p = tv->m[k].perfil > 0 ? tv->m[k].perfil : refAmigo(&tv->m[k]);
      for (j = 0; perfis && j < tot && j < TRAVA_MEMBROS; j++) if (perfis[j] == p) dup = 1;
      if (dup) continue;
      if (perfis && tot < TRAVA_MEMBROS) perfis[tot] = p;
      if (tot < TRAVA_MEMBROS) tot++;
    }
  }
  if (nPerfis) *nPerfis = tot;
  if (dst && tam > 0)
    snprintf(dst, tam, "%s",
             i18n(juntos ? "Travada · Assistir Juntos" : "Travada · Sem passar na frente"));
  return 1;
}

// ================================================================ abrir

static void lerSerie(const CatItem *ci) {
  serieDe(ci ? ci->imdb : "", serie, sizeof serie);
  snprintf(titulo, sizeof titulo, "%s", ci ? ci->titulo : "");
  snprintf(poster, sizeof poster, "%s", ci ? ci->poster : "");
  snprintf(arte, sizeof arte, "%s", ci && ci->backdrop[0] ? ci->backdrop : (ci ? ci->poster : ""));
}

static int ultTela;               // ultimo modal aberto (o fantasma do fecho dos modais)
static void comecar(int qual) {
  if (tela != qual) ponteiro_ocultar();
  tela = qual;
  ultTela = qual;
  if (qual == TU_CRIAR) {
    // T1: reabrir durante a volta parte da escala e opacidade já na tela.
    f07_folha_ir(&folhaCriacao, 1, ajustes_animacoes_reduzidas());
    anim = folhaCriacao.v;
  } else folhaCriacao = (F07Folha){0};
  // A Pergunta S-05 ganha relogio proprio; qualquer outra tela corta o fantasma.
  if (qual == TU_ESPERA) espAbrir(&esp, ajustes_animacoes_reduzidas());
  else {
    memset(&esp, 0, sizeof esp);
    espModoF10 = 0;
    espF10Dono[0] = 0;
  }
  linha = R_PESSOAS; coluna = 0;
  troca = 0.0f;
  confirmarApagar = confirmarSair = 0;
  pinAlvo = PIN_ALVO_NADA;
  pinEstado = PIN_NADA;
  pinDesbloqueado = 0;
  aviso[0] = 0;
  memset(focoAnim, 0, sizeof focoAnim);
}

static int slotDoAtivo(void) {
  int i;
  for (i = 0; i < trava_n_perfis(); i++)
    if (trava_perfil(i)->indice == trava_perfil_ativo()) return i;
  return 0;
}

static void carregarAmigosModal(const Trava *tv) {
  int i, k, n;
  nModalAmigos = 0;
  memset(modalAmigos, 0, sizeof modalAmigos);
  memset(selAmigos, 0, sizeof selAmigos);
  if (ativoInfantil()) return;
  if (tv) {
    for (k = 0; k < tv->n && nModalAmigos < TU_AMIGOS_MAX; k++) {
      const TravaMembro *m = &tv->m[k];
      const char *nm, *av;
      int si;
      if (m->perfil != 0 || m->estado == TRAVA_SAIU || !m->pessoa[0]) continue;
      nm = membroAmigoNome(m);
      av = membroAmigoAvatar(m);
      si = socialvis_amigo_indice(m->pessoa);
      snprintf(modalAmigos[nModalAmigos].id, sizeof modalAmigos[0].id, "%s", m->pessoa);
      snprintf(modalAmigos[nModalAmigos].nome, sizeof modalAmigos[0].nome, "%s",
               nm && nm[0] ? nm : m->pessoa);
      snprintf(modalAmigos[nModalAmigos].avatar, sizeof modalAmigos[0].avatar, "%s", av ? av : "");
      modalAmigos[nModalAmigos].agora = si >= 0 && socialvis_amigo(si) ? socialvis_amigo(si)->agora : 0;
      modalAmigos[nModalAmigos].convidado = m->estado == TRAVA_CONVIDADO;
      modalAmigos[nModalAmigos].t = m->t;
      modalAmigos[nModalAmigos].e = m->e;
      selAmigos[nModalAmigos] = 1;
      nModalAmigos++;
    }
  }
  n = socialvis_n_amigos();
  for (i = 0; i < n && nModalAmigos < TU_AMIGOS_MAX; i++) {
    const SvAmigo *a = socialvis_amigo(i);
    int dup = 0, j;
    if (!a || !a->id[0]) continue;
    for (j = 0; j < nModalAmigos; j++) if (!strcmp(modalAmigos[j].id, a->id)) dup = 1;
    if (dup) continue;
    snprintf(modalAmigos[nModalAmigos].id, sizeof modalAmigos[0].id, "%s", a->id);
    snprintf(modalAmigos[nModalAmigos].nome, sizeof modalAmigos[0].nome, "%s",
             a->apelido[0] ? a->apelido : (a->nome[0] ? a->nome : a->id));
    snprintf(modalAmigos[nModalAmigos].avatar, sizeof modalAmigos[0].avatar, "%s", a->avatar);
    modalAmigos[nModalAmigos].agora = a->agora;
    for (int j = 0; j < a->nTit && j < SV_TIT_MAX; ++j) {
      const SvEvento *ev = &a->tit[j];
      if (ev->acao != SV_FIM || strcmp(ev->imdb, serie) || ev->temporada < 1 || ev->episodio < 1) continue;
      modalAmigos[nModalAmigos].t = ev->temporada;
      modalAmigos[nModalAmigos].e = ev->episodio;
      break;
    }
    nModalAmigos++;
  }
}

static int temAmigoSel(void) {
  int i;
  for (i = 0; i < nModalAmigos; i++) if (selAmigos[i]) return 1;
  return 0;
}

static void carregarDaTrava(const Trava *t) {
  int i;
  memset(sel, 0, sizeof sel);
  for (i = 0; i < trava_n_perfis(); i++)
    sel[i] = trava_membro_do_perfil(t, trava_perfil(i)->indice) >= 0 &&
             t->m[trava_membro_do_perfil(t, trava_perfil(i)->indice)].estado == TRAVA_DENTRO;
  carregarAmigosModal(t);
  escModo = temAmigoSel() ? TRAVA_SEPARADOS : t->modo;
  escPin = temAmigoSel() ? 0 : t->pin;
  snprintf(idTrava, sizeof idTrava, "%s", t->id);
  snprintf(serie, sizeof serie, "%s", t->serie);
  snprintf(titulo, sizeof titulo, "%s", t->titulo);
  if (t->poster[0]) snprintf(poster, sizeof poster, "%s", t->poster);
}

int travaui_abrir(const CatItem *ci, int idxCat) {
  int ix[1];
  if (!ci || !travaui_disponivel() || ativoInfantil()) return 0;
  if (sincronizarIdentidade()) fechar();
  lerSerie(ci);
  if (!serie[0]) return 0;
  idx = idxCat;
  travarede_posicao_local(serie);
  if (trava_da_serie(serie, trava_perfil_ativo(), ix, 1)) {
    comecar(TU_GERENCIAR);
    carregarDaTrava(trava_i(ix[0]));
    if (arte[0] == 0) snprintf(arte, sizeof arte, "%s", poster);
  } else {
    comecar(TU_CRIAR);
    memset(sel, 0, sizeof sel);
    carregarAmigosModal(NULL);
    linha = trava_n_perfis() ? R_PESSOAS : nModalAmigos ? R_AMIGOS : R_MODO;
    focoAnim[linha][0] = 1.f;
    idTrava[0] = 0;
    escModo = TRAVA_SEPARADOS;
    escPin = 0;
  }
  if (trava_n_perfis() > 0) sel[slotDoAtivo()] = 1;
  travarede_atualizar_ja();
  printf("[trava] modal %s: %s\n", tela == TU_CRIAR ? "travar" : "gerenciar", serie);
  return 1;
}

int travaui_abrir_gerenciar(const char *id) {
  const Trava *t;
  if (ativoInfantil()) return 0;
  if (sincronizarIdentidade()) fechar();
  t = trava_por_id(id);
  if (!t) return 0;
  idx = cat_indice_por_imdb(t->serie);
  if (idx >= 0) lerSerie(cat_item(idx));
  else { arte[0] = 0; poster[0] = 0; }
  comecar(TU_GERENCIAR);
  carregarDaTrava(t);
  if (!arte[0]) snprintf(arte, sizeof arte, "%s", t->poster);
  if (trava_n_perfis() > 0) sel[slotDoAtivo()] = 1;
  travarede_atualizar_ja();
  return 1;
}

static int algumComPin(const int *perfis, int n) {
  int i;
  for (i = 0; i < n; i++) {
    const TravaPerfil *p = trava_perfil_indice(perfis[i]);
    if (p && p->temPin) return 1;
  }
  return 0;
}

// A política vem da trava. A lista de perfis apenas indica para quem é
// possível conferir o PIN e pode não ter chegado junto com a trava.
static int exigePinSerie(void) {
  int ix[TRAVA_MAX], n = trava_da_serie(serie, trava_perfil_ativo(), ix, TRAVA_MAX);
  for (int i = 0; i < n; i++) {
    const Trava *tv = trava_i(ix[i]);
    if (tv && tv->pin) return 1;
  }
  return 0;
}

// Os outros membros (de todas as travas da serie) que TEM PIN: qualquer um
// deles vale para "Assistir mesmo assim" (decisao do dono).
static int membrosComPin(int *out, int max) {
  int ix[TRAVA_MAX], ni = trava_da_serie(serie, trava_perfil_ativo(), ix, TRAVA_MAX), i, k, n = 0;
  if (!trava_perfil_indice(trava_perfil_ativo())) return 0;
  for (i = 0; i < ni; i++) {
    const Trava *t = trava_i(ix[i]);
    if (!t->pin || trava_tem_amigo(t)) continue;
    if ((confirmarSair || confirmarApagar) && strcmp(t->id, idTrava)) continue;
    for (k = 0; k < t->n; k++) {
      int p = t->m[k].perfil, j, dup = 0;
      const TravaPerfil *tp = trava_perfil_indice(p);
      if (p == trava_perfil_ativo() || !tp || !tp->temPin || t->m[k].estado != TRAVA_DENTRO) continue;
      for (j = 0; j < n; j++) if (out[j] == p) dup = 1;
      if (!dup && n < max) out[n++] = p;
    }
  }
  return n;
}

// Se a lista de membros mudou enquanto o servidor conferia o PIN, a
// resposta pertence à lista antiga. Não aplicar ao novo conjunto.
static int pinMembrosAtuais(void) {
  const Trava *tv = trava_por_id(idTrava);
  int ativo = trava_perfil_ativo(), eu = trava_membro_do_perfil(tv, ativo);
  if (!tv || strcmp(tv->serie, serie) || eu < 0 || tv->m[eu].estado != TRAVA_DENTRO) return 0;
  int membros[TRAVA_MEMBROS], n = membrosComPin(membros, TRAVA_MEMBROS);
  return n > 0 && n == nPinMembros && !memcmp(membros, pinMembros, n * sizeof membros[0]);
}

int travaui_abrir_espera(int idxCat, int t, int e) {
  const CatItem *ci = cat_item(idxCat);
  int ix[TRAVA_MAX], ni, i;
  const Trava *escolhida = NULL;
  if (!ci) return 0;
  if (sincronizarIdentidade()) fechar();
  lerSerie(ci);
  idx = idxCat;
  if (!travaui_segura(serie, idxCat, t, e, espQuem, &espN)) return 0;
  espT = t; espE = e;
  ultimoLibIdx = -1;
  licPedidaEsp = 0;
  espFeedback[0] = 0;
  espTemAmigo = 0;
  ni = trava_da_serie(serie, trava_perfil_ativo(), ix, TRAVA_MAX);
  for (i = 0; i < ni; i++) {
    const Trava *tv = trava_i(ix[i]);
    int eu = trava_membro_do_perfil(tv, trava_perfil_ativo());
    if (!tv || autorizadoNaConta(tv, eu, t, e)) continue;
    if (!trava_liberado(tv, eu, t, e, vistoep_estado(serie, t, e) == 1,
                        nEpsCat, (void *)(intptr_t)idxCat, NULL, NULL)) {
      if (!escolhida) escolhida = tv;
      if (trava_tem_amigo(tv)) { escolhida = tv; espTemAmigo = 1; break; }
    }
  }
  if (!escolhida && ni > 0) escolhida = trava_i(ix[0]);
  snprintf(espImdb, sizeof espImdb, "%s", ci->imdb);
  espCiclo = detail_aberto() && detail_indice() == idxCat ? detail_ciclo() : 0;
  espComPin = exigePinSerie();
  espPedeLicenca = membroDaConta(escolhida, trava_membro_do_perfil(escolhida, trava_perfil_ativo()));
  comecar(TU_ESPERA);
  linha = R_ACOES; coluna = 0;
  pinEstado = PIN_NADA;
  pinAlvo = PIN_ALVO_NADA;
  espModoF10 = 0;
  espF10Dono[0] = 0;
  if (juntos_no_player()) {
    const char *dn = espN > 0 ? nomeDoPerfil(espQuem[0]) : "";
    snprintf(espF10Dono, sizeof espF10Dono, "%s", dn ? dn : "");
    juntos_sair_por_trava(serie, t, e, espF10Dono);
    espModoF10 = 1;
  } else {
    char tbImdb[24], tbDono[64];
    int tbT = 0, tbE = 0;
    if (juntos_trava_bloqueado(tbImdb, sizeof tbImdb, &tbT, &tbE, tbDono, sizeof tbDono) &&
        !strcmp(tbImdb, serie) && tbT == t && tbE == e) {
      snprintf(espF10Dono, sizeof espF10Dono, "%s",
               tbDono[0] ? tbDono : (espN > 0 ? nomeDoPerfil(espQuem[0]) : ""));
      espModoF10 = 1;
    }
  }
  if (escolhida) snprintf(idTrava, sizeof idTrava, "%s", escolhida->id);
  else idTrava[0] = 0;
  if (espTemAmigo) travarede_atualizar_ja();
  printf("[trava] espera: %s T%dE%d (%d membros faltam)\n", serie, t, e, espN);
  return 1;
}

int travaui_abrir_espera_ep(int idxCat, int t, int e) {
  if (t <= 0 || e <= 0) return 0;
  return travaui_abrir_espera(idxCat, t, e);
}

int travaui_segurar_detalhe_em(int t, int e) {
  int i = detail_aberto() ? detail_indice() : -1;
  const CatItem *ci = cat_item(i);
  if (i < 0 || !ci || strcmp(ci->tipo, "series") || t <= 0 || e <= 0) return 0;
  if (!travaui_segura(ci->imdb, i, t, e, NULL, NULL)) return 0;
  return travaui_abrir_espera(i, t, e);
}

int travaui_segurar_detalhe(void) {
  int t = 0, e = 0;
  if (!detail_aberto() || !detail_ep_foco(&t, &e)) return 0;
  return travaui_segurar_detalhe_em(t, e);
}

int travaui_proximo_segura(const char *imdb, int idxCat, int t, int e) {
  int quem[TRAVA_MEMBROS], n = 0;
  if (!travaui_segura(imdb, idxCat, t, e, quem, &n)) return 0;
  memcpy(alcancouPerfis, quem, sizeof(int) * (size_t)n);
  nAlcancou = n; alcT = t; alcE = e;
  serieDe(imdb, alcSerie, sizeof alcSerie);
  return 1;
}

int travaui_pediu_reproduzir(int *alvo, int *t, int *e) {
  if (sincronizarIdentidade()) fechar();
  if (retomarIdx < 0) return 0;
  *alvo = retomarIdx; *t = retomarT; *e = retomarE;
  retomarIdx = -1;
  return 1;
}

int travaui_pediu_reproduzir_fora(int *alvo, int *t, int *e) {
  if (sincronizarIdentidade()) fechar();
  if (foraIdx < 0) return 0;
  if (alvo) *alvo = foraIdx;
  if (t) *t = foraT;
  if (e) *e = foraE;
  foraIdx = -1;
  return 1;
}

int travaui_ultimo_liberado(int *alvo, int *t, int *e) {
  if (sincronizarIdentidade()) fechar();
  if (ultimoLibIdx < 0) return 0;
  if (alvo) *alvo = ultimoLibIdx;
  if (t) *t = ultimoLibT;
  if (e) *e = ultimoLibE;
  ultimoLibIdx = -1;
  return 1;
}

int travaui_pediu_juntos(char *imdb, size_t ni, int *t, int *e,
                         char amigos[][96], int *nAmigos) {
  int i;
  if (sincronizarIdentidade()) fechar();
  if (!pedJuntos) return 0;
  if (imdb && ni > 0) snprintf(imdb, ni, "%s", pedJuntosImdb);
  if (t) *t = pedJuntosT;
  if (e) *e = pedJuntosE;
  if (nAmigos) *nAmigos = pedJuntosN;
  for (i = 0; amigos && i < pedJuntosN; i++)
    snprintf(amigos[i], 96, "%s", pedJuntosAmigos[i]);
  pedJuntos = 0;
  return 1;
}

int travaui_pediu_nova_trava(void) {
  if (sincronizarIdentidade()) fechar();
  if (!pediuNovaTrava) return 0;
  pediuNovaTrava = 0;
  return 1;
}

void travaui_ao_liberar(TravaLiberarFn fn, void *ctx) {
  liberarCb = fn;
  liberarCtx = ctx;
}

int travaui_aberta(void) { return tela != TU_NADA; }

int travaui_pin_ativo(void) { return tela != TU_NADA && pinEstado != PIN_NADA; }

static void fecharAgora(void) {
  if (tela) ponteiro_ocultar();
  if (tela == TU_CRIAR) {
    f07_folha_ir(&folhaCriacao, 0, ajustes_animacoes_reduzidas());
    memset(focoAnim, 0, sizeof focoAnim);
  }
  memset(pinDigitado, 0, sizeof pinDigitado);
  pinPos = 0;
  tela = TU_NADA;
  pinEstado = PIN_NADA;
  pinAlvo = PIN_ALVO_NADA;
  pinDesbloqueado = 0;
  confirmarApagar = confirmarSair = 0;
}

// Fecho IMEDIATO para a logica (travaui_aberta() cai na hora) — a Pergunta
// ainda desce em 180 ms x g0 como fantasma, sem capturar nada.
static void fechar(void) {
  if (tela == TU_ESPERA && esp.vivo && !esp.fechando) {
    espComecarFecho(&esp);
    esp.fantasma = 1;
  }
  fecharAgora();
}

// Back / toque fora na Pergunta: o fecho roda COM a tela ainda dona do input
// (travaui_aberta() = 1), que e descartado em todo o fecho e no quadro final.
static void fecharAnimado(void) {
  if (tela != TU_ESPERA || !esp.vivo) { fechar(); return; }
  if (esp.fechando) return;
  ponteiro_ocultar();
  pinEstado = PIN_NADA;
  pinAlvo = PIN_ALVO_NADA;
  espComecarFecho(&esp);
  esp.fantasma = 0;
  if (esp.durF < 1.0f) {
    esp.vivo = 0; esp.fechando = 0;
    fecharAgora();
    espModoF10 = 0;
    espF10Dono[0] = 0;
  }
}

int travaui_transicao_ativa(void) { return esp.vivo && esp.fechando; }
// A Pergunta S-05 (aberta, abrindo ou fechando) leva o RELOGIO da Ilha com ela: a Ilha de
// repouso fica coberta para existir um relogio so, da Ilha ate a linha de topo.
int travaui_cobre_ilha(void) {
  return esp.vivo && (espModoF10 || (pinEstado == PIN_NADA && !confirmarSair));
}

int travaui_foco_espera(void) {
  return esp.vivo && esp.mFeito && (!esp.fechando || esp.tf < esp.durF * .5f);
}

int travaui_foco_origem(void) {
  return esp.vivo && !espModoF10 && pinEstado == PIN_NADA && !confirmarSair && !travaui_foco_espera();
}

float travaui_progresso_espera(void) {
  return esp.vivo && !espModoF10 && pinEstado == PIN_NADA && !confirmarSair ? espVisual(&esp).veu : 0.f;
}

// ================================================================ acoes

static int nPerfisSel(int *out) {
  int i, n = 0;
  for (i = 0; i < trava_n_perfis(); i++)
    if (sel[i] && trava_perfil(i)->indice != trava_perfil_ativo()) out[n++] = trava_perfil(i)->indice;
  return n;
}

static int nAmigosSel(const char **ids, const char **nomes) {
  int i, n = 0;
  for (i = 0; i < nModalAmigos; i++) {
    if (!selAmigos[i]) continue;
    if (ids && n < TRAVA_MEMBROS) ids[n] = modalAmigos[i].id;
    if (nomes && n < TRAVA_MEMBROS) nomes[n] = modalAmigos[i].nome;
    n++;
  }
  return n;
}

static int totalMembrosSel(void) {
  int ps[TRAVA_PERFIS_MAX];
  int np = nPerfisSel(ps), na = nAmigosSel(NULL, NULL);
  return (trava_n_perfis() > 0 ? 1 : 0) + np + na;
}

static int pinVisivel(void) {
  int ps[TRAVA_PERFIS_MAX], n = nPerfisSel(ps);
  return !temAmigoSel() && algumComPin(ps, n);
}

static int amigosOnlineDaTrava(const Trava *tv, char out[][96], int max) {
  int k, n = 0;
  if (!tv) return 0;
  for (k = 0; k < tv->n; k++) {
    int si, j, dup = 0;
    const SvAmigo *a;
    if (tv->m[k].perfil != 0 || tv->m[k].estado != TRAVA_DENTRO || !tv->m[k].pessoa[0]) continue;
    si = socialvis_amigo_indice(tv->m[k].pessoa);
    a = si >= 0 ? socialvis_amigo(si) : NULL;
    if (!a || !a->agora) continue;
    for (j = 0; j < k; j++)
      if (tv->m[j].perfil == 0 && tv->m[j].estado == TRAVA_DENTRO && !strcmp(tv->m[j].pessoa, tv->m[k].pessoa))
        dup = 1;
    if (dup) continue;
    if (out && n < max) snprintf(out[n], 96, "%s", tv->m[k].pessoa);
    if (!out || n < max) n++;
  }
  return n;
}

static int amigosOnlineEspN(char out[][96], int max) {
  const Trava *tv = trava_por_id(idTrava);
  return amigosOnlineDaTrava(tv, out, max);
}

static int licencaStatusEsp(void) {
  const Trava *tv = trava_por_id(idTrava);
  char pessoa[TRAVA_PESSOA_MAX] = "";
  int eu;
  if (!tv || !espTemAmigo) return 1;
  eu = trava_membro_do_perfil(tv, trava_perfil_ativo());
  if (eu >= 0 && tv->m[eu].pessoa[0]) snprintf(pessoa, sizeof pessoa, "%s", tv->m[eu].pessoa);
  else trava_pessoa_do_perfil(trava_perfil_ativo(), pessoa, sizeof pessoa);
  return trava_licenca_ativa(tv, pessoa, espT, espE, (long long)time(NULL));
}

static int nAcoes(void) {
  if (tela == TU_CRIAR) return 1;              // Travar série. Back cancela.
  if (tela == TU_GERENCIAR) return 4;          // Salvar, Pausar, Desfazer, Sair. Back cancela.
  if (tela == TU_ESPERA) {
    if (espModoF10 || espPedeLicenca) return 3;
    if (!espTemAmigo) return ativoInfantil() ? 2 : 3;  // Assistir mesmo assim, [Gerenciar], Voltar
    { int temOnline = amigosOnlineEspN(NULL, 0) > 0;
      return 1 + (temOnline ? 1 : 0) + (ativoInfantil() ? 0 : 1) + 1; }
  }
  return 0;
}

static void confirmar(void) {
  int ps[TRAVA_PERFIS_MAX], np = nPerfisSel(ps);
  const char *amgIds[TRAVA_MEMBROS], *amgNomes[TRAVA_MEMBROS];
  int na = nAmigosSel(amgIds, amgNomes);
  int modoFinal = na > 0 ? TRAVA_SEPARADOS : escModo;
  int pinOk = na > 0 ? 0 : (pinVisivel() && escPin);
  int totOutros = np + na;
  if (ativoInfantil()) { fechar(); return; }
  if (totOutros < 1) { snprintf(aviso, sizeof aviso, "%s", i18n("Escolha pelo menos mais uma pessoa.")); return; }
  if (tela == TU_CRIAR) {
    int k = na > 0
      ? trava_criar_com_amigos(serie, titulo, poster, modoFinal, pinOk, ps, np, amgIds, amgNomes, na)
      : trava_criar(serie, titulo, poster, modoFinal, pinOk, ps, np);
    if (k < 0) { snprintf(aviso, sizeof aviso, "%s", i18n("Não deu para travar esta série.")); return; }
    travarede_posicao_local(serie);
    travarede_atualizar_ja();
    { char frase[200], nomes[160], forte[96];
      const char *primeiro = np > 0 ? nomeDoPerfil(ps[0]) : (na > 0 ? amgNomes[0] : "");
      const char *segundo = np > 1 ? nomeDoPerfil(ps[1]) : (np == 1 && na > 0 ? amgNomes[0] : (na > 1 ? amgNomes[1] : ""));
      if (totOutros == 1) snprintf(nomes, sizeof nomes, "%s", primeiro);
      else if (totOutros == 2) snprintf(nomes, sizeof nomes, i18n("%s e %s"), primeiro, segundo);
      else snprintf(nomes, sizeof nomes, i18n("%s e mais %d"), primeiro, totOutros - 1);
      snprintf(frase, sizeof frase, i18n("%s travada com %s"), ilha_forte(forte, sizeof forte, titulo), nomes);
      ilha_avisar("trava:criada", ILHA_ACENTO, "aj_lock", frase, 6000u, 0); }
  } else {
    const Trava *atual = trava_por_id(idTrava);
    if (na > 0 || (atual && trava_tem_amigo(atual)))
      trava_definir_membros_ext(idTrava, ps, np, amgIds, amgNomes, na);
    else
      trava_definir_membros(idTrava, ps, np);
    trava_definir_modo(idTrava, modoFinal);
    trava_definir_pin(idTrava, pinOk);
    ilha_avisar("trava:salva", ILHA_OK, "aj_lock", i18n("Trava atualizada"), 4000u, 0);
  }
  fechar();
}

// A resposta pertence à tentativa que copiou os quatro dígitos. Um Back
// seguido de outra abertura não pode trocar o PIN enquanto o fio o lê.
static int pinFio(void *u) {
  int *membros = u, r = 0, semRede = 0;
  for (int i = 1; i <= membros[0] && r != 1; i++) {
    int x = perfis_verificar_pin(membros[i], pin);
    if (x == 1) r = 1;
    else if (x < 0) semRede = 1;
  }
  free(membros);
  SDL_LockMutex(mtx);
  memset(pin, 0, sizeof pin);
  pinResposta = r == 1 ? 1 : semRede ? -1 : 0;
  pinFioVivo = 0;
  SDL_UnlockMutex(mtx);
  return 0;
}

static void conferirPin(void) {
  if (!mtx) mtx = SDL_CreateMutex();
  if (!mtx) { pinEstado = PIN_SEM_REDE; return; }
  int *membros = malloc((TRAVA_MEMBROS + 1) * sizeof *membros);
  if (!membros) { pinEstado = PIN_SEM_REDE; return; }
  membros[0] = membrosComPin(membros + 1, TRAVA_MEMBROS);
  SDL_LockMutex(mtx);
  if (pinFioVivo || membros[0] < 1) {
    SDL_UnlockMutex(mtx);
    free(membros);
    pinEstado = PIN_INDISPONIVEL;
    return;
  }
  nPinMembros = membros[0];
  memcpy(pinMembros, membros + 1, nPinMembros * sizeof pinMembros[0]);
  memcpy(pin, pinDigitado, sizeof pin);
  pinResposta = -2;
  pinFioVivo = 1;
  SDL_UnlockMutex(mtx);
  pinEstado = PIN_CONFERINDO;
  SDL_Thread *th = SDL_CreateThread(pinFio, "nv-trava-pin", membros);
  if (th) SDL_DetachThread(th);
  else {
    SDL_LockMutex(mtx);
    memset(pin, 0, sizeof pin);
    pinFioVivo = 0;
    SDL_UnlockMutex(mtx);
    free(membros);
    pinEstado = PIN_SEM_REDE;
  }
}

static void assistirMesmoAssim(void) {
  int alvo, t, e;
  if (sincronizarIdentidade()) { fechar(); return; }
  // ESPERA DE UMA PAGINA QUE JA NAO E ESTA (outra ficha abriu, ou a mesma em
  // outro ciclo): libera o episodio da trava, mas nenhum pedido sai para a
  // pagina de agora — ele tocaria o titulo errado.
  if (espCiclo && !player_aberto()) {
    const CatItem *ci = detail_aberto() ? cat_item(detail_indice()) : NULL;
    if (!ci || detail_ciclo() != espCiclo || strcmp(ci->imdb, espImdb)) {
      printf("[trava] assistir mesmo assim: a pagina mudou, nada toca (%s T%dE%d)\n", espImdb, espT, espE);
      fechar();
      return;
    }
  }
  alvo = idx; t = espT; e = espE;
  liberar(serie, t, e);
  printf("[trava] assistir mesmo assim: %s T%dE%d\n", serie, t, e);
  fechar();
  // Dentro do player retoma por travaui_pediu_reproduzir; fora do player,
  // registra callback/retomada com (idx, t, e) e a identidade da espera
  // (id, T/E, ciclo) para funcionar na pagina do titulo e fora dela.
  if (player_aberto()) { retomarIdx = alvo; retomarT = t; retomarE = e; }
  else if (liberarCb) liberarCb(alvo, t, e, liberarCtx);
  else {
    ultimoLibIdx = alvo; ultimoLibT = t; ultimoLibE = e;
    if (detail_aberto()) {
      snprintf(libImdb, sizeof libImdb, "%s", espImdb);
      libT = t; libE = e; libCiclo = espCiclo; libTem = 1;
      detail_pedir_reproduzir();
    } else { foraIdx = alvo; foraT = t; foraE = e; }
  }
}
int travaui_pediu_liberacao(char *imdb, size_t n, int *t, int *e, unsigned *ciclo) {
  if (sincronizarIdentidade()) fechar();
  int v = libTem;
  libTem = 0;
  if (!v) return 0;
  if (imdb && n) snprintf(imdb, n, "%s", libImdb);
  if (t) *t = libT;
  if (e) *e = libE;
  if (ciclo) *ciclo = libCiclo;
  return 1;
}

static void abrirPinPara(int destino) {
  ponteiro_ocultar();
  pinAlvo = destino;
  int membros[TRAVA_MEMBROS];
  pinEstado = membrosComPin(membros, TRAVA_MEMBROS) ? PIN_DIGITANDO : PIN_INDISPONIVEL;
  pinPos = 0;
  pinTecla = 4;
  memset(pinDigitado, 0, sizeof pinDigitado);
}

static void acao(int k) {
  if (tela == TU_CRIAR) {
    if (k == 0) confirmar(); else fechar();
  } else if (tela == TU_GERENCIAR) {
    const Trava *t;
    if (ativoInfantil()) { fechar(); return; }
    t = trava_por_id(idTrava);
    if (k == 0) confirmar();
    else if (k == 1 && t) {
      trava_definir_pausada(idTrava, !t->pausada);
      ilha_avisar("trava:pausa", ILHA_INFO, t->pausada ? "aj_pause" : "aj_play",
                  t->pausada ? i18n("Trava pausada") : i18n("Trava retomada"), 4000u, 0);
    } else if (k == 2) {
      // S-32: a confirmacao e uma folha propria (760 em (580,300)) com o foco
      // inicial em "Manter" — o OK que abriu nao desfaz nada.
      confirmarApagar = 1;
      coluna = 0;
      return;
    } else if (k == 3 && t && t->pin) {
      confirmarSair = 1;
      coluna = 0;
    } else if (k == 3 && t) {
      travarede_sair(idTrava);
      ilha_avisar("trava:saiu", ILHA_INFO, "aj_log-out", i18n("Você saiu da trava"), 4000u, 0);
      fechar();
    } else fechar();
  } else if (tela == TU_ESPERA) {
    // Uma sincronização pode ter ativado o PIN desde a abertura.
    if (exigePinSerie()) espComPin = 1;
    if (espModoF10) {
      /* P-23 (T41b): 1a acao segura "Pedir licenca a %s" NUNCA libera antes da resposta! */
      if (k == 0) {
        int licOk = (espTemAmigo && licencaStatusEsp() == 1) || juntos_trava_pode_reproduzir();
        if (f10_trava_license_allows_play(licPedidaEsp, licOk)) {
          juntos_trava_limpar();
          assistirMesmoAssim();
        } else {
          if (idTrava[0]) travarede_pedir_licenca(idTrava, espT, espE);
          juntos_trava_pedir_licenca();
          licPedidaEsp = 1;
          ilha_avisar("trava:licenca", ILHA_INFO, "aj_send", i18n("Pedido de licença enviado"), 4000u, 0);
        }
      } else if (k == 1) {
        if (espComPin) abrirPinPara(PIN_ALVO_ASSISTIR);
        else {
          if (idTrava[0]) travarede_pedir_licenca(idTrava, espT, espE);
          juntos_trava_pedir_licenca();
          licPedidaEsp = 1;
          ilha_avisar("trava:licenca", ILHA_INFO, "aj_send", i18n("Pedido de licença enviado"), 4000u, 0);
        }
      } else {
        juntos_trava_limpar();
        fechar();
      }
      return;
    }
    if (espPedeLicenca) {
      const Trava *tv = trava_por_id(idTrava);
      int eu = trava_membro_do_perfil(tv, trava_perfil_ativo());
      if (sincronizarIdentidade()) { fechar(); return; }
      if (espComPin && k == 1 && !trava_perfil_indice(trava_perfil_ativo())) {
        abrirPinPara(PIN_ALVO_ASSISTIR);
        return;
      }
      if (!membroDaConta(tv, eu) || strcmp(tv->serie, serie)) { fechar(); return; }
      if (k == 0) {
        if (!licPedidaEsp && !licencaDaConta(tv, eu, espT, espE)) {
          travarede_pedir_licenca(idTrava, espT, espE);
          licPedidaEsp = 1;
          ilha_avisar("trava:licenca", ILHA_INFO, "aj_send", i18n("Pedido de licença enviado"), 4000u, 0);
        }
        fechar();
      } else if (k == 1) {
        if (espComPin) abrirPinPara(PIN_ALVO_ASSISTIR);
        else assistirMesmoAssim();
      } else if (k == 2) {
        confirmarSair = 1;
        coluna = 0;
      }
    } else if (!espTemAmigo) {
      if (k == 0) {
        if (espComPin) abrirPinPara(PIN_ALVO_ASSISTIR);
        else assistirMesmoAssim();
      } else if (k == 1 && !ativoInfantil()) {
        if (espComPin) abrirPinPara(PIN_ALVO_GERENCIAR);
        else {
          char id[TRAVA_ID_MAX];
          snprintf(id, sizeof id, "%s", idTrava);
          fechar();
          travaui_abrir_gerenciar(id);
        }
      } else fechar();
    } else {
      int lic = licencaStatusEsp();
      int temOnline = amigosOnlineEspN(NULL, 0) > 0;
      int idxBtn = 0;
      if (k == idxBtn++) {
        if (f10_trava_license_allows_play(licPedidaEsp, lic == 1)) {
          if (espComPin) abrirPinPara(PIN_ALVO_ASSISTIR);
          else assistirMesmoAssim();
        } else {
          travarede_pedir_licenca(idTrava, espT, espE);
          licPedidaEsp = 1;
          snprintf(espFeedback, sizeof espFeedback, "%s",
                   i18n("Pedido de licença enviado · aguarde a resposta na ilha (ou 10 min)."));
          ilha_avisar("trava:licenca", ILHA_INFO, "aj_send", i18n("Pedido de licença enviado"), 4000u, 0);
        }
      } else if (temOnline && k == idxBtn++) {
        pedJuntosN = amigosOnlineEspN(pedJuntosAmigos, TRAVA_MEMBROS);
        snprintf(pedJuntosImdb, sizeof pedJuntosImdb, "%s", serie);
        pedJuntosT = espT;
        pedJuntosE = espE;
        pedJuntos = 1;
        fechar();
      } else if (!ativoInfantil() && k == idxBtn++) {
        char id[TRAVA_ID_MAX];
        snprintf(id, sizeof id, "%s", idTrava);
        fechar();
        travaui_abrir_gerenciar(id);
      } else fechar();
    }
  }
}

static void eventoPin(SDL_Keycode k) {
  if (pinEstado == PIN_CONFERINDO) return;
  if (pinEstado == PIN_SEM_REDE && !espModoF10) {
    if (k == SDLK_LEFT || k == SDLK_RIGHT) pinTecla = k == SDLK_RIGHT;
    else if (teclaOk(k)) { if (pinTecla == 1) fechar(); else conferirPin(); }
    return;
  }
  if (pinEstado == PIN_INDISPONIVEL) {
    int membros[TRAVA_MEMBROS];
    if (!membrosComPin(membros, TRAVA_MEMBROS)) return;
    abrirPinPara(pinAlvo);
  }
  if (!espModoF10) {
    // Teclado S-33. A última linha só tem 0 e apagar, sem wrap.
    if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_DOWN || k == SDLK_UP) {
      int prox = pinTecla;
      if (k == SDLK_LEFT && pinTecla % 3) prox--;
      if (k == SDLK_RIGHT && pinTecla % 3 < 2) prox++;
      if (k == SDLK_UP && pinTecla >= 3) prox -= 3;
      if (k == SDLK_DOWN && pinTecla < 9) prox += 3;
      if (prox != 9) pinTecla = prox;
      return;
    }
    if (teclaOk(k)) {
      if (pinTecla == 11) {
        pinEstado = PIN_DIGITANDO;
        if (pinPos > 0) pinDigitado[--pinPos] = 0;
        return;
      }
      k = SDLK_0 + (pinTecla == 10 ? 0 : pinTecla + 1);
    }
    if (!((k >= SDLK_0 && k <= SDLK_9) || (k >= SDLK_KP_1 && k <= SDLK_KP_0))) return;
  }
  if (pinEstado == PIN_ERRADO || pinEstado == PIN_SEM_REDE) {
    pinEstado = PIN_DIGITANDO; pinPos = 0; memset(pinDigitado, 0, sizeof pinDigitado);
  }
  if (k >= SDLK_0 && k <= SDLK_9) {
    if (pinPos < 4) pinDigitado[pinPos++] = (char)('0' + (k - SDLK_0));
  } else if (k >= SDLK_KP_1 && k <= SDLK_KP_0) {
    if (pinPos < 4) pinDigitado[pinPos++] = (char)(k == SDLK_KP_0 ? '0' : '1' + (k - SDLK_KP_1));
  } else if (k == SDLK_UP || k == SDLK_DOWN) {
    int p = pinPos < 4 ? pinPos : 3;
    int d = pinDigitado[p] ? pinDigitado[p] - '0' : (k == SDLK_UP ? 9 : 1);
    d = (d + (k == SDLK_UP ? 1 : 9)) % 10;
    pinDigitado[p] = (char)('0' + d);
  } else if (k == SDLK_RIGHT) {
    if (pinPos < 4 && pinDigitado[pinPos]) pinPos++;
  } else if (k == SDLK_LEFT) {
    if (pinPos > 0) { pinPos--; pinDigitado[pinPos + 1] = 0; }
  }
  if (pinPos >= 4 || (teclaOk(k) && strlen(pinDigitado) == 4)) conferirPin();
}

static int perfisModalN(void) {
  int n = trava_n_perfis();
  return n > TRAVA_PERFIS_MAX ? TRAVA_PERFIS_MAX : (n < 0 ? 0 : n);
}

// A gente da trava numa fila so: os perfis desta TV (sem o ativo, que entra
// sempre) e depois os amigos. linha/coluna seguem apontando para cada lista.
static int genteN(void) {
  int p = perfisModalN();
  return (p > 0 ? p - 1 : 0) + nModalAmigos;
}
static void genteDe(int g, int *l, int *c) {
  int p = perfisModalN(), eu = slotDoAtivo();
  if (p > 0 && g < p - 1) { *l = R_PESSOAS; *c = g + (g >= eu); }
  else { *l = R_AMIGOS; *c = g - (p > 0 ? p - 1 : 0); }
}
static int genteIndice(void) {
  int p = perfisModalN(), eu = slotDoAtivo();
  return linha == R_AMIGOS ? coluna + (p > 0 ? p - 1 : 0) : coluna - (coluna > eu);
}
static void genteFocar(int g) { genteDe(g, &linha, &coluna); }
static void genteAjeitar(void) {
  if (linha != R_PESSOAS && linha != R_AMIGOS) return;
  if (!genteN()) { linha = R_MODO; coluna = 1; return; }
  if (linha == R_PESSOAS && (coluna == slotDoAtivo() || coluna >= perfisModalN())) genteFocar(0);
}

// S-32 "Desfazer trava": 0 Manter (foco inicial) · 1 Desfazer trava.
static void desfazerCancelar(void) {
  linha = R_ACOES;
  coluna = tela == TU_GERENCIAR && confirmarSair ? 3 : 2;
  confirmarApagar = confirmarSair = 0;
}
static void desfazerConfirmar(void) {
  if (ativoInfantil()) { fechar(); return; }
  const Trava *tv = trava_por_id(idTrava);
  int eu = trava_membro_do_perfil(tv, trava_perfil_ativo());
  if (!tv || strcmp(tv->serie, serie) || eu < 0 || tv->m[eu].estado != TRAVA_DENTRO) { fechar(); return; }
  if (tv->pin && (!pinDesbloqueado || !pinMembrosAtuais())) {
    abrirPinPara(confirmarSair ? PIN_ALVO_SAIR : PIN_ALVO_DESFAZER);
    return;
  }
  if (confirmarSair) {
    confirmarSair = 0;
    travarede_sair(idTrava); // sair nunca apaga a trava dos demais
    ilha_avisar("trava:saiu", ILHA_INFO, "aj_log-out", i18n("Você saiu da trava"), 4000u, 0);
    fechar();
    return;
  }
  trava_apagar(idTrava);
  ilha_avisar("trava:apagada", ILHA_INFO, "aj_lock-open", i18n("Trava desfeita"), 4000u, 0);
  confirmarApagar = 0;
  fechar();
}
static void desfazerOk(void) { if (coluna == 1) desfazerConfirmar(); else desfazerCancelar(); }

static void cancelarPin(void) {
  pinEstado = PIN_NADA;
  pinAlvo = PIN_ALVO_NADA;
  memset(pinDigitado, 0, sizeof pinDigitado);
  pinPos = 0;
  if (confirmarSair || confirmarApagar) coluna = 0;
  ponteiro_ocultar();
}

static void eventoReal(const SDL_Event *e);

// Teclas do jogo: a Pergunta S-05 so entrega ao alvo depois do marco M; antes
// disso Back reverte a abertura e o resto vai para a fila de 1 (a ultima vence,
// roda em M+1); durante todo o fecho (e no quadro final) tudo e descartado.
void travaui_evento(const SDL_Event *e) {
  if (!tela || e->type != SDL_KEYDOWN) return;
  if (sincronizarIdentidade()) { fechar(); return; }
  if (e->key.repeat && teclaOk(e->key.keysym.sym)) return;
  if (tela == TU_ESPERA && esp.vivo) {
    SDL_Keycode k = e->key.keysym.sym;
    int direcao = k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_UP || k == SDLK_DOWN;
    if (esp.fechando) return;
    // A trava F10 usa a geometria estatica aprovada de P-23, nao a metamorfose
    // S-05; sem alvo migrando nao ha porque segurar/filar o controle no pre-M.
    if (!esp.mFeito && !espModoF10) {
      if (teclaVolta(e)) { esp.temFila = 0; fecharAnimado(); return; }
      if (direcao || teclaOk(k)) { esp.fila = k; esp.temFila = 1; }
      return;
    }
    if (esp.temFila) {
      if (esp.nAposMarco < (int)(sizeof esp.aposMarco / sizeof esp.aposMarco[0]))
        esp.aposMarco[esp.nAposMarco++] = teclaVolta(e) ? SDLK_ESCAPE : k;
      return;
    }
  }
  eventoReal(e);
}

static void eventoReal(const SDL_Event *e) {
  SDL_Keycode k;
  int n;
  if (!tela || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (pinEstado == PIN_NADA &&
      ((tela == TU_GERENCIAR && confirmarApagar) || confirmarSair)) {
    if (teclaVolta(e)) desfazerCancelar();
    else if (k == SDLK_LEFT) coluna = 0;
    else if (k == SDLK_RIGHT) coluna = 1;
    else if (teclaOk(k)) desfazerOk();
    return;
  }
  if ((tela == TU_ESPERA || tela == TU_GERENCIAR) && pinEstado != PIN_NADA) {
    if (teclaVolta(e)) cancelarPin();
    else eventoPin(k);
    return;
  }
  if (teclaVolta(e)) {
    if (tela == TU_ESPERA && espModoF10) juntos_trava_limpar();
    if (tela == TU_ESPERA) fecharAnimado(); else fechar();
    return;
  }
  if (!teclaOk(k)) confirmarApagar = 0;
  aviso[0] = 0;
  if (tela == TU_ESPERA) {
    if ((k == SDLK_LEFT || k == SDLK_UP) && coluna > 0) coluna--;
    else if ((k == SDLK_RIGHT || k == SDLK_DOWN) && coluna + 1 < nAcoes()) coluna++;
    else if (teclaOk(k)) acao(coluna);
    return;
  }
  genteAjeitar();
  if (k == SDLK_UP || k == SDLK_DOWN) {
    static const int ORDEM[] = { R_PESSOAS, R_MODO, R_PIN, R_ACOES };
    int o = linha == R_MODO ? 1 : linha == R_PIN ? 2 : linha == R_ACOES ? 3 : 0, d = k == SDLK_UP ? -1 : 1;
    do o += d; while (o == 2 && !pinVisivel());
    if (o < 0 || o > 3 || (!o && !genteN())) return;
    linha = ORDEM[o];
    if (!o) genteFocar(0);
    else coluna = linha == R_MODO ? (temAmigoSel() || escModo != TRAVA_JUNTOS ? 1 : 0) : 0;
    return;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_LEFT ? -1 : 1;
    if (linha == R_PESSOAS || linha == R_AMIGOS) {
      int g = genteIndice() + d;
      if (g >= 0 && g < genteN()) genteFocar(g);
      return;
    }
    if (linha == R_MODO && d < 0 && temAmigoSel()) return;
    n = linha == R_MODO ? 2 : linha == R_ACOES ? nAcoes() : 1;
    if (coluna + d >= 0 && coluna + d < n) coluna += d;
    return;
  }
  if (!teclaOk(k)) return;
  switch (linha) {
    case R_PESSOAS:
      if (coluna < 0 || coluna >= perfisModalN() || coluna == slotDoAtivo()) break;     // "Você" fica sempre
      sel[coluna] = !sel[coluna];
      if (totalMembrosSel() > TRAVA_MEMBROS) sel[coluna] = 0;
      break;
    case R_AMIGOS:
      if (coluna < 0 || coluna >= nModalAmigos) break;
      selAmigos[coluna] = !selAmigos[coluna];
      if (totalMembrosSel() > TRAVA_MEMBROS) selAmigos[coluna] = 0;
      if (temAmigoSel()) { escModo = TRAVA_SEPARADOS; escPin = 0; }
      break;
    case R_MODO:
      if (coluna == 0 && temAmigoSel()) {
        escModo = TRAVA_SEPARADOS;
        snprintf(aviso, sizeof aviso, "%s",
                 i18n("Com amigos de outra casa, o modo é Sem passar na frente."));
      } else {
        escModo = coluna == 0 ? TRAVA_JUNTOS : TRAVA_SEPARADOS;
      }
      break;
    case R_PIN:
      if (!temAmigoSel()) escPin = !escPin;
      break;
    case R_ACOES: acao(coluna); break;
  }
}

void travaui_atualizar(float dt, Uint32 agora) {
  int r, c;
  static Uint32 posLocalEm;
  (void)agora;
  if (dt > .1f) dt = .1f;
  if (sincronizarIdentidade()) fechar();
  // Pergunta S-05: relogio proprio em ms. A fila de 1 pre-M roda no quadro
  // seguinte ao marco (M+1); o fim do fecho solta o input no quadro depois.
  if (esp.vivo) {
    // O quadro M transfere o foco. Em M+1 primeiro avance o relógio, depois
    // despache a fila. Assim uma inversão usa g0 de M+1 e começa em tf=0.
    int repetir = esp.mFeito && esp.temFila && !esp.fechando && tela == TU_ESPERA;
    if (espAvancar(&esp, dt * 1000.f)) {
      if (!esp.fantasma) fecharAgora();
      esp.fantasma = 0;
      espModoF10 = 0;
      espF10Dono[0] = 0;
    } else if (repetir) {
      SDL_Event ev;
      memset(&ev, 0, sizeof ev);
      ev.type = SDL_KEYDOWN;
      ev.key.keysym.sym = esp.fila;
      esp.temFila = 0;
      eventoReal(&ev);
      for (int i = 0; i < esp.nAposMarco && tela == TU_ESPERA && !esp.fechando; ++i) {
        ev.key.keysym.sym = esp.aposMarco[i];
        eventoReal(&ev);
      }
      esp.nAposMarco = 0;
    }
  }
  if (ultTela == TU_CRIAR) {
    anim = f07_folha_passo(&folhaCriacao, dt);
    troca = 1.f;
  } else {
    anim = anim_mola(anim, tela ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
    troca = anim_mola(troca, 1.0f, dt, NV_MOLA_TELA);
    if (ajustes_animacoes_reduzidas()) { anim = tela ? 1.0f : 0.0f; troca = 1.0f; }
  }
  for (r = 0; r < 5; r++)
    for (c = 0; c < 16; c++)
      focoAnim[r][c] = anim_mola(focoAnim[r][c], tela && r == linha && c == coluna ? 1.0f : 0.0f,
                                 dt, NV_MOLA_FOCO);
  if (tela == TU_ESPERA && espModoF10 && !esp.fechando && licPedidaEsp &&
      f10_trava_license_allows_play(licPedidaEsp, juntos_trava_pode_reproduzir())) {
    juntos_trava_limpar();
    assistirMesmoAssim();
  }
  if ((tela == TU_ESPERA || tela == TU_GERENCIAR) && pinEstado == PIN_CONFERINDO && mtx) {
    int v;
    SDL_LockMutex(mtx); v = pinResposta; SDL_UnlockMutex(mtx);
    if (v == 1 && !pinMembrosAtuais()) {
      memset(pinDigitado, 0, sizeof pinDigitado);
      pinPos = pinDesbloqueado = 0;
      pinEstado = PIN_INDISPONIVEL;
    } else if (v == 1) {
      if (pinAlvo == PIN_ALVO_GERENCIAR && !ativoInfantil()) {
        char id[TRAVA_ID_MAX];
        snprintf(id, sizeof id, "%s", idTrava);
        pinAlvo = PIN_ALVO_NADA;
        fechar();
        travaui_abrir_gerenciar(id);
        pinDesbloqueado = 1;
      } else if ((pinAlvo == PIN_ALVO_DESFAZER && confirmarApagar) ||
                 (pinAlvo == PIN_ALVO_SAIR && confirmarSair)) {
        pinAlvo = PIN_ALVO_NADA;
        pinEstado = PIN_NADA;
        pinDesbloqueado = 1;
        desfazerConfirmar();
      } else if (pinAlvo == PIN_ALVO_ASSISTIR && tela == TU_ESPERA) {
        pinAlvo = PIN_ALVO_NADA;
        juntos_trava_limpar();
        assistirMesmoAssim();
      } else fechar();
    } else if (v == 0) { pinEstado = PIN_ERRADO; printf("[trava] PIN recusado\n"); }
    else if (v == -1) { pinEstado = PIN_SEM_REDE; if (!espModoF10) pinTecla = 0; }
  }
  // A posicao do perfil ativo na serie aberta, pelo que o vistoep ja sabe
  // (a leitura do Trakt chega depois de a pagina abrir). Barato a cada 2 s.
  if (detail_aberto() && (int)(agora - posLocalEm) >= 0) {
    const CatItem *ci = cat_item(detail_indice());
    posLocalEm = agora + 2000u;
    if (ci && !strcmp(ci->tipo, "series")) travarede_posicao_local(ci->imdb);
  }
  // "Voce alcancou Jerry. O T1E5 espera por vocês." — na volta do player.
  if (nAlcancou > 0 && !player_aberto()) {
    char nomes[160], frase[260], ep[32], forte[96];
    if (nAlcancou == 1) snprintf(nomes, sizeof nomes, "%s", nomeDoPerfil(alcancouPerfis[0]));
    else if (nAlcancou == 2) snprintf(nomes, sizeof nomes, i18n("%s e %s"),
                                      nomeDoPerfil(alcancouPerfis[0]), nomeDoPerfil(alcancouPerfis[1]));
    else snprintf(nomes, sizeof nomes, i18n("%s e mais %d"), nomeDoPerfil(alcancouPerfis[0]), nAlcancou - 1);
    trava_ep_texto(alcT, alcE, ep, sizeof ep);
    snprintf(frase, sizeof frase, i18n("Você alcançou %s. O %s espera por vocês."),
             ilha_forte(forte, sizeof forte, nomes), ep);
    ilha_avisar("trava:alcancou", ILHA_ACENTO, "aj_lock", frase, 9000u, 0);
    printf("[trava] fim do episodio: %s T%dE%d segurado\n", alcSerie, alcT, alcE);
    nAlcancou = 0;
  }
}

// ================================================================ desenho

static void ptrFechar(int a, int b) {
  (void)a; (void)b;
  if (!tela) return;
  if (sincronizarIdentidade()) { fechar(); return; }
  if ((tela == TU_ESPERA || tela == TU_GERENCIAR) && pinEstado != PIN_NADA) {
    cancelarPin();
    return;
  }
  if ((tela == TU_GERENCIAR && confirmarApagar) || confirmarSair) { desfazerCancelar(); return; }
  if (tela == TU_ESPERA) { fecharAnimado(); return; }
  fechar();
}

static void ptrModalAlvo(int r, int c) {
  if (!tela) return;
  if (r != R_ACOES || c != 2) confirmarApagar = 0;
  linha = r;
  coluna = c;
}

static void ptrPinCaixa(int j, int b) {
  (void)b;
  if ((tela != TU_ESPERA && tela != TU_GERENCIAR) || pinEstado == PIN_NADA || pinEstado == PIN_CONFERINDO) return;
  if (j >= 0 && j < 4) pinPos = j;
}

static void tuCorTok(GfxRect r, float raio, unsigned tok, float a) {
  gfx_cor(r, raio, GFX_TOK_RGB(tok), GFX_TOK_A(tok) * a);
}

static unsigned tuMisturaTok(unsigned c0, unsigned c1, float k) {
  unsigned s, out = 0xFFu;
  k = tuClamp01(k);
  for (s = 24; s >= 8; s -= 8) {
    float a = (float)((c0 >> s) & 255u), b = (float)((c1 >> s) & 255u);
    out |= ((unsigned)(a + (b - a) * k + .5f) & 255u) << s;
  }
  return out;
}
// Placa translucida: o alfa do token tambem se mistura.
static unsigned tuMisturaPlaca(unsigned c0, unsigned c1, float k) {
  float a = anim_mistura((float)(c0 & 255u), (float)(c1 & 255u), tuClamp01(k));
  return (tuMisturaTok(c0, c1, k) & ~255u) | (unsigned)(a + .5f);
}

// Captura fixa 480×270 antes do véu. S-05 reutiliza a mesma fonte até
// o fim do fecho. Sólido e efeitos mínimos/leves não pedem desfoque.
static GLuint blurQuadro;
static GLuint blurFixo(void) {
  if (!ajustes_vidro() || gfx_efeitos_leves() || gfx_efeitos_minimos()) return 0;
  return gfx_modal_blur_obter();
}

static void sombraFolha(GfxRect p, float a) {
  gfx_rect((GfxRect){ p.x - 18.0f, p.y - 8.0f, p.w + 36.0f, p.h + 40.0f },
           0, GFX_SOMBRA, 1.0f, 0, 0, .5f, 0, 0, 0, .38f * a);
}

// A superficie da folha/pergunta. `mat` 0..1 = material da Ilha -> modal; as
// duas fontes tem o mesmo rgb, entao o alfa pre-multiplicado e so uma rampa
// (nada de RGBA direto = clarao cinza). Sem desfoque recalculado por quadro.
static int folhaMorfa;   // a superficie da troca ja foi desenhada
static void material(GfxRect p, float raioPx, float a, float mat) {
  if (folhaMorfa) return;
  float raio = raioPx / (p.h > 1.0f ? p.h : 1.0f);
  if (raio > .5f) raio = .5f;
  if (a <= .002f || p.w <= 0.0f || p.h <= 0.0f) return;
  if (!ajustes_vidro()) {
    if (esp.vivo && !espModoF10 && !pinEstado && !confirmarSair) {
      sombraFolha(p, a);
      tuCorTok(p, raio, tuMisturaTok(TU_ILHA_SOLIDA, NV_C_SOLID_LOBBY_BG, mat), a);
    } else if (TU_TV && !espModoF10 && (tela == TU_CRIAR || confirmarApagar || confirmarSair || pinEstado)) {
      sombraFolha(p, a);
      tuCorTok(p, raio, NV_C_GLASS_SOLID, a);
    } else plrui_material(p, raioPx, 1, a);
    return;
  }
  { float am = a * (.93f + .07f * mat);
    if (blurQuadro) {
      int camAnt = gfx_vidro_camada;
      GLuint ant = gfx_vidro_fonte_fixa(blurQuadro);
      gfx_vidro_camada = 1;
      if (TU_TV) {
        // A textura fixa precede o véu. Componha sua atenuação na própria
        // densidade do vidro, sem um segundo desenho sobre o material.
        float base = GFX_TOK_A(NV_C_GLASS_ISLAND);
        float dens = base + (GFX_TOK_A(NV_C_GLASS_MODAL) - base) * mat;
        float veu = esp.vivo && !pinEstado && !confirmarSair ?
                    GFX_TOK_A(NV_C_VEU_PERGUNTA_VIDRO) * espVisual(&esp).veu :
                    GFX_TOK_A(NV_C_VEU_TELA_VIDRO);
        // O painel do compositor usa uma rampa 85–100% da densidade
        // (gfx_vidro). Compense a média para preservar o alfa do token.
        const float rampa = (.85f + 1.f) * .5f;
        dens = tuClamp01((dens + (1.f - dens) * veu) / rampa);
        sombraFolha(p, a);
        gfx_vidro(p, raio, GFX_VIDRO_PAINEL, GFX_TOK_R(NV_C_GLASS_MODAL), dens, a);
        if (esp.vivo && !pinEstado && !confirmarSair)
          gfx_luz_canto(p, raio, 0.f, 0.f, p.w * .75f, GFX_TOK_RGB(NV_C_CARD_SOFT),
                        GFX_TOK_A(NV_C_CARD_SOFT) * mat * a);
      } else plrui_material(p, raioPx, 1, am);
      gfx_vidro_fonte_fixa(ant);
      gfx_vidro_camada = camAnt;
    } else {
      sombraFolha(p, a);
      tuCorTok(p, raio, NV_C_GLASS_MODAL, am);
    } }
}

static void acentoRGB(float *r, float *g, float *b) { ajustes_acento(r, g, b); }

static void linhaTrava(TxtEstilo estilo, const char *texto, float x, float cy,
                       float largura, unsigned cor, float a) {
  TxtLinha l = txt_linha_corta(estilo, texto, GFX_TOK_BYTES(cor), 255, largura);
  txt_desenhar_alpha(l, x, cy - l.h * .5f, GFX_TOK_A(cor) * a);
}

static void arteTrava(GfxRect r, const char *url, float raio, float a) {
  GLuint tex = url && *url ? tex_obter_larg(url, r.w) : 0;
  if (!tex) {
    tuCorTok(r, raio / r.h, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
    return;
  }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_rect(r, tex, GFX_VITRINE, 0.f, .35f, 0.f, raio / r.h, 0, 0, 0, a);
  gfx_tex_aspect_atual = 0.f;
}

// Rotulo de botao: engorda no foco, mas a caixa cresce com a mola. A linha e
// branca e a tinta entra no desenho.
static TxtLinha rotuloFoco(const char *rot, float f, float limite, float *w) {
  TxtLinha l = txt_linha_corta(TU_TXT_BODY_L, rot, 255, 255, 255, 255, limite);
  TxtLinha n = txt_linha_corta(TU_TXT_T22B, rot, 255, 255, 255, 255, limite);
  *w = anim_mistura(l.w, n.w, f);
  return f > .5f ? n : l;
}

static float acaoTrava(float x, float y, float limite, const char *rot, const char *icone,
                       int perigo, float f, float a) {
  float pad = NV_SP_FLOW00_ROW, d = NV_SP_BLOCKS, lw;
  float extra = icone ? d + NV_SP_FLOW00_CAPTION : 0.f, v = plrui_tinta_f(f);
  unsigned tinta = perigo ? NV_C_STATUS_RED : NV_C_GLASS_FG;
  unsigned texto = perigo ? tuMisturaTok(tinta, NV_C_GLASS_FG, GFX_TOK_A(NV_C_GLASS_FG_32)) : tinta;
  unsigned sobre = plrui_tinta() > 127 ? NV_C_GLASS_FG : NV_C_GLASS_TINTA;
  tinta = tuMisturaTok(tinta, sobre, v);
  texto = tuMisturaTok(texto, sobre, v);
  TxtLinha l = rotuloFoco(rot, f, limite - 2 * pad - extra, &lw);
  GfxRect r = { x, y, lw + 2 * pad + extra, TU_BOTAO_H };
  if (f < 1.f) tuCorTok(r, .5f, perigo ? NV_C_STATUS_RED_TINT :
                       ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, (1.f - f) * a);
  if (f > 0.f) {
    float red, green, blue;
    acentoRGB(&red, &green, &blue);
    gfx_cor(r, .5f, red, green, blue, a * f);
  }
  if (icone) gfx_icone((GfxRect){ x + pad, y + (r.h - d) * .5f, d, d }, icone, GFX_TOK_RGB(tinta), a);
  txt_desenhar_tom(l, x + pad + extra, y + (r.h - l.h) * .5f, GFX_TOK_RGB(texto), a);
  return r.w;
}

// A posicao conhecida do perfil nesta serie (das travas que a TV ja tem).
static int posicaoConhecida(int perfil, int *t, int *e) {
  int i, k, achou = 0;
  *t = *e = 0;
  for (i = 0; i < trava_n(); i++) {
    const Trava *tv = trava_i(i);
    if (strcmp(tv->serie, serie)) continue;
    k = trava_membro_do_perfil(tv, perfil);
    if (k < 0) continue;
    achou = 1;
    if (trava_ep_cmp(tv->m[k].t, tv->m[k].e, *t, *e) > 0) { *t = tv->m[k].t; *e = tv->m[k].e; }
  }
  if (perfil == trava_perfil_ativo()) {
    VistoPar v[256];
    int n = vistoep_ate_aqui(serie, 999, 9999, v, 256), j;
    for (j = 0; j < n; j++)
      if (v[j].temporada > 0 && vistoep_estado(serie, v[j].temporada, v[j].episodio) == 1 &&
          trava_ep_cmp(v[j].temporada, v[j].episodio, *t, *e) > 0) { *t = v[j].temporada; *e = v[j].episodio; }
    achou = 1;
  }
  return achou;
}

static const char *nomeModalIdx(void *ctx, int i) {
  const int *v = (const int *)ctx;
  int id = v[i];
  if (id <= -100) {
    int slot = -100 - id;
    if (slot >= 0 && slot < nModalAmigos) return modalAmigos[slot].nome;
  }
  return nomeDoPerfil(id);
}

// A trava "como ficaria": a escolha do modal com as posicoes que a TV conhece.
static void travaDaEscolha(Trava *t, int *eu, int *ordem) {
  int i;
  memset(t, 0, sizeof *t);
  t->modo = temAmigoSel() ? TRAVA_SEPARADOS : escModo;
  *eu = 0;
  for (i = 0; i < trava_n_perfis() && t->n < TRAVA_MEMBROS; i++) {
    int te, ee;
    if (!sel[i]) continue;
    t->m[t->n].perfil = trava_perfil(i)->indice;
    t->m[t->n].estado = TRAVA_DENTRO;
    posicaoConhecida(t->m[t->n].perfil, &te, &ee);
    t->m[t->n].t = te; t->m[t->n].e = ee;
    if (t->m[t->n].perfil == trava_perfil_ativo()) *eu = t->n;
    ordem[t->n] = t->m[t->n].perfil;
    t->n++;
  }
  for (i = 0; i < nModalAmigos && t->n < TRAVA_MEMBROS; i++) {
    if (!selAmigos[i]) continue;
    t->m[t->n].perfil = 0;
    t->m[t->n].estado = TRAVA_DENTRO;
    t->m[t->n].t = modalAmigos[i].t;
    t->m[t->n].e = modalAmigos[i].e;
    snprintf(t->m[t->n].pessoa, sizeof t->m[0].pessoa, "%s", modalAmigos[i].id);
    ordem[t->n] = -100 - i;
    t->n++;
  }
  if (tela == TU_GERENCIAR) { const Trava *v = trava_por_id(idTrava); if (v) t->pausada = v->pausada; }
}

static const char *rotuloAcao(int k) {
  if (tela == TU_CRIAR) return i18n("Travar série");
  if (tela == TU_GERENCIAR) {
    const Trava *t = trava_por_id(idTrava);
    static const char *const R[] = { "Salvar", "Pausar", "Desfazer trava", "Sair desta trava" };
    return i18n(k == 1 && t && t->pausada ? "Retomar" : R[k & 3]);
  }
  if (espPedeLicenca) {
    static char pedir[192];
    if (k == 0) {
      const Trava *tv = trava_por_id(idTrava);
      if (estadoVisualLicenca(tv, trava_membro_do_perfil(tv, trava_perfil_ativo())))
        return i18n("Ver outra coisa");
      if (!espN) return i18n("Pedir licença");
      snprintf(pedir, sizeof pedir, i18n("Pedir licença a %s"), nomeDoPerfil(espQuem[0]));
      return pedir;
    }
    return k == 1 ? i18n("Assistir mesmo assim") : i18n("Sair desta trava");
  }
  if (!espTemAmigo) {
    if (k == 0) return i18n("Assistir mesmo assim");
    if (k == 1 && !ativoInfantil()) return i18n("Gerenciar trava");
    return i18n("Ver outra coisa");
  }
  { int lic = licencaStatusEsp();
    int temOnline = amigosOnlineEspN(NULL, 0) > 0;
    int idxBtn = 0;
    if (k == idxBtn++) return lic == 1 ? i18n("Assistir mesmo assim") : i18n("Pedir licença");
    if (temOnline && k == idxBtn++) return i18n("Assistir juntos agora");
    if (!ativoInfantil() && k == idxBtn++) return i18n("Gerenciar trava");
    return i18n("Ver outra coisa"); }
}
static const char *iconeAcao(int k) {
  if (tela == TU_CRIAR) return k == 0 ? "aj_lock" : NULL;
  if (tela == TU_GERENCIAR) {
    const Trava *t = trava_por_id(idTrava);
    if (k == 0) return "aj_check";
    if (k == 1) return t && t->pausada ? "aj_play" : "aj_pause";
    if (k == 2) return "aj_lock-open";
    if (k == 3) return "aj_log-out";
    return NULL;
  }
  if (espPedeLicenca) {
    const Trava *tv = trava_por_id(idTrava);
    if (k == 0) return estadoVisualLicenca(tv, trava_membro_do_perfil(tv, trava_perfil_ativo())) ? "aj_shuffle" : "aj_message-circle";
    return k == 1 ? espComPin ? "aj_key-round" : "aj_play" : "aj_log-out";
  }
  if (!espTemAmigo) {
    if (k == 0) return espComPin ? "aj_key-round" : "aj_play";
    if (k == 1 && !ativoInfantil()) return "aj_settings-2";
    return "aj_shuffle";
  }
  { int lic = licencaStatusEsp();
    int temOnline = amigosOnlineEspN(NULL, 0) > 0;
    int idxBtn = 0;
    if (k == idxBtn++) return lic == 1 ? "aj_play" : "aj_message-circle";
    if (temOnline && k == idxBtn++) return "aj_users";
    if (!ativoInfantil() && k == idxBtn++) return "aj_settings-2";
    return "aj_shuffle"; }
}

static void desenhaPinCaixa(float bx, float ry, float lu, float a, int ptr, Uint32 agora) {
  int com[TRAVA_MEMBROS], nc = membrosComPin(com, TRAVA_MEMBROS), j;
  char quem[160], linhaPin[220];
  if (nc == 1) snprintf(quem, sizeof quem, "%s", nomeDoPerfil(com[0]));
  else if (nc == 2) snprintf(quem, sizeof quem, i18n("%s ou %s"), nomeDoPerfil(com[0]), nomeDoPerfil(com[1]));
  else snprintf(quem, sizeof quem, i18n("%s ou mais %d"), nc > 0 ? nomeDoPerfil(com[0]) : "", nc - 1);
  if (nc > 0) snprintf(linhaPin, sizeof linhaPin, i18n("PIN de %s"), quem);
  else snprintf(linhaPin, sizeof linhaPin, "%s", i18n("Digite o PIN de 4 dígitos"));
  for (j = 0; j < 4; j++) {
    GfxRect b = { bx + (float)j * 76.0f, ry, 64.0f, 76.0f };
    int focado = (j == pinPos && pinEstado == PIN_DIGITANDO);
    unsigned bg = focado ? NV_C_OSK_FOCUS_PAPER : (ajustes_vidro() ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
    unsigned fg = focado ? NV_C_OSK_FOCUS_INK : NV_C_GLASS_FG;
    if (ptr) ponteiro_alvo(b.x, b.y, b.w, b.h, NULL, ptrPinCaixa, j, 0);
    gfx_cor(b, (float)NV_R_TILE / 76.0f, GFX_TOK_RGB(bg), GFX_TOK_A(bg) * a);
    if (pinDigitado[j]) gfx_cor((GfxRect){ b.x + 22.0f, b.y + 28.0f, 20.0f, 20.0f }, .5f, GFX_TOK_RGB(fg), a);
  }
  { const char *st = pinEstado == PIN_CONFERINDO ? i18n("Conferindo…")
                   : pinEstado == PIN_ERRADO ? i18n("PIN incorreto. Tente de novo.")
                   : pinEstado == PIN_INDISPONIVEL ? i18n("Não foi possível verificar o PIN")
                   : pinEstado == PIN_SEM_REDE ? i18n("Sem conexão para conferir o PIN.")
                   : i18n("Digite o PIN de 4 dígitos");
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_NOME, linhaPin, GFX_TOK_BYTES(NV_C_GLASS_FG), 255, lu - 4.0f * 76.0f - 24.0f - 52.0f),
                       bx + 4.0f * 76.0f + 24.0f, ry + 6.0f, a);
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB, st,
                                       GFX_TOK_BYTES(pinEstado == PIN_ERRADO ? NV_C_STATUS_RED : NV_C_GLASS_FG),
                                       255, lu - 4.0f * 76.0f - 24.0f - 52.0f),
                       bx + 4.0f * 76.0f + 24.0f, ry + 42.0f,
                       (pinEstado == PIN_ERRADO ? 1.0f : GFX_TOK_A(NV_C_GLASS_FG_66)) * a);
    if (pinEstado == PIN_CONFERINDO)
      plrui_anel_solto(bx + lu - 28.0f, ry + 38.0f, 28.0f, agora, a); }
}

static int folhaSaindo;   // desenhando a folha que sai: sem alvos
// A frase muda com cada pessoa marcada: a velha apaga antes de a nova acender.
static float fraseViva(const char *nova, const char **t) {
  static struct { char t[512]; float v; unsigned q; } fr;
  if (anim_quadro_id - fr.q > FOCO_VIVO_VAO || anim_dt_quadro <= 0.f || anim_politica_reduzida) {
    snprintf(fr.t, sizeof fr.t, "%s", nova); fr.v = 1.f;
  } else if (fr.q != anim_quadro_id) {
    int mesma = !strcmp(fr.t, nova);
    fr.v = anim_rampa(fr.v, mesma ? 1.f : 0.f, anim_dt_quadro, 80.f);
    if (!mesma && fr.v <= 0.f) snprintf(fr.t, sizeof fr.t, "%s", nova);
  }
  fr.q = anim_quadro_id;
  *t = fr.t;
  return fr.v;
}

#include "travanova.inc"

// ---------------------------------------------------------------- S-05 (T-04 r3)
static void relogioTexto(char *d, size_t n) {
  time_t t = time(NULL);
  struct tm ltmv; struct tm *tmv = localtime_r(&t, &ltmv);
  if (tmv) snprintf(d, n, "%02d:%02d", tmv->tm_hour, tmv->tm_min);
  else snprintf(d, n, "--:--");
}

static void nomesListaPerfis(const int *perfis, int n, char *dst, size_t tam) {
  if (!dst || !tam) return;
  dst[0] = 0;
  if (n <= 0) return;
  if (n == 1) snprintf(dst, tam, "%s", nomeDoPerfil(perfis[0]));
  else if (n == 2) snprintf(dst, tam, i18n("%s e %s"), nomeDoPerfil(perfis[0]), nomeDoPerfil(perfis[1]));
  else snprintf(dst, tam, i18n("%s e mais %d"), nomeDoPerfil(perfis[0]), n - 1);
}

static void rotuloPin(const int *com, int nc, char *dst, size_t tam) {
  char quem[192];
  if (nc <= 0) { snprintf(dst, tam, "%s", i18n("Digite o PIN de 4 dígitos")); return; }
  if (nc == 1) snprintf(quem, sizeof quem, "%s", nomeDoPerfil(com[0]));
  else if (nc == 2) snprintf(quem, sizeof quem, i18n("%s ou %s"), nomeDoPerfil(com[0]), nomeDoPerfil(com[1]));
  else snprintf(quem, sizeof quem, i18n("%s ou mais %d"), nomeDoPerfil(com[0]), nc - 1);
  snprintf(dst, tam, i18n("PIN de %s"), quem);
}

// No reduzido o relógio troca de âncora sem interpolação. Só a cápsula
// encolhe em opacidade. O relógio não some nem é desenhado por dois donos.
static float relogioEspera(const EspVis *v) {
  char hora[8];
  relogioTexto(hora, sizeof hora);
  TxtLinha rl = txt_linha(TU_TXT_BODY, hora, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  float avD = NV_SP_FLOW00_QR_ROW, gap = NV_SP_FLOW00_HINT;
  float grupo = rl.w + NV_SP_FLOW00_COMPACT + gap + 1.f + avD;
  float p = esp.reduzido ? v->sup : v->p;
  float ox = TU_ILHA_X + (TU_ILHA_W - grupo) * .5f;
  float oy = TU_ILHA_Y + TU_ILHA_H * .5f;
  float dx = ox, dy = oy;      // a pergunta cresce da Ilha; o relogio fica onde esta
  float x = ox + (dx - ox) * p, cy = oy + (dy - oy) * p;
  if (esp.reduzido && !v->sup) {
    float capsula = 1.f - tuClamp01(esp.t / TU_RED_M_MS);
    if (esp.fechando) {
      float volta = esp.mFeito ? tuClamp01((esp.tf - TU_RED_M_MS) / TU_RED_M_MS)
                                : tuClamp01(esp.tf / TU_RED_MS);
      capsula += (1.f - capsula) * volta;
    }
    material(espRect(0.f), espRaio(0.f), capsula, 0.f);
  }
  txt_desenhar_alpha(rl, x, cy - rl.h * .5f, 1.f);
  tuCorTok((GfxRect){x + rl.w + NV_SP_FLOW00_COMPACT, cy - NV_SP_FLOW00_CAPTION, 1.f, NV_SP_FLOW00_COMPACT},
           0.f, NV_C_GLASS_CHIP, 1.f);
  rostoPerfilEm((GfxRect){x + grupo - avD, cy - avD * .5f, avD, avD}, trava_perfil_ativo(), 1.f, 1);
  return grupo;
}

#include "travaespera.inc"

static void ptrTeclaPin(int i, int ativar) {
  if (!travaui_pin_ativo() || pinEstado == PIN_CONFERINDO || i < 0 || i >= 12 || i == 9) return;
  pinTecla = i;
  if (ativar) eventoPin(SDLK_RETURN);
}

static void ptrAtivarPin(int i, int b) {
  (void)b;
  if (sincronizarIdentidade()) { fechar(); return; }
  ptrTeclaPin(i, 1);
}

// S-33. O erro preserva os quatro pontos, a tecla atual e o bloqueio.
static void desenhaTecladoPin(float a, Uint32 agora) {
  if (pinEstado == PIN_SEM_REDE && !espModoF10) { pinSemRede(a); return; }
  int com[TRAVA_MEMBROS], nc = membrosComPin(com, TRAVA_MEMBROS);
  char cab[256];
  rotuloPin(com, nc, cab, sizeof cab);
  GfxRect r = {(NV_TELA_W - TU_PIN_TELA_W) * .5f, TU_PIN_TELA_Y, TU_PIN_TELA_W, TU_PIN_TELA_H};
  float x = r.x + TU_PAD, y = r.y + TU_PAD, w = r.w - 2 * TU_PAD;
  float av = NV_SP_FLOW00_IME, d = NV_TXT_LABEL_SIZE, passo = TU_PIN_TECLA + NV_SP_BUTTONS;
  int ptr = a > .5f && !folhaSaindo;
  static char ponto, foco;
  if (ptr) {
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, ptrFechar, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  material(r, TU_RAIO, a, 1.f);
  if (nc > 0) rostoPerfil((GfxRect){x, y, av, av}, com[0], a);
  float dx = nc > 0 ? av + NV_SP_ITEMS : 0.f;
  linhaTrava(TU_TXT_TITLE, cab, x + dx, y + av * .5f, w - dx, NV_C_GLASS_FG, a);
  y += av + NV_SP_BLOCKS;
  for (int i = 0; i < 4; ++i) {
    GfxRect b = {x + i * NV_SP_COLUMNS, y, d, d};
    tuCorTok(b, .5f, tuMisturaPlaca(NV_C_GLASS_FG_32, NV_C_GLASS_FG, foco_vivo(&ponto, i, pinDigitado[i])), a);
  }
  y += d + NV_SP_BLOCKS;
  const char *msg = pinEstado == PIN_CONFERINDO ? i18n("Conferindo…") :
                    pinEstado == PIN_ERRADO ? i18n("PIN incorreto. Tente de novo.") :
                    pinEstado == PIN_INDISPONIVEL ? i18n("Não foi possível verificar o PIN") :
                    pinEstado == PIN_SEM_REDE ? i18n("Sem conexão para conferir o PIN.") :
                    i18n("Digite o PIN de 4 dígitos");
  dx = 0.f;
  float cy = y + NV_SP_BUTTONS;
  if (pinEstado == PIN_SEM_REDE || pinEstado == PIN_CONFERINDO) {
    if (pinEstado == PIN_SEM_REDE)
      gfx_icone((GfxRect){x, cy - d * .5f, d, d}, "aj_wifi-off", GFX_TOK_RGB(NV_C_GLASS_FG), GFX_TOK_A(NV_C_GLASS_FG_66) * a);
    else plrui_anel_solto(x + d * .5f, cy, d, agora, a);
    dx = NV_SP_FLOW00_INSET;
  }
  linhaTrava(TU_TXT_BODY, msg, x + dx, cy, w - dx, pinEstado == PIN_ERRADO ? NV_C_STATUS_RED : NV_C_GLASS_FG_88, a);
  y = r.y + r.h - TU_PAD - 4 * passo + NV_SP_BUTTONS;
  for (int i = 0; i < 12; i++) {
    if (i == 9) continue;
    GfxRect tecla = {x + i % 3 * passo, y + i / 3 * passo, TU_PIN_TECLA, TU_PIN_TECLA};
    unsigned tinta = NV_C_GLASS_FG;
    if (ptr) ponteiro_alvo(tecla.x, tecla.y, tecla.w, tecla.h, ptrTeclaPin, ptrAtivarPin, i, 0);
    float f = foco_vivo(&foco, i, i == pinTecla);
    if (f < .995f) tuCorTok(tecla, .5f, ajustes_vidro() ? NV_C_GLASS_CHIP : NV_C_SOLID_KEY, a * (1.f - f));
    if (f > .005f) {
      float red, green, blue;
      acentoRGB(&red, &green, &blue);
      gfx_cor(tecla, .5f, red, green, blue, a * f);
      if (plrui_tinta() <= 127) tinta = tuMisturaTok(NV_C_GLASS_FG, NV_C_GLASS_TINTA, plrui_tinta_f(f));
    }
    if (i == 11) {
      float gap = (tecla.w - NV_SP_BLOCKS) * .5f;
      gfx_icone((GfxRect){tecla.x + gap, tecla.y + gap, NV_SP_BLOCKS, NV_SP_BLOCKS}, "aj_delete", GFX_TOK_RGB(tinta), a);
    } else {
      char digito[] = {i == 10 ? '0' : '1' + i, 0};
      TxtLinha l = txt_linha(TU_TXT_TITLE, digito, 255, 255, 255, 255);
      txt_desenhar_tom(l, tecla.x + (tecla.w - l.w) * .5f, tecla.y + (tecla.h - l.h) * .5f, GFX_TOK_RGB(tinta), a);
    }
  }
}

static void desenhaEsperaF10(float a, Uint32 agora) {
  F10Rect fr = f10_rect_trava(); /* 540, 276 . 840x529 */
  GfxRect r = {
    NV_TELA_W == 1920.0f ? (float)fr.x : (NV_TELA_W - (float)fr.w) * 0.5f,
    NV_TELA_H == 1080.0f ? (float)fr.y : (NV_TELA_H - (float)fr.h) * 0.5f,
    (float)fr.w, (float)fr.h
  };
  int vid = ajustes_vidro();
  int ptr = tela == TU_ESPERA && esp.vivo && !esp.fechando && esp.mFeito && a > 0.5f;
  int i, epAnt = espE > 1 ? espE - 1 : 1, epCur = espE > 0 ? espE : 2;
  const char *dono = espF10Dono[0] ? espF10Dono : (espN > 0 ? nomeDoPerfil(espQuem[0]) : "?");
  const CatEp *ep = NULL;
  const char *still = NULL;
  int idx = cat_indice_por_imdb(serie);
  char hdr[160], tit[160], b1[220], b2[160];
  char lbl[3][128];
  const char *ico[3] = { "aj_send", "aj_key-round", "aj_log-out" };
  float padX = 48.0f, y;

  if (idx >= 0) {
    int ne = cat_n_episodios(idx);
    for (i = 0; i < ne; i++) {
      const CatEp *x2 = cat_episodio(idx, i);
      if (x2 && x2->temporada == espT && x2->episodio == espE) { ep = x2; break; }
    }
  }
  still = (ep && ep->thumb[0]) ? ep->thumb : (arte[0] ? arte : NULL);

  /* Veu oficial F10 sobre player: 45% Vidro / 42% Solido (sem blur no Solido). */
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f,
          GFX_TOK_RGB(vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO),
          GFX_TOK_A(vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO) * a);

  if (ptr) {
    ponteiro_alvo(0.0f, 0.0f, NV_TELA_W, NV_TELA_H, NULL, ptrFechar, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }

  {
    float raio = (float)NV_R_ISLAND / r.h;
    if (vid) {
      gfx_vidro_folha(r, raio, a);
      gfx_luz_canto(r, raio, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.07f * a);
    } else {
      gfx_cor(r, raio, GFX_TOK_RGB(NV_C_SOLID_SHEET_BG), GFX_TOK_A(NV_C_SOLID_SHEET_BG) * a);
      gfx_anel(r, raio, 1.0f, GFX_TOK_RGB(NV_C_ISLAND_SOLID_STROKE),
               GFX_TOK_A(NV_C_ISLAND_SOLID_STROKE) * a);
    }
  }

  /* Cabecalho: "<Titulo> travada com <Nome>" + relogio unico */
  snprintf(hdr, sizeof hdr, i18n("%s travada com %s"), titulo[0] ? titulo : i18n("Trava de série"), dono);
  snprintf(tit, sizeof tit, i18n("Você chegou ao E%d. O E%d está travado."), epAnt, epCur);
  snprintf(b1, sizeof b1, i18n("A resposta de %s aparece na Ilha. Sem resposta, o E%d é liberado em 10 min."),
           dono, epCur);
  snprintf(b2, sizeof b2, i18n("Para assistir agora, use o PIN de %s."), dono);
  snprintf(lbl[0], sizeof lbl[0], i18n("Pedir licença a %s"), dono);
  snprintf(lbl[1], sizeof lbl[1], "%s", i18n("Assistir mesmo assim"));
  snprintf(lbl[2], sizeof lbl[2], "%s", i18n("Sair desta trava"));

  txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_T34B, hdr, GFX_TOK_BYTES(NV_C_GLASS_FG), 255,
                                     r.w - padX * 2.0f - 170.0f),
                     r.x + padX, r.y + 42.0f, a);
  juntosui_desenhar_relogio(r.x + r.w - padX, r.y + 40.0f, a);

  /* Miniatura 224x126 em (588, 386) + texto nao truncado a direita */
  {
    GfxRect th = { r.x + padX, r.y + 110.0f, 224.0f, 126.0f };
    GLuint t2 = still ? tex_obter_larg(still, th.w) : 0;
    float tr = 16.0f / th.h;
    float tx = th.x + th.w + 24.0f;
    float tw = r.x + r.w - padX - tx;
    float ty = th.y;
    if (t2) {
      gfx_tex_aspect_atual = tex_aspecto(still);
      gfx_rect(th, t2, GFX_CARD, 0.0f, 0.0f, 0.0f, tr, 0.0f, 0.0f, 0.0f, a);
      gfx_tex_aspect_atual = 0.0f;
    } else {
      gfx_cor(th, tr, GFX_TOK_RGB(NV_C_SOLID_CHIP), a);
    }
    gfx_anel(th, tr, 1.0f, GFX_TOK_RGB(NV_C_STROKE_SOFT), GFX_TOK_A(NV_C_STROKE_SOFT) * a);
    ty += (float)txt_bloco_corta(TXT_PAPEL_BODY_L_STRONG, tit, GFX_TOK_BYTES(NV_C_GLASS_FG),
                                 tx, ty, tw, 28.0f, a, 2) + 8.0f;
    ty += (float)txt_bloco_corta(TXT_PAPEL_BODY, b1, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                                 tx, ty, tw, 26.0f, a * GFX_TOK_A(NV_C_GLASS_FG_88), 2) + 6.0f;
    txt_desenhar_alpha(txt_linha_corta(TXT_PAPEL_CAPTION, b2, GFX_TOK_BYTES(NV_C_GLASS_FG_66), 255, tw),
                       tx, ty, a * GFX_TOK_A(NV_C_GLASS_FG_66));
  }

  if (pinEstado != PIN_NADA) {
    desenhaPinCaixa(r.x + padX, r.y + r.h - 44.0f - 96.0f, r.w - padX * 2.0f, a, ptr, agora);
    return;
  }

  /* 3 acoes verticais de 66 px centralizadas, 1a acao segura "Pedir licenca a %s" em foco. */
  y = r.y + r.h - 40.0f - (3.0f * 66.0f + 2.0f * 10.0f);
  for (i = 0; i < 3; i++, y += 76.0f) {
    int foc = (linha == R_ACOES && coluna == i);
    GfxRect br = { r.x + padX, y, r.w - padX * 2.0f, 66.0f };
    unsigned tokInk = foc ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG;
    TxtLinha tl;
    float cw, cx;
    if (ptr) ponteiro_alvo(br.x, br.y, br.w, br.h, ptrModalAlvo, NULL, R_ACOES, i);
    if (foc) {
      gfx_cor(br, 0.5f, GFX_TOK_RGB(NV_C_FOCUS_ROW_BG), a);
      gfx_anel(br, 0.5f, 2.0f, GFX_TOK_RGB(NV_C_TEXT_PRIMARY), a);
    } else if (i == 1) {
      unsigned bg = vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP;
      gfx_cor(br, 0.5f, GFX_TOK_RGB(bg), GFX_TOK_A(bg) * a);
      gfx_anel(br, 0.5f, 1.0f, GFX_TOK_RGB(vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE),
               GFX_TOK_A(vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE) * a);
    }
    tl = txt_linha_corta(foc ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, lbl[i],
                         GFX_TOK_BYTES(tokInk), 255, br.w - 64.0f);
    cw = 22.0f + 10.0f + (float)tl.w;
    cx = br.x + (br.w - cw) * 0.5f;
    gfx_icone((GfxRect){ cx, br.y + (br.h - 22.0f) * 0.5f, 22.0f, 22.0f },
              ico[i], GFX_TOK_RGB(tokInk), a);
    txt_desenhar_alpha(tl, cx + 32.0f, br.y + (br.h - (float)tl.h) * 0.5f, a);
  }
}

// `qual`: 1 PIN, 2 sair, 3 apagar (sobre Gerenciar), 0 a folha da tela.
static void veuTrava(int qual, float peso, int criacao) {
  int vidro = ajustes_vidro();
  unsigned cor = vidro ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO;
  float a = anim;
  if (qual == 1 || qual == 2) a = anim_suave(anim);
  else if (esp.vivo) {
    if (espModoF10) return;   // T41b desenha o proprio veu
    if (vidro) cor = NV_C_VEU_PERGUNTA_VIDRO;
    a = espVisual(&esp).veu;
  } else if (!criacao && (anim < 0.01f || ultTela != TU_GERENCIAR)) return;
  tuCorTok((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, cor, a * peso);
  if (vidro) gfx_vidro_cobrir();
}

// Onde assenta a folha `qual`; as tres dividem raio e material.
static GfxRect rectFolha(int qual) {
  if (qual == 1) return (GfxRect){(NV_TELA_W - TU_PIN_TELA_W) * .5f, TU_PIN_TELA_Y, TU_PIN_TELA_W, TU_PIN_TELA_H};
  if (qual) return (GfxRect){TU_DES_X, TU_DES_Y, TU_DES_W, TU_DES_H};
  if (esp.vivo) return espRect(1.f);
  return (GfxRect){0, 0, NV_TELA_W, NV_TELA_H};
}

static void folhaTrava(int qual, float a, Uint32 agora) {
  if (qual == 1) desenhaTecladoPin(a, agora);
  else if (qual == 2) desenhaDesfazer(a, !folhaSaindo);
  else if (esp.vivo) {
    int salvo = tela;
    tela = TU_ESPERA;   // o fantasma de fechar() desenha com a logica da espera
    if (espModoF10) {
      // P-23/T41b tem geometria propria aprovada (540,276 · 840x529); a
      // pergunta nova S-05 morfa 840x488 e nao pode substituir esse layout.
      desenhaEsperaF10(a * anim_suave(troca), agora);
    } else {
      EspVis v = espVisual(&esp);
      if (travaui_foco_origem()) {
        // Só a origem desenhada neste quadro tem um foco reservado.
        diarioui_desenhar_foco_trava();
        conquistas_desenhar_foco_trava();
      }
      desenhaEspera(&v);
    }
    tela = salvo;
  }
}

// Nova trava e Gerenciar. `qual` acende por cima: PIN, sair ou desfazer.
static void paginaTrava(float a, int qual, Uint32 agora) {
  static const char dono;
  static int ult;
  int salvo = tela, interativo = tela != TU_NADA && !folhaSaindo;
  float k = foco_vivo(&dono, 0, qual != 0);
  if (!salvo) tela = ultTela;     // só para desenhar a página em saída
  if (qual) ult = qual;
  desenhaTravaPagina(a, interativo && !qual);
  if (k > .004f) {
    tuCorTok((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, ajustes_vidro() ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a * k);
    if (qual == 1) desenhaTecladoPin(a * k, agora);
    else if (ult != 1) desenhaDesfazer(a * k, interativo && qual);
  }
  tela = salvo;
}

void travaui_desenhar(Uint32 agora) {
  float a = anim_suave(anim);
  int vidro = ajustes_vidro();
  int criacao = ultTela == TU_CRIAR && (tela == TU_CRIAR || folhaCriacao.v > 0.f);
  if (anim < 0.01f && !esp.vivo && !criacao) return;
  // A mudança de foco do hospedeiro em M não pode recapturar o fundo.
  if (esp.vivo && !espModoF10 && esp.fundo && vidro &&
      !gfx_efeitos_leves() && !gfx_efeitos_minimos()) blurQuadro = esp.fundo;
  else {
    blurQuadro = blurFixo();
    if (esp.vivo && !espModoF10) esp.fundo = blurQuadro;
  }
  { ESCALA_SE_COUBER_INI(tela == TU_ESPERA || esp.vivo ? TU_ESP_W : NV_TELA_W,
                         tela == TU_ESPERA || esp.vivo ? TU_ESP_H + 40.0f : NV_TELA_H);
    // A pergunta, o PIN e o «desfazer» sao uma folha so: ela anda ate a caixa
    // nova, o conteudo velho some em 80 ms e o outro espera 40.
    static struct { int de, para; float ms; unsigned q; } tr;
    int qual = !espModoF10 && travaui_pin_ativo() ? 1 : !espModoF10 && confirmarSair ? 2
             : !esp.vivo && !criacao && tela == TU_GERENCIAR && confirmarApagar ? 3 : 0;
    if (tr.q != anim_quadro_id) {
      if (anim_quadro_id - tr.q > FOCO_VIVO_VAO || !tela || anim_dt_quadro <= 0.f || criacao || anim < .99f) tr.ms = 1e3f;
      else if (qual != tr.para) { tr.de = tr.para; tr.ms = 0.f; }
      tr.para = qual; tr.q = anim_quadro_id;
      tr.ms += anim_dt_quadro * 1000.f;
    }
    // Sobre a pagina da trava o aviso e o PIN so acendem: a pagina fica.
    if (criacao || (!esp.vivo && ultTela == TU_GERENCIAR)) {
      paginaTrava(criacao ? folhaCriacao.v : a, qual, agora);
      ESCALA_SE_COUBER_FIM();
      return;
    }
    float og = gfx_opacidade_grupo, m = anim_suave(tr.ms / 160.f);
    if (m < 1.f) veuTrava(tr.de, 1.f - m, criacao);
    veuTrava(qual, m, criacao);
    if (m < 1.f && !anim_politica_reduzida) {
      GfxRect u = rectFolha(tr.de), v = rectFolha(qual);
      GfxRect c = {anim_mistura(u.x, v.x, m), anim_mistura(u.y, v.y, m), anim_mistura(u.w, v.w, m), anim_mistura(u.h, v.h, m)};
      material(c, TU_RAIO, 1.f, 1.f);
      folhaMorfa = 1;
      gfx_recorte(c.x, c.y, c.w, c.h);
    }
    if (tr.ms < 80.f) {
      folhaSaindo = 1; gfx_opacidade_grupo = og * (1.f - tr.ms / 80.f);
      folhaTrava(tr.de, a, agora);
      folhaSaindo = 0;
    }
    gfx_opacidade_grupo = og * anim_suave((tr.ms - 40.f) / 120.f);
    folhaTrava(qual, a, agora);
    gfx_opacidade_grupo = og;
    if (folhaMorfa) gfx_sem_recorte();
    folhaMorfa = 0;
    ESCALA_SE_COUBER_FIM(); }
}


// ================================================================ perfil, pagina 2

#include "travasperfil.inc"

#ifdef NV_SHOT_HOOKS
void travaui_shot_foco(int l, int c) { linha = l; coluna = c; }
void travaui_shot_pin(const char *d, int estado) {
  snprintf(pinDigitado, sizeof pinDigitado, "%s", d ? d : "");
  pinPos = (int)strlen(pinDigitado);
  pinEstado = estado;
}
#endif
