// Watch Together: a interface — ver juntosui.h.
#include "juntosui.h"
#include "nv_ticks.h"
#include "nv_tokens.h"
#include "ajustes.h"
#include "botoes.h"
#include "badges.h"
#include "catalogo.h"
#include "central.h"
#include "companion.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "plrilha.h"
#include "juntos.h"
#include "juntosfonte.h"
#include "logotitulo.h"
#include "perfis.h"
#include "perfilinfantil.h"
#include "player.h"
#include "qr.h"
#include "recomenda.h"
#include "socialvis.h"
#include "streams.h"
#include "tex_cache.h"
#include "text.h"
#include "tela21.h"
#include "revela.h"
#include "salvospainel.h"
#include "layout.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "focus.h"
#ifdef NV_SHOT_HOOKS
#include <assert.h>
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SEGURAR_OK_MS   500u
#define BOLHA_MS       2500u
#define CHAT_MS        4000u
#define BOLHAS            3
#define FOLHA_AMIGOS      8
#define QR_VALIDADE_MS 600000u
#define T39_DURACAO_MS  4000u
#define FOLHA_ENTRADA_MS 260.0f
#define PERGUNTA_MS      220.0f
#define ILHA_AVISO_MS    260.0f
#define ARTE_FUNDO_MS    320.0f

static GfxRect navigationRects[16];
static int navigationIds[16], navigationCount;
static void navigationTarget(int id, GfxRect r) {
  if (navigationCount < 16) {
    navigationIds[navigationCount] = id;
    navigationRects[navigationCount++] = r;
  }
}

static const char *REACOES[5] = { "coracao", "risada", "fogo", "festa", "curtir" };
static const char *FRASES[3] = { "que_cena", "volta_10", "ja_volto" };
static const char *frase(const char *k) {
  if (!strcmp(k, "que_cena")) return i18n("Que cena!");
  if (!strcmp(k, "volta_10")) return i18n("Volta 10 s?");
  if (!strcmp(k, "pausa_rapidinho")) return i18n("Pausa rapidinho");
  if (!strcmp(k, "volta_um_pouco")) return i18n("Volta um pouco");
  if (!strcmp(k, "legenda")) return i18n("Legenda?");
  if (!strcmp(k, "ja_volto")) return i18n("Já volto");
  return "";
}
static void iconeReacao(char *dst, size_t n, const char *k) { snprintf(dst, n, "jt_%s", k); }

typedef enum {
  CAMADA_NADA = 0,
  CAMADA_FOLHA,
  CAMADA_CODIGO,
  CAMADA_SALA,
  CAMADA_SAIR,
  CAMADA_PEDIDO,
  CAMADA_REACOES,
  CAMADA_FONTES,
  CAMADA_PAINEL,
  CAMADA_AJUSTES,
  CAMADA_SAIR_ENTRAR,
  CAMADA_PAUSA,
  CAMADA_N
} Camada;

static Camada camada;
static int foco, focoSala;
static Camada camadaVisual;
static GfxRect corpoBase;
static int corpoDesenhando;
#define LUGAR_MS 860.0f
#define FOCO_ANIM_OFF 6
#define FOCO_ANIM_N   38
static float entrada, tempoEntrada, focoAnim[CAMADA_N][FOCO_ANIM_N], lugarAnim[5], fonteExp[5];
static Uint32 ultimoQuadro;
static float contagemAnim, prontoAnim[5], prontinhaAnim;
static char lugarId[5][JSP_ID];
static int lobbyAberto, escolhendoFilme;
static void abrirSala(void);
static int todosProntos(const JsMotor *m);
static int ultimaContagem, qrPendente;
static float origemX, origemY, folhaScroll, folhaVel;

static float focoDe(int i) {
  int idx = i + FOCO_ANIM_OFF;
  return idx >= 0 && idx < FOCO_ANIM_N && (int)camadaVisual < CAMADA_N ? focoAnim[camadaVisual][idx] : 0;
}

// Folha de amigos / sala
static int folhaIdx, folhaT, folhaE, soEu, nAmigos;
static char folhaTitulo[160];
static char amigoId[FOLHA_AMIGOS][96], amigoNome[FOLHA_AMIGOS][64], amigoAv[FOLHA_AMIGOS][512];
static int marcado[FOLHA_AMIGOS];
static int pediuReproduzir, pediuFecharPlayer, pediuEscolherFilme, pediuFontes, pediuGrupo;
static char cod[7] = "000000";
static int codPos, codigoDeFolha;
static const char *COD_ALFA = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
static char pedidoId[96], pedidoNome[64], pedidoAv[256];
static JuntosConvite conv;
static Uint32 okDesceEm, agoraUlt;
static SDL_Event okEvento;
static int okSegurando;
typedef struct {
  char quem[JSP_ID], nome[JSP_NOME], av[256], icone[32], txt[220];
  Uint32 ate, desde;
  float y;
} MensagemSala;
static MensagemSala bolha[BOLHAS];

// QR e folha Convidar (N04 / Companion-first)
static GLuint texQr;
static char texQrDe[200];
static int texQrModo = -1;
static int mostrarQr, focoConv, conviteSobrePlayer, forcarQr;
static float convAnim, convScroll, convFoco[FOLHA_AMIGOS], anelAnim[5];
static int focoAcao, congeladoS = -1;

// F10 Lote 1: Ajustes da sala, Pergunta L-04, Sólido Arte M14, Island Warnings & T39
static int arteFundoSolido;
static float arteFundoAnim;
static float ajustesAnim, sairEntrarAnim;
static int focoAjustes;
// O foco de um membro acompanha o id mesmo quando um snapshot reordena a sala.
enum { P_PASSAR = JSP_MEMBROS, P_REMOVER, P_REACAO, P_FRASES = P_REACAO + 5,
       P_CONTROLE, P_ESPERA, P_TENTAR, P_SAIR };
static char painelId[JSP_ID], alvoDesenhado[JSP_ID], pausaId[JSP_ID], pausaNome[JSP_NOME];
static int painelFechado, quedaOrigem, soltarOk;
static Uint32 recuoEm, pausaAte, rostosAte;
static float rostosSala;
static float carga, recuoDe;
static struct {
  Camada tipo;
  Uint32 desde;
  float g, inicio, origem;
  int fechando;
} forma;
static struct {
  int ativo, temTecla;
  Uint32 desde;
  SDL_Event tecla;
} saidaCinema;
typedef struct {
  char chave[64], texto[384], nome[JSP_NOME], av[256], icone[40];
  Uint32 ate;
  float largura;
  int erro, girando;
} AvisoSala;
static AvisoSala avisoEvento, avisoAtual, avisoAnterior;
static Uint32 avisoDesde;
static float avisoW, avisoOrigem, avisoProgresso;
static int reconectava, desenhaIlhaSala;
static void atualizarIlhaSala(float dt);
static void atualizarForma(void);
static int camadaPlayer(Camada c);
static int formaInterativa(void);
static void fecharPainel(void);
static int ilhaAvisoTipo;   // 0=nenhum, 1=T28a, 2=T28b, 3=T38b
static float ilhaAvisoAnim;
static int qrTempoVencido(Uint32 em) {
  return em && agoraUlt && (Sint32)(agoraUlt - em) >= (Sint32)QR_VALIDADE_MS;
}
static int t39Ativo;
static Uint32 t39Desde;
static float t39Anim;
static int t38SemFonteLocal, t38NenhumaFonte;

static void poeBolha(const char *quem, const char *icone, const char *txt, unsigned ms);
static const Stream *fonteLocal(const JsMotor *m);
static int contagemRestante(void);
static void pedirCorpo(void);
static float salaFolhaH(void);
static void salaFolhaDesenhar(float x, float y, float w, float a);
static float corpoAltura(float h) {
  return fminf(h, (NV_LAYOUT_REAL_H - NV_ILHA_Y - 24) / gfx_escala_ui() - NV_ILHA_H_ABERTA);
}
static float corpoAlfaAtual;
static int cinema;
static float cinemaAnim;
static char ilhaTexto[160];

// --- helpers de cor sem literais hex -----------------------------------------------------------
static void unpackTok(uint32_t tok, float *r, float *g, float *b, float *a) {
  *r = ((tok >> 24) & 255u) / 255.0f;
  *g = ((tok >> 16) & 255u) / 255.0f;
  *b = ((tok >> 8) & 255u) / 255.0f;
  if (a) *a = (tok & 255u) / 255.0f;
}
static unsigned packRGBA(int r, int g, int b, int a) {
  return ((unsigned)(r & 255) << 24) | ((unsigned)(g & 255) << 16) |
         ((unsigned)(b & 255) << 8) | (unsigned)(a & 255);
}
static void corTok(GfxRect r, float raio, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  unpackTok(tok, &cr, &cg, &cb, &ca);
  gfx_cor(r, raio, cr, cg, cb, ca * aMult);
}
static uint32_t corPerfilToken(const char *chave, int idx) {
  static const uint32_t PAL[6] = {
    NV_C_PROFILE_1, NV_C_PROFILE_2, NV_C_PROFILE_3,
    NV_C_PROFILE_4, NV_C_PROFILE_5, NV_C_PROFILE_6
  };
  if (idx >= 0 && idx < 6) {
    // Mapeamento deterministico alinhado com as pranchas do F10 (A=1, R=3, B=2, C=4).
    if (chave && (!strcmp(chave, "Bia") || !strcmp(chave, "nuvio:b"))) return NV_C_PROFILE_2;
    if (chave && (!strcmp(chave, "Rafa") || !strcmp(chave, "nuvio:r") || !strcmp(chave, "nuvio:1"))) return NV_C_PROFILE_3;
    if (chave && (!strcmp(chave, "Caio") || !strcmp(chave, "nuvio:c"))) return NV_C_PROFILE_4;
    if (chave && (!strcmp(chave, "Dani") || !strcmp(chave, "Fabi"))) return NV_C_PROFILE_5;
    if (chave && (!strcmp(chave, "Gustavo"))) return NV_C_PROFILE_4;
    if (chave && (!strcmp(chave, "Ana"))) return NV_C_PROFILE_1;
    return PAL[idx % 6];
  }
  unsigned h = 2166136261u;
  if (chave) for (const unsigned char *p = (const unsigned char *)chave; *p; p++) h = (h ^ *p) * 16777619u;
  return PAL[h % 6];
}

static struct { double ms[6]; unsigned frames; Uint64 last; int sync, cinema; } custo;
static const char *custoNome[] = { "background", "header", "seats", "actions", "cinema", "overlay" };
static void custoInicio(void) {
  static int iniciou;
  if (!iniciou) {
    const char *v = getenv("NUVIO_JUNTOS_CUSTO");
    custo.sync = v && !strcmp(v, "sync");
    iniciou = 1;
  }
  if (custo.cinema != cinema) {
    memset(custo.ms, 0, sizeof custo.ms); custo.frames = 0; custo.cinema = cinema;
  }
  if (custo.sync) glFinish();
  custo.last = SDL_GetPerformanceCounter();
}
static void custoCamada(int i) {
  if (custo.sync) glFinish();
  Uint64 now = SDL_GetPerformanceCounter();
  custo.ms[i] += (now - custo.last) * 1000.0 / SDL_GetPerformanceFrequency();
  custo.last = now;
}
static void custoFim(void) {
  if (++custo.frames < 120) return;
  printf("[juntos-custo] %s %s frames=%u", custo.sync ? "gpu-fenced" : "submit", cinema ? "cinema" : "lobby", custo.frames);
  for (int i = 0; i < 6; i++) { printf(" %s=%.3fms", custoNome[i], custo.ms[i] / custo.frames); custo.ms[i] = 0; }
  printf("\n"); custo.frames = 0;
}

#ifdef NV_SHOT_HOOKS
static int shotOsd, shotPlayer, shotContagem;
static char shotArte[512], shotLogo[512], shotMeta[256], shotCinemaArte[512];
static char shotHora[16], shotInicial[8], shotCelNome[64];
static char shotMembroDisp[5][48];
static int shotT28, shotT38, shotQrModo = -1, shotT39Ativo, shotAmigosLock;
static float shotT39Prog;

void juntosui_shot_osd(int sim) { shotOsd = sim; }
float juntosui_shot_cinema(void) { return cinema ? cinemaAnim : -1; }
const char *juntosui_shot_ilha(void) { return ilhaTexto; }
static int osdVisivel(void) { return player_controles_visiveis() || shotOsd; }
void juntosui_shot_player(int sim) { shotPlayer = sim; }
void juntosui_shot_folha(int idx, const char *const *nomes, int n) {
  int i;
  folhaIdx = idx; nAmigos = 0; shotAmigosLock = 1;
  snprintf(folhaTitulo, sizeof folhaTitulo, "Ruptura");
  for (i = 0; i < n && i < FOLHA_AMIGOS; i++) {
    snprintf(amigoId[i], sizeof amigoId[0], "nuvio:%d", i);
    snprintf(amigoNome[i], sizeof amigoNome[0], "%s", nomes[i]);
    amigoAv[i][0] = 0; marcado[i] = i == 0; nAmigos++;
  }
  camada = CAMADA_FOLHA; foco = 1;
}
void juntosui_shot_bolhas(void) {
  agoraUlt = SDL_GetTicks();
  poeBolha("nuvio:r", "jt_risada", NULL, 60000);
  poeBolha("nuvio:f", NULL, "Volta um pouco", 60000);
  poeBolha("nuvio:r", "aj_message-square", "a pipoca acabou", 60000);
}
void juntosui_shot_camada(int c, int f) {
  camada = camadaVisual = (Camada)c;
  foco = f; corpoAlfaAtual = 0;
  if (c == CAMADA_AJUSTES) { focoAjustes = f >= 0 ? f : 0; ajustesAnim = 1; }
  if (c == CAMADA_SAIR_ENTRAR) { sairEntrarAnim = 1; }
}
float juntosui_shot_entrada(void) { return entrada; }
float juntosui_shot_foco(int i) { return focoDe(i); }
int juntosui_shot_foco_atual(void) { return foco; }
int juntosui_shot_camada_atual(void) { return camada; }
void juntosui_shot_arte(const char *caminho) { snprintf(shotArte, sizeof shotArte, "%s", caminho ? caminho : ""); }
void juntosui_shot_contagem(int n) { shotContagem = n; }
void juntosui_shot_reset(void) {
  shotOsd = shotPlayer = shotContagem = 0;
  shotArte[0] = shotLogo[0] = shotMeta[0] = shotCinemaArte[0] = 0;
  shotHora[0] = shotInicial[0] = shotCelNome[0] = 0;
  memset(shotMembroDisp, 0, sizeof shotMembroDisp);
  shotT28 = shotT38 = 0; shotQrModo = -1;
  shotT39Ativo = 0; shotT39Prog = 0; shotAmigosLock = 0;
  arteFundoSolido = 0; arteFundoAnim = 0;
  t38SemFonteLocal = t38NenhumaFonte = 0;
  forcarQr = mostrarQr = qrPendente = 0;
  ilhaAvisoTipo = 0; ilhaAvisoAnim = 0;
  t39Ativo = 0; t39Anim = 0;
  cinema = 0; cinemaAnim = 0;
  ajustesAnim = sairEntrarAnim = convAnim = 0;
  convScroll = 0.0f;
  congeladoS = -1;
  camada = camadaVisual = CAMADA_NADA;
  foco = focoSala = focoAcao = focoAjustes = focoConv = 0;
  nAmigos = 0;
}
void juntosui_shot_hora(const char *hhmm) { snprintf(shotHora, sizeof shotHora, "%s", hhmm ? hhmm : ""); }
void juntosui_shot_instante(Uint32 agora) {
  agoraUlt = agora;
  // Back reverte a abertura no instante da tecla, antes da atualização da Ilha.
  if (forma.tipo && !forma.fechando) atualizarForma();
}
void juntosui_shot_perfil(const char *inicial) { snprintf(shotInicial, sizeof shotInicial, "%s", inicial ? inicial : ""); }
void juntosui_shot_meta(const char *logoCaminho, const char *metaLinha) {
  snprintf(shotLogo, sizeof shotLogo, "%s", logoCaminho ? logoCaminho : "");
  snprintf(shotMeta, sizeof shotMeta, "%s", metaLinha ? metaLinha : "");
}
void juntosui_shot_arte_fundo(int ligado) {
  arteFundoSolido = ligado ? 1 : 0;
  arteFundoAnim = ligado ? 1.0f : 0.0f;
}
void juntosui_shot_t28(int modo) {
  shotT28 = modo;
  ilhaAvisoTipo = modo == 2 ? 2 : modo == 1 ? 1 : (shotT38 == 2 ? 3 : 0);
  if (ilhaAvisoTipo) ilhaAvisoAnim = 1.0f;
}
void juntosui_shot_t38(int modo) {
  shotT38 = modo;
  t38SemFonteLocal = modo >= 1;
  t38NenhumaFonte = modo == 2;
  if (modo == 2) { ilhaAvisoTipo = 3; ilhaAvisoAnim = 1.0f; }
  else if (!shotT28) { ilhaAvisoTipo = 0; ilhaAvisoAnim = 0.0f; }
}
void juntosui_shot_qr_estado(int modo, const char *nomeCelular) {
  shotQrModo = modo;
  snprintf(shotCelNome, sizeof shotCelNome, "%s", nomeCelular ? nomeCelular : "");
  forcarQr = (modo == 0 || modo == 1);
  if (modo == 1) focoConv = -2;
  else if (modo == 2 || modo == 0) focoConv = 0;
}
void juntosui_shot_t39(int ativo, float progresso) {
  shotT39Ativo = ativo;
  shotT39Prog = progresso;
  t39Ativo = ativo;
  t39Anim = progresso;
}
void juntosui_shot_ajustes(int focoLinha) {
  if (focoLinha < 0) {
    if (camada == CAMADA_AJUSTES) { camada = CAMADA_SALA; foco = focoSala; }
    ajustesAnim = 0;
    return;
  }
  focoSala = 2;
  camada = camadaVisual = CAMADA_AJUSTES;
  focoAjustes = foco = focoLinha;
  ajustesAnim = 1.0f;
}
void juntosui_shot_pergunta_entrar(int focoBtn) {
  if (focoBtn < 0) {
    if (camada == CAMADA_SAIR_ENTRAR) camada = CAMADA_AJUSTES;
    sairEntrarAnim = 0;
    return;
  }
  camada = camadaVisual = CAMADA_SAIR_ENTRAR;
  foco = focoBtn;
  sairEntrarAnim = 1.0f;
}
void juntosui_shot_cinema_frame(const char *caminho) {
  snprintf(shotCinemaArte, sizeof shotCinemaArte, "%s", caminho ? caminho : "");
}
void juntosui_shot_membro_disp(int idx, const char *disp) {
  if (idx >= 0 && idx < 5) snprintf(shotMembroDisp[idx], sizeof shotMembroDisp[0], "%s", disp ? disp : "");
}
int juntosui_shot_arte_fundo_atual(void) { return arteFundoSolido; }
int juntosui_shot_t28b_ativo(void) {
  return shotT28 == 2 || juntos_conexao_caiu();
}
int juntosui_shot_conv_modo_atual(void) {
  if (shotQrModo >= 0) return shotQrModo;
  if (!forcarQr && companion_conectado_n() > 0) return 2;
  if (qrTempoVencido(juntos_url_celular_em())) return 1;
  return 0;
}
int juntosui_shot_foco_conv_atual(void) { return focoConv; }
int juntosui_shot_ilha_aviso_tipo(void) { return ilhaAvisoTipo; }
#else
static int osdVisivel(void) { return player_controles_visiveis(); }
#endif

static int t28bAtivo(void) {
#ifdef NV_SHOT_HOOKS
  if (shotT28 == 2) return 1;
#endif
  return juntos_conexao_caiu();
}
static int t28aAtivo(void) {
#ifdef NV_SHOT_HOOKS
  if (shotT28 == 1) return 1;
#endif
  return !t28bAtivo() && juntos_reconectando();
}
static int convModoAtual(void) {
#ifdef NV_SHOT_HOOKS
  if (shotQrModo >= 0) return shotQrModo;
#endif
  if (!forcarQr && companion_conectado_n() > 0) return 2;
  if (juntos_url_celular()[0] && qrTempoVencido(juntos_url_celular_em())) return 1;
  return 0;
}
static int playerVisivel(void) {
#ifdef NV_SHOT_HOOKS
  return player_aberto() || shotPlayer;
#else
  return player_aberto();
#endif
}
static int noPlayer(void) { return juntos_no_player() && playerVisivel(); }

// --- avisos ---------------------------------------------------------------------------------
// O prazo vem do mesmo relógio de servidor que segura o vídeo no motor.
const JsMembro *juntosui_esperando(int *segundos) {
  const JsMotor *m = juntos_motor();
  if (!m || !m->temSala || m->sala.rel.estado != JSE_ESPERANDO || m->sala.nEsperando < 1) return NULL;
  double falta = m->sala.prazo - jsr_servidor(&m->rel, (double)nv_ticks64());
  if (!(falta > 0)) return NULL;
  if (segundos) *segundos = (int)ceil(fmin(60, falta / 1000.0));
  return jsm_membro(m, m->sala.esperando[0]);
}

static int infantil(void) {
  const JsMotor *m = juntos_motor();
  const JsMembro *eu = m ? jsm_membro(m, m->eu) : NULL;
  return (eu && eu->infantil) || perfil_infantil_ativo();
}

static const JsMembro *sucessor(const JsMotor *m) {
  if (m) for (int i = 0; i < m->sala.n; i++) {
    const JsMembro *p = &m->sala.m[i];
    if (p->on && !p->anf) return p;
  }
  return NULL;
}

static AvisoSala novoAviso(const char *chave, const char *texto, const char *icone, const JsMembro *p) {
  AvisoSala v = {0};
  snprintf(v.chave, sizeof v.chave, "%s", chave);
  snprintf(v.texto, sizeof v.texto, "%s", texto);
  if (p) {
    snprintf(v.nome, sizeof v.nome, "%s", p->nome);
    snprintf(v.av, sizeof v.av, "%s", p->av);
  } else if (icone) snprintf(v.icone, sizeof v.icone, "%s", icone);
  return v;
}

static void notificar(AvisoSala v, Uint32 ms) {
  v.ate = agoraUlt + ms;
  avisoEvento = v;
}

static void aviso(const char *chave, const char *textoTxt, const char *icone, const char *quem, unsigned ms) {
  const JsMotor *m = juntos_motor();
  const JsMembro *p = m && quem ? jsm_membro(m, quem) : NULL;
  if (!textoTxt || !*textoTxt || (juntos_ativo() && !juntos_no_player())) return;
  if (!noPlayer() && juntos_id()[0] && !juntos_banner()) return;
  if (noPlayer() && !lobbyAberto) {
    AvisoSala v = novoAviso(chave, textoTxt, icone ? icone : "aj_users", p);
    v.erro = !strcmp(chave, "juntos:erro");
    notificar(v, ms);
    return;
  }
  {
    IlhaAvisoEx e;
    memset(&e, 0, sizeof e);
    e.chave = chave; e.tipo = ILHA_ACENTO; e.icone = icone ? icone : "aj_users"; e.texto = textoTxt; e.ms = ms;
    if (p) { e.rosto = p->av; e.rostoNome = p->nome; }
    ilha_avisar_ex(&e);
  }
}

static const char *nomeDe(const char *id, const char *reserva) {
  const JsMotor *m = juntos_motor();
  const JsMembro *p = m && id ? jsm_membro(m, id) : NULL;
  if (p && p->nome[0]) return p->nome;
  return reserva && *reserva ? reserva : "?";
}

// --- convite ---------------------------------------------------------------------------------
void juntosui_convite(const JuntosConvite *c) {
  static IlhaModal m;
  IlhaAvisoEx e;
  char txt[320], f1[120], f2[200], chave[64];
  conv = *c;
  memset(&m, 0, sizeof m);
  snprintf(m.kicker, sizeof m.kicker, "%s", i18n("Assistir Juntos"));
  snprintf(m.titulo, sizeof m.titulo, "%s", c->titulo);
  if (c->imp.rotulo[0]) snprintf(m.linha, sizeof m.linha, i18n("Fonte de %s: %s"), c->deNome, c->imp.rotulo);
  snprintf(m.texto, sizeof m.texto, "%s",
           i18n("Cada um assiste pela própria conta. Se a sua fonte for outra versão, o app avisa."));
  snprintf(m.arte, sizeof m.arte, "%s", c->poster);
  snprintf(m.rosto, sizeof m.rosto, "%s", c->deAv);
  snprintf(m.rostoNome, sizeof m.rostoNome, "%s", c->deNome);
  m.tipo = ILHA_ACENTO;
  m.nBotoes = 3;
  snprintf(m.botao[0], sizeof m.botao[0], "%s", i18n("Entrar na sala"));
  snprintf(m.botaoIcone[0], sizeof m.botaoIcone[0], "aj_users");
  snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Agora não"));
  snprintf(m.botao[2], sizeof m.botao[2], "%s", i18n("Não receber convites desta pessoa"));
  snprintf(m.botaoIcone[2], sizeof m.botaoIcone[2], "aj_x");
  snprintf(txt, sizeof txt, i18n("%s te chamou para assistir %s"), ilha_forte(f1, sizeof f1, c->deNome),
           ilha_forte(f2, sizeof f2, c->titulo));
  snprintf(chave, sizeof chave, "juntos:c:%s", c->id);
  memset(&e, 0, sizeof e);
  e.chave = chave; e.tipo = ILHA_ACENTO; e.texto = txt; e.ms = 12000u; e.modal = &m;
  e.rosto = c->deAv; e.rostoNome = c->deNome; e.capa = c->poster;
  ilha_avisar_ex(&e);
  if (playerVisivel()) player_toast_ex(txt, 5000, "aj_users", 0);
  printf("[juntos] convite na ilha\n");
}

void juntosui_acao(const char *chave, int botao) {
  if (!strncmp(chave, "juntos:c:", 9)) {
    const char *id = chave + 9;
    if (strcmp(id, conv.id)) return;
    if (botao == 1) juntos_entrar_id(id);
    else if (botao == 2) juntos_recusar(id);
    else if (botao == 3) { juntos_silenciar(conv.deId); juntos_recusar(id); }
  }
}

// --- eventos da sala -------------------------------------------------------------------------
static void poeBolha(const char *quem, const char *icone, const char *txt, unsigned ms) {
  const JsMotor *m = juntos_motor();
  const JsMembro *p = m ? jsm_membro(m, quem) : NULL;
  if (txt && (!txt[0] || infantil())) return;
  memmove(bolha + 1, bolha, sizeof bolha[0] * (BOLHAS - 1));
  MensagemSala *b = &bolha[0];
  *b = (MensagemSala){ .desde = agoraUlt, .ate = agoraUlt + ms };
  snprintf(b->quem, sizeof b->quem, "%s", quem);
  if (p) {
    snprintf(b->nome, sizeof b->nome, "%s", p->nome);
    snprintf(b->av, sizeof b->av, "%s", p->av);
  }
  if (icone) snprintf(b->icone, sizeof b->icone, "%s", icone);
  if (txt) snprintf(b->txt, sizeof b->txt, "%s", txt);
  if (txt && painelFechado && camada == CAMADA_NADA) {
    char linha[384];
    snprintf(linha, sizeof linha, "%s · %s", b->nome, b->txt);
    notificar(novoAviso("mensagem", linha, "aj_message-square", p), ms);
  }
}

static void textoAcao(const JsEvento *e, char *t, size_t n) {
  const char *quem = e->txt[0] ? e->txt : nomeDe(e->quem, "");
  t[0] = 0;
  if (!strcmp(e->k, "pausa")) snprintf(t, n, i18n("%s pausou"), quem);
  else if (!strcmp(e->k, "play")) snprintf(t, n, i18n("%s continuou"), quem);
  else if (!strcmp(e->k, "comecar")) snprintf(t, n, i18n("%s começou a sala"), quem);
  else if (!strcmp(e->k, "proximo")) snprintf(t, n, i18n("%s foi para o próximo episódio"), quem);
  else if (!strcmp(e->k, "seek")) {
    if (e->n < 0) snprintf(t, n, i18n("%s voltou %d s"), quem, -e->n);
    else snprintf(t, n, i18n("%s avançou %d s"), quem, e->n);
  }
}

void juntosui_evento(const JsEvento *e) {
  if (!juntos_no_player()) return;
  const JsMotor *m = juntos_motor();
  char t[300];
  int souEu = m && !strcmp(e->quem, m->eu);
  switch (e->tipo) {
    case JSV_ACAO:
      if (!strcmp(e->k, "comecar")) mostrarQr = 0;
      if (souEu) break;
      textoAcao(e, t, sizeof t);
      aviso("juntos:acao", t, !strcmp(e->k, "pausa") ? "aj_pause" : "aj_play", e->quem, 2500u);
      break;
    case JSV_AVISO: {
      const char *n = e->txt[0] ? e->txt : nomeDe(e->quem, "");
      if (souEu && strcmp(e->k, "anfitriao")) break;
      t[0] = 0;
      if (!strcmp(e->k, "entrou")) snprintf(t, sizeof t, i18n("%s entrou"), n);
      else if (!strcmp(e->k, "voltou")) snprintf(t, sizeof t, i18n("%s voltou"), n);
      else if (!strcmp(e->k, "saiu")) {
        snprintf(t, sizeof t, i18n("%s saiu da sala"), n);
        if (lobbyAberto || !noPlayer()) {
          aviso("juntos:aviso", t, "aj_users", e->quem, 3500);
          break;
        }
        AvisoSala v = novoAviso("saiu", t, NULL, m ? jsm_membro(m, e->quem) : NULL);
        snprintf(v.nome, sizeof v.nome, "%s", n);
        notificar(v, 3500);
        break;
      }
      else if (!strcmp(e->k, "ausente")) snprintf(t, sizeof t, i18n("%s saiu por um momento"), n);
      else if (!strcmp(e->k, "anfitriao")) {
        if (souEu) snprintf(t, sizeof t, "%s", i18n("Você controla a sala"));
        else snprintf(t, sizeof t, i18n("Agora %s controla"), n);
      } else if (!strcmp(e->k, "esperando")) break;
      else if (!strcmp(e->k, "seguindo")) snprintf(t, sizeof t, i18n("%s continua carregando. A sala segue sem esperar."), n);
      else if (!strcmp(e->k, "pediu_pausa")) snprintf(t, sizeof t, i18n("%s pediu uma pausa"), n);
      else if (!strcmp(e->k, "semfonte")) snprintf(t, sizeof t, i18n("%s não achou fonte para este título"), n);
      if (t[0]) aviso("juntos:aviso", t, !strcmp(e->k, "pediu_pausa") ? "aj_pause" : "aj_users", e->quem,
                      3500u);
      break;
    }
    case JSV_REACAO: { char ic[40]; iconeReacao(ic, sizeof ic, e->k); poeBolha(e->quem, ic, NULL, BOLHA_MS); break; }
    case JSV_FRASE: poeBolha(e->quem, NULL, frase(e->k), BOLHA_MS + 1000); break;
    case JSV_CHAT: poeBolha(e->quem, "aj_message-square", e->txt, CHAT_MS); break;
    case JSV_PEDIDO:
      snprintf(pedidoId, sizeof pedidoId, "%s", e->quem);
      snprintf(pedidoNome, sizeof pedidoNome, "%s", e->nome[0] ? e->nome : "?");
      snprintf(pedidoAv, sizeof pedidoAv, "%s", e->txt);
      camada = CAMADA_PEDIDO; foco = 0;
      break;
    case JSV_PEDIR_PAUSA: {
      const char *quemNome = nomeDe(e->quem, e->txt);
      snprintf(t, sizeof t, i18n("%s pediu uma pausa"), quemNome);
      if (juntos_sou_anfitriao() && noPlayer() && !lobbyAberto) {
        if (!pausaId[0]) {
          pausaAte = agoraUlt + 12000u;
          snprintf(pausaId, sizeof pausaId, "%s", e->quem);
          snprintf(pausaNome, sizeof pausaNome, "%s", quemNome);
        }
      } else aviso("juntos:pedir", t, "aj_pause", e->quem, 5000u);
      break;
    }
    case JSV_RECUSADO:
      if (!strcmp(e->k, "anfitriao")) aviso("juntos:erro", i18n("O anfitrião não aceitou a entrada"), "aj_x", NULL, 5000u);
      break;
    case JSV_SINCRONIZANDO: if (noPlayer()) player_toast_ex(i18n("Sincronizando…"), 1500, "aj_rotate-cw", 0); break;
    case JSV_AGUARDANDO: aviso("juntos:aguarda", i18n("Esperando o anfitrião aceitar…"), "aj_users", NULL, 8000u); break;
    case JSV_CELULAR: qrPendente = 0; break;
    case JSV_FIM: {
      char dur[48] = "";
      if (e->n >= 3600) snprintf(dur, sizeof dur, "%d h %d min", e->n / 3600, (e->n % 3600) / 60);
      else snprintf(dur, sizeof dur, "%d min", e->n / 60 > 0 ? e->n / 60 : 1);
      snprintf(t, sizeof t, i18n("Sala encerrada · %s"), dur);
      if (noPlayer()) player_toast_ex(t, 6000, "aj_users", 0);
      else aviso("juntos:fim", t, "aj_users", NULL, 6000u);
      break;
    }
    default: break;
  }
}

void juntosui_erro(const char *k) {
  const char *t = NULL;
  if (!strcmp(k, "removido")) t = i18n("Você foi removido da sala");
  else if (!strcmp(k, "recusado")) t = i18n("O pedido não foi aceito");
  else if (!strcmp(k, "cheia")) t = i18n("A sala já está cheia");
  else if (!strcmp(k, "fim")) t = i18n("Esta sala foi encerrada");
  else if (!strcmp(k, "sem_sala")) t = i18n("Sala não encontrada");
  else if (!strcmp(k, "codigo") || !strcmp(k, "not_found")) t = i18n("Código inválido ou expirado");
  else if (!strcmp(k, "caiu")) t = i18n("Você saiu da sala porque a conexão caiu");
  else if (!strcmp(k, "rede")) t = i18n("Não foi possível falar com a sala agora");
  if (t) {
    if (noPlayer()) player_toast_ex(t, 4500, "aj_users", 1);
    else ilha_avisar("juntos:erro", ILHA_ERRO, "aj_users", t, 4500u, 0);
  }
}

void juntosui_sala_abriu(void) {
  if (!juntos_no_player()) return;
  if (escolhendoFilme || camada == CAMADA_CODIGO || camada == CAMADA_SAIR_ENTRAR) {
    foco = focoSala;
    escolhendoFilme = 0;
  } else if (camada != CAMADA_SALA) {
    foco = focoAcao = 0;
  }
  if (camada != CAMADA_SALA) printf("[juntos] lobby: shown (focus %d)\n", foco);
  congeladoS = -1; convScroll = 0.0f;
  t39Ativo = 0; t39Anim = 0;
  t38SemFonteLocal = t38NenhumaFonte = 0;
  camada = CAMADA_SALA;
  lobbyAberto = 1;
  conviteSobrePlayer = 0;
  qrPendente = mostrarQr && !juntos_url_celular()[0];
  if (!qrPendente) mostrarQr = 0;
}

void juntosui_sala_fechou(void) {
  ilha_cartao(ILHA_JUNTOS, NULL);
  memset(&forma, 0, sizeof forma);
  memset(&saidaCinema, 0, sizeof saidaCinema);
  avisoEvento = avisoAtual = avisoAnterior = (AvisoSala){0};
  avisoW = avisoOrigem = 173;
  avisoProgresso = carga = recuoDe = rostosSala = 0;
  pausaAte = rostosAte = 0;
  desenhaIlhaSala = reconectava = painelFechado = soltarOk = 0;
  pausaId[0] = pausaNome[0] = painelId[0] = alvoDesenhado[0] = 0;
  camada = camadaVisual = CAMADA_NADA;
  entrada = 0;
  lobbyAberto = cinema = mostrarQr = conviteSobrePlayer = qrPendente = escolhendoFilme = okSegurando = 0;
  pediuReproduzir = pediuEscolherFilme = pediuFontes = pediuFecharPlayer = 0;
  foco = focoSala = focoAcao = focoAjustes = focoConv = 0;
  arteFundoSolido = 0; arteFundoAnim = 0.0f; forcarQr = 0;
  ajustesAnim = sairEntrarAnim = convAnim = 0;
  convScroll = 0.0f; congeladoS = -1;
  nAmigos = 0;
  memset(amigoId, 0, sizeof amigoId);
  memset(amigoNome, 0, sizeof amigoNome);
  memset(amigoAv, 0, sizeof amigoAv);
  memset(marcado, 0, sizeof marcado);
  t38SemFonteLocal = t38NenhumaFonte = 0;
  ilhaAvisoTipo = 0; ilhaAvisoAnim = 0;
  stream_folha_sala_h = NULL; stream_folha_sala_desenhar = NULL;
  memset(bolha, 0, sizeof bolha);
  ilha_avisar("juntos:active", 0, NULL, NULL, 0, 0);
}

void juntosui_sala_descartada(void) {
  t39Ativo = 1;
  t39Desde = agoraUlt ? agoraUlt : SDL_GetTicks();
  t39Anim = 0.0f;
}

int juntosui_cobre_ilha(void) {
  if (t39Ativo || t39Anim > 0.01f) return 1;
  if (juntosui_cobre_tela()) return 1;
  return 0;
}

void juntosui_fonte_diferente(int v, int pal) {
  const char *t = NULL;
  if (v == JSF_NENHUMA) {
    t38SemFonteLocal = 1;
    t38NenhumaFonte = !pal;
    t = pal ? i18n("Clipe de aviso detectado · trocando de fonte…")
            : i18n("Nenhuma fonte encontrada");
    if (pal) {
      ilha_avisar("juntos:fonte", ILHA_INFO, "aj_layers", t, 5000u, 0);
      if (noPlayer()) player_toast_ex(t, 5000, "aj_layers", 0);
      return;
    }
  } else if (v == JSF_DIFERENTE) {
    t38SemFonteLocal = 0;
    t38NenhumaFonte = 0;
    t = pal ? i18n("Sua fonte é uma versão PAL, mais rápida. Pode desalinhar.")
            : i18n("Sua fonte tem duração diferente. Pode desalinhar em cenas.");
  } else {
    t38SemFonteLocal = 0;
    t38NenhumaFonte = 0;
  }
  if (t && !t38NenhumaFonte) aviso("juntos:fonte", t, "aj_triangle-alert", NULL, 7000u);
}

void juntosui_perguntar_sair(void) {
  if (!juntos_no_player()) return;
  if (camada == CAMADA_SALA) focoSala = foco;
  camada = CAMADA_SAIR; foco = lobbyAberto ? 1 : 0;
}
int juntosui_escolhendo_filme(void) { return juntos_no_player() && escolhendoFilme; }
int juntosui_voltar_filme(void) {
  if (!juntos_no_player() || !escolhendoFilme) return 0;
  juntosui_sala_abriu();
  return 1;
}

// --- folha do anfitriao --------------------------------------------------------------------------
static void carregarAmigos(void);
void juntosui_abrir_codigo(void) {
  if (!juntos_disponivel()) {
    ilha_avisar("juntos:erro", ILHA_INFO, "aj_users", i18n("Ligue a conta Nuvio e o Social para assistir junto"), 5000u, 0);
    return;
  }
  if (juntos_ativo()) return;
  codigoDeFolha = 0;
  camada = CAMADA_CODIGO;
  codPos = 0;
}
void juntosui_abrir_folha(int idx, int t, int e) {
  if (!juntos_disponivel()) {
    ilha_avisar("juntos:erro", ILHA_INFO, "aj_users", i18n("Ligue a conta Nuvio e o Social para assistir junto"), 5000u, 0);
    return;
  }
  if (juntos_ativo() && !juntos_no_player()) return;
  if (juntos_ativo()) {
    const CatItem *ci = cat_item(idx);
    if (escolhendoFilme && ci) juntos_escolher_titulo(ci->imdb, t, e, ci->titulo, ci->poster);
    juntosui_sala_abriu(); return;
  }
  folhaIdx = idx; folhaT = t; folhaE = e;
  { const CatItem *ci = cat_item(idx); snprintf(folhaTitulo, sizeof folhaTitulo, "%s", ci ? ci->titulo : ""); }
  carregarAmigos();
  abrirSala();
}

static void carregarAmigos(void) {
  int i, n = socialvis_n_amigos();
#ifdef NV_SHOT_HOOKS
  if (n == 0 && shotAmigosLock) return;
#endif
  nAmigos = 0;
  for (i = 0; i < n && nAmigos < FOLHA_AMIGOS; i++) {
    const SvAmigo *a = socialvis_amigo(i);
    if (!a || !a->id[0]) continue;
    snprintf(amigoId[nAmigos], sizeof amigoId[0], "%s", a->id);
    snprintf(amigoNome[nAmigos], sizeof amigoNome[0], "%s", a->apelido[0] ? a->apelido : a->nome);
    snprintf(amigoAv[nAmigos], sizeof amigoAv[0], "%s", a->avatar);
    marcado[nAmigos] = 0;
    nAmigos++;
  }
}

static int folhaLinhas(void) { return nAmigos + 3; }

static void abrirSala(void) {
  const CatItem *ci = cat_item(folhaIdx);
  const char *lista[FOLHA_AMIGOS];
  int i, n = 0;
  if (!ci) return;
  for (i = 0; i < nAmigos; i++) if (marcado[i]) lista[n++] = amigoId[i];
  juntos_preparar(ci->imdb, folhaT, folhaE, ci->titulo, ci->poster, lista, n, soEu);
  if (!juntos_ativo()) return;
  juntosui_sala_abriu();
  camada = CAMADA_SALA;
}

void juntosui_abrir_folha_amigos(int idxCat, int t, int e, const char (*amigos)[96], int nAmigosArg) {
  if (!juntos_disponivel()) {
    ilha_avisar("juntos:erro", ILHA_INFO, "aj_users", i18n("Ligue a conta Nuvio e o Social para assistir junto"), 5000u, 0);
    return;
  }
  if (juntos_ativo() && !juntos_no_player()) return;
  if (juntos_ativo()) {
    const CatItem *ci = cat_item(idxCat);
    if (escolhendoFilme && ci) juntos_escolher_titulo(ci->imdb, t, e, ci->titulo, ci->poster);
    if (amigos && nAmigosArg > 0 && juntos_pode_convidar_amigos()) {
      const char *lista[FOLHA_AMIGOS];
      int k, n = 0;
      carregarAmigos();
      for (k = 0; k < nAmigosArg && n < FOLHA_AMIGOS; k++) {
        if (!amigos[k][0]) continue;
        for (int i = 0; i < nAmigos; i++)
          if (!strcmp(amigoId[i], amigos[k]) || !strcmp(amigoNome[i], amigos[k])) { lista[n++] = amigoId[i]; break; }
      }
      if (n > 0) juntos_convidar(lista, n);
    }
    juntosui_sala_abriu();
    return;
  }
  folhaIdx = idxCat; folhaT = t; folhaE = e;
  { const CatItem *ci = cat_item(idxCat); snprintf(folhaTitulo, sizeof folhaTitulo, "%s", ci ? ci->titulo : ""); }
  carregarAmigos();
  if (amigos && nAmigosArg > 0) {
    for (int k = 0; k < nAmigosArg; k++) {
      if (!amigos[k][0]) continue;
      for (int i = 0; i < nAmigos; i++)
        if (!strcmp(amigoId[i], amigos[k]) || !strcmp(amigoNome[i], amigos[k])) marcado[i] = 1;
    }
  }
  camada = CAMADA_FOLHA;
  foco = 0;
}

static void abrirConvite(int sobrePlayer);
void juntosui_abrir_convidar_player(void) {
  if (!juntos_no_player()) return;
  abrirConvite(!lobbyAberto);
}

int juntosui_pediu_reproduzir(void) { int p = pediuReproduzir && (!juntos_ativo() || juntos_no_player()); pediuReproduzir = 0; return p; }
int juntosui_pediu_escolher_filme(void) { int p = pediuEscolherFilme && juntos_no_player(); pediuEscolherFilme = 0; return p; }
int juntosui_pediu_fechar_player(void) { int p = pediuFecharPlayer && (!juntos_ativo() || juntos_no_player()); pediuFecharPlayer = 0; return p; }
int juntosui_pediu_fontes(void) { int p = pediuFontes && juntos_no_player(); pediuFontes = 0; return p; }
int juntosui_pediu_escolher_grupo(void) { int p = pediuGrupo; pediuGrupo = 0; return p; }
int juntosui_aberta(void) { return (!juntos_ativo() || juntos_no_player()) && (camada != CAMADA_NADA || okSegurando); }
int juntosui_cobre_tela(void) {
  if (juntos_ativo() && !juntos_no_player()) return 0;
  return (camadaVisual == CAMADA_SALA || camadaVisual == CAMADA_AJUSTES || camadaVisual == CAMADA_SAIR_ENTRAR) &&
         !conviteSobrePlayer && !escolhendoFilme && !cinema && anim_suave(entrada) >= .9999f;
}

// --- botoes do lobby (F10 Lote 1 D-90: 4 acoes principais, 6 no T28b congelado) ---------------
enum { BT_TENTAR = 0, BT_SAIR_CONG, BT_COMECAR, BT_CONVIDAR, BT_AJUSTES, BT_SAIR, BT_TRAVA, BT_ESPERA, BT_FONTES, BT_FILME, BT_CODIGO, BT_N };

static int comecarDesabilitado(void) {
  if (t28bAtivo() || t38NenhumaFonte || t38SemFonteLocal) return 1;
  const JsMotor *m = juntos_motor();
  if (m) {
    const JsMembro *eu = jsm_membro(m, m->eu);
    if (eu && !strcmp(eu->st, "semfonte")) return 1;
  }
  return 0;
}

static int botaoLobbyDesabilitado(int b) {
  if (t28bAtivo()) return b != BT_TENTAR && b != BT_SAIR_CONG;
  if (b == BT_COMECAR) return comecarDesabilitado();
  return 0;
}

static int botoesSala(int *b) {
  int n = 0;
  if (t28bAtivo()) {
    b[n++] = BT_TENTAR;
    b[n++] = BT_SAIR_CONG;
    if (juntos_sou_anfitriao()) b[n++] = BT_COMECAR;
    b[n++] = BT_CONVIDAR;
    if (juntos_sou_anfitriao()) b[n++] = BT_AJUSTES;
    b[n++] = BT_SAIR;
    return n;
  }
  if (juntos_sou_anfitriao()) b[n++] = BT_COMECAR;
  b[n++] = BT_CONVIDAR;
  if (juntos_sou_anfitriao()) b[n++] = BT_AJUSTES;
  b[n++] = BT_SAIR;
  return n;
}

static const char *rotuloBotao(int b) {
  const JsMotor *m = juntos_motor();
  if (b == BT_TENTAR) return i18n("Tentar de novo");
  if (b == BT_SAIR_CONG) return i18n("Sair da sala");
  if (b == BT_COMECAR) return m && todosProntos(m) ? i18n("Começar juntos") : i18n("Começar agora");
  if (b == BT_CONVIDAR) return i18n("Convidar");
  if (b == BT_AJUSTES) return i18n("Ajustes da sala");
  if (b == BT_FILME) return i18n("Escolher outro");
  if (b == BT_FONTES) return i18n("Fontes");
  if (b == BT_CODIGO) return i18n("Entrar com código");
  if (b == BT_TRAVA) return m && m->sala.controleAnf ? i18n("Só eu controlo") : i18n("Todos controlam");
  if (b == BT_ESPERA) {
    static char e[48];
    snprintf(e, sizeof e, i18n("Espera por quem chega: %d s"), m ? m->sala.espera : 20);
    return e;
  }
  return juntos_sou_anfitriao() ? i18n("Encerrar sala") : i18n("Sair da sala");
}

static const char *iconeBotao(int b) {
  if (b == BT_TENTAR) return "aj_refresh-cw";
  if (b == BT_FILME) return "aj_clapperboard";
  if (b == BT_FONTES) return "aj_layers";
  if (b == BT_CODIGO) return "aj_key-round";
  return NULL;
}

static int proxEspera(const JsMotor *m) { return !m || m->sala.espera == 20 ? 60 : m->sala.espera == 60 ? 10 : 20; }

static void enviarParaCelular(void);
static const char *nomeCelularAtual(void) {
#ifdef NV_SHOT_HOOKS
  if (shotCelNome[0]) return shotCelNome;
#endif
  static CompDispositivo ds[4];
  int n = companion_dispositivos(ds, 4);
  for (int i = 0; i < n; i++) if (ds[i].online && ds[i].nome[0]) return ds[i].nome;
  for (int i = 0; i < n; i++) if (ds[i].nome[0]) return ds[i].nome;
  return NULL;
}

static int temLinhaCelularConvite(void) {
  return nomeCelularAtual() != NULL;
}

static int convItemValido(int f, int modo) {
  if (f == -2) return modo == 1;
  if (f == -1) return modo == 2 || temLinhaCelularConvite();
  return f >= 0 && f < nAmigos;
}

static int convPrimeiroFoco(int modo, const JsMotor *m) {
  if (modo == 1) return -2;
  for (int i = 0; i < nAmigos; i++) {
    int dentro = 0;
    for (int j = 0; m && j < m->sala.n; j++) dentro |= !strcmp(m->sala.m[j].id, amigoId[i]);
    if (!dentro) return i;
  }
  if (nAmigos > 0) return 0;
  return -1;
}

static float convAmigosTopOffset(int modo) {
  if (modo == 2) return 76.0f + 76.0f + 102.0f + 26.0f;
  return 76.0f + 76.0f + 220.0f + (temLinhaCelularConvite() ? 80.0f : 0.0f) + 26.0f;
}

static float convBodyH(int modo) {
  float hdr = modo == 2
      ? (12 + 40 + 20 + 56 + 20 + 82 + 20)
      : (12 + 40 + 20 + 48 + 20 + 210 + (temLinhaCelularConvite() ? (20 + 60 + 20) : 20));
  if (!juntos_pode_convidar_amigos()) return hdr + 32;
  return hdr + 28 + (nAmigos > 0 ? nAmigos : 1) * 68 + 32;
}

static void abrirConvite(int sobrePlayer) {
  const JsMotor *m = juntos_motor();
  conviteSobrePlayer = sobrePlayer;
  camada = CAMADA_SALA;
  convScroll = 0.0f;
  forcarQr = 0;
  if (convModoAtual() == 2) {
    enviarParaCelular();
    if (camada == CAMADA_NADA) return;
  }
  if (juntos_pode_convidar_amigos()) carregarAmigos();
  else nAmigos = 0;
  focoConv = convPrimeiroFoco(convModoAtual(), m);
  mostrarQr = 1;
  qrPendente = !juntos_url_celular()[0];
  if (qrPendente) juntos_pedir_celular();
  printf("[juntos] lobby: invite panel open (%d friend(s), qr=%d)\n", nAmigos, !qrPendente);
}

static void convidarAmigo(int i) {
  if (i < 0 || i >= nAmigos) return;
  const char *lista[1] = { amigoId[i] };
  const JsMotor *m = juntos_motor();
  for (int j = 0; m && j < m->sala.n; j++) if (!strcmp(m->sala.m[j].id, amigoId[i])) return;
  if (!juntos_pode_convidar_amigos() || juntos_convite_confirmado(amigoId[i])) return;
  juntos_convidar(lista, 1);
}

static void enviadoCelular(void) {
  const JsMotor *m = juntos_motor();
  if (!m || !conviteSobrePlayer) return;
  const JsMembro *eu = jsm_membro(m, m->eu);
  if (!eu) return;
  char linha[256];
  snprintf(linha, sizeof linha, i18n("Enviado para o celular de %s"), eu->nome);
  notificar(novoAviso("celular", linha, NULL, eu), 3500);
  mostrarQr = conviteSobrePlayer = qrPendente = 0;
  camada = CAMADA_NADA;
}
#ifdef NV_SHOT_HOOKS
void juntosui_shot_enviado(void) { conviteSobrePlayer = 1; enviadoCelular(); }
void juntosui_shot_cinema_saida(void) {
  camada = camadaVisual = CAMADA_SALA;
  lobbyAberto = cinema = 1;
  foco = 0;
  cinemaAnim = entrada = 1;
}
#endif

static void enviarParaCelular(void) {
  CompDispositivo ds[4];
  int n = companion_dispositivos(ds, 4);
  const char *celId = n > 0 ? ds[0].celId : "";
  for (int i = 0; i < n; i++) if (ds[i].online) { celId = ds[i].celId; break; }
  int enviado = celId[0] && companion_chamar_celular(celId, "sala");
  forcarQr = !enviado;
  if (enviado && conviteSobrePlayer) {
    // O player fecha a gaveta antes do QR. compPassoSala encaminha o novo código.
    juntos_pedir_celular_para(celId);
    enviadoCelular();
  }
}

static void apertarSala(int b) {
  if (botaoLobbyDesabilitado(b)) return;
  const JsMotor *m = juntos_motor();
  switch (b) {
    case BT_TENTAR:
      juntos_tentar_reconectar();
#ifdef NV_SHOT_HOOKS
      if (shotT28 == 2) { shotT28 = 1; ilhaAvisoTipo = 1; }
#endif
      break;
    case BT_SAIR_CONG:
      if (juntos_sou_anfitriao() && m && m->sala.n <= 1) juntos_encerrar();
      juntos_sair();
      pediuFecharPlayer = 1;
      break;
    case BT_COMECAR: {
      int comecou = juntos_comecar();
      if (comecou < 0)
        player_toast_ex(i18n("Esperando a fonte terminar de abrir"), 2500, "aj_loader", 0);
      else if (comecou > 0) {
        if (!juntos_ativo()) {
          juntosui_sala_fechou();
          player_juntos_pausar(0);
        }
        else if (m) printf("[juntos] start: countdown armed by %s (%d member(s))\n", m->eu, m->sala.n);
      }
      break;
    }
    case BT_CONVIDAR: focoSala = foco; abrirConvite(0); break;
    case BT_AJUSTES:
      focoSala = foco;
      focoAjustes = 0;
      foco = 0;
      camada = CAMADA_AJUSTES;
      break;
    case BT_SAIR:
      focoSala = foco;
      if (m && m->sala.n <= 1) {
        int eraLobby = (m->sala.rel.estado == JSE_LOBBY) && juntos_sou_anfitriao();
        if (juntos_sou_anfitriao()) juntos_encerrar();
        juntos_sair();
        pediuFecharPlayer = 1;
        if (eraLobby) juntosui_sala_descartada();
      } else {
        juntosui_perguntar_sair();
      }
      break;
    case BT_FILME:
      if (!m || !m->temSala) break;
      focoSala = foco;
      escolhendoFilme = 1;
      pediuEscolherFilme = 1;
      camada = CAMADA_NADA;
      break;
    case BT_FONTES: focoSala = foco; mostrarQr = 0; pediuFontes = 1; break;
    case BT_TRAVA: if (m) juntos_controle_anfitriao(!m->sala.controleAnf); break;
    case BT_ESPERA: if (m) juntos_definir_espera(proxEspera(m)); break;
    case BT_CODIGO: focoSala = foco; codigoDeFolha = 0; camada = CAMADA_CODIGO; codPos = 0; break;
  }
}

// --- barra lateral (CH+ durante o filme) -------------------------------------------------------
void juntosui_abrir_reacoes(void) {
  if (!noPlayer() || lobbyAberto || t28bAtivo()) return;
  camada = CAMADA_REACOES;
  foco = 0;
}

void juntosui_comecar_sem(void) {
  if (juntos_sou_anfitriao() && juntosui_esperando(NULL)) juntos_ao_alternar(0);
}

static void enviarReacao(int i) {
  JsMotor *m = (JsMotor *)juntos_motor();
  if (!m || t28bAtivo() || i < 0) return;
  if (i < 5) jsm_reacao(m, REACOES[i]);
  else if (i < 8 && !infantil()) jsm_frase(m, FRASES[i - 5]);
}

static int indicePainel(const JsMotor *m) {
  for (int i = 0; i < m->sala.n; i++) if (!strcmp(m->sala.m[i].id, painelId)) return i;
  return -1;
}

static void focarPainel(int i) {
  const JsMotor *m = juntos_motor();
  if (!m || i < 0 || i > P_SAIR) return;
  if (i < JSP_MEMBROS) {
    if (i >= m->sala.n) return;
    snprintf(painelId, sizeof painelId, "%s", m->sala.m[i].id);
  }
  foco = i;
}

static void abrirPainel(void) {
  const JsMotor *m = juntos_motor();
  if (!m || !m->temSala) return;
  carregarAmigos();
  camada = CAMADA_PAINEL;
  quedaOrigem = t28bAtivo();
  painelFechado = 0;
  alvoDesenhado[0] = 0;
  const JsMembro *eu = jsm_membro(m, m->eu);
  focarPainel(eu ? (int)(eu - m->sala.m) : 0);
  if (quedaOrigem) foco = P_TENTAR;
}

static void fecharPainel(void) {
  painelFechado = 1;
  camada = CAMADA_NADA;
}

static void conferirPainel(const JsMotor *m) {
  if (t28bAtivo()) {
    if (foco != P_SAIR) foco = P_TENTAR;
    return;
  }
  int i = indicePainel(m);
  if (t28aAtivo() && foco >= P_REACAO && foco != P_SAIR) foco = P_TENTAR;
  if (foco == P_TENTAR || (foco <= P_REMOVER && i < 0)) {
    if (m->sala.n) focarPainel(0);
    else foco = P_SAIR;
  } else if (foco < JSP_MEMBROS) foco = i;
  else if (foco <= P_REMOVER && (!juntos_sou_anfitriao() || m->sala.m[i].anf || t28aAtivo() ||
                               (foco == P_PASSAR && !m->sala.m[i].on))) foco = i;
  if ((foco == P_ESPERA && !juntos_sou_anfitriao()) ||
      (foco == P_CONTROLE && !juntos_sou_anfitriao() && juntos_pode_controlar())) foco = P_SAIR;
  if (foco == P_FRASES && infantil()) foco = P_REACAO;
}

static void apertarPainel(int i) {
  JsMotor *m = (JsMotor *)juntos_motor();
  if (!m || !noPlayer()) return;
  conferirPainel(m);
  if (foco != i) return;
  if (i == P_SAIR) juntosui_perguntar_sair();
  else if (i == P_TENTAR) juntos_tentar_reconectar();
  else if (i == P_PASSAR || i == P_REMOVER) {
    if (jsm_moderar(m, painelId, i == P_REMOVER) < 0) juntosui_erro("rede");
  } else if (i >= P_REACAO && i < P_FRASES) enviarReacao(i - P_REACAO);
  else if (i == P_FRASES) { juntosui_abrir_reacoes(); foco = 5; }
  else if (i == P_ESPERA) juntos_definir_espera(proxEspera(m));
  else if (i == P_CONTROLE && juntos_sou_anfitriao()) juntos_controle_anfitriao(!m->sala.controleAnf);
  else if (i == P_CONTROLE && juntos_pedir_pausa() > 0) {
    fecharPainel();
    aviso("pausa", i18n("Pedido de pausa enviado"), "aj_pause", NULL, 2500);
  }
}

static void moverPainel(const JsMotor *m, SDL_Keycode k) {
  int i = indicePainel(m);
  int controle = juntos_sou_anfitriao() || !juntos_pode_controlar();
  if (t28bAtivo()) {
    if (k == SDLK_LEFT) foco = P_TENTAR;
    if (k == SDLK_RIGHT) foco = P_SAIR;
  } else if (t28aAtivo()) {
    if (k == SDLK_UP && foco == P_SAIR) focarPainel(m->sala.n - 1);
    else if (k == SDLK_UP && i > 0) focarPainel(i - 1);
    if (k == SDLK_DOWN && foco != P_SAIR) focarPainel(i + 1 < m->sala.n ? i + 1 : P_SAIR);
  } else if (foco <= P_REMOVER && i >= 0) {
    if (k == SDLK_UP && i) focarPainel(i - 1);
    if (k == SDLK_DOWN) focarPainel(i + 1 < m->sala.n ? i + 1 : P_REACAO);
    if (k == SDLK_LEFT && foco >= P_PASSAR) foco = foco == P_REMOVER && m->sala.m[i].on ? P_PASSAR : i;
    if (k == SDLK_RIGHT && juntos_sou_anfitriao() && !m->sala.m[i].anf && !t28aAtivo())
      foco = foco < P_PASSAR && m->sala.m[i].on ? P_PASSAR : P_REMOVER;
  } else if (foco >= P_REACAO && foco <= P_FRASES) {
    if (k == SDLK_LEFT && foco > P_REACAO) foco--;
    if (k == SDLK_RIGHT && foco < P_FRASES - infantil()) foco++;
    if (k == SDLK_UP) focarPainel(m->sala.n - 1);
    if (k == SDLK_DOWN) foco = controle ? P_CONTROLE : P_SAIR;
  } else if (foco == P_SAIR) {
    if (k == SDLK_UP) foco = controle ? P_CONTROLE : P_REACAO;
  } else {
    if (k == SDLK_UP) foco = P_REACAO;
    if (k == SDLK_DOWN) foco = P_SAIR;
    if (k == SDLK_LEFT) foco = P_CONTROLE;
    if (k == SDLK_RIGHT && juntos_sou_anfitriao()) foco = P_ESPERA;
  }
}

static void sairCinema(void) {
  lobbyAberto = 0;
  camada = CAMADA_NADA;
  saidaCinema.ativo = 1;
  saidaCinema.temTecla = 0;
  saidaCinema.desde = agoraUlt;
}

static Uint32 tempoInput(void) {
#ifdef NV_SHOT_HOOKS
  if (shotPlayer) return agoraUlt;
#endif
  return SDL_GetTicks();
}

static void concluirCarga(void) {
  okSegurando = 0;
  soltarOk = 1;
  recuoDe = 0;
  carga = 1;
  juntosui_abrir_reacoes();
}

static void pontAtivarPergunta(int a, int b);
static int ehCanal(const SDL_Event *e, int mais) {
  SDL_Keycode k = e->key.keysym.sym;
  int sc = e->key.keysym.scancode;
  return mais ? k == SDLK_PAGEUP || sc == NV_SCANCODE_CH_UP || k == SDLK_s || sc == NV_SCANCODE_BLUE
              : k == SDLK_PAGEDOWN || sc == NV_SCANCODE_CH_DOWN;
}

static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE; }
static void confirmarSairEntrar(const JsMotor *m) {
  if (juntos_sou_anfitriao() && m && m->sala.n <= 1) juntos_encerrar();
  juntos_sair();
  pediuFecharPlayer = 1;
  lobbyAberto = 0;
  codigoDeFolha = 0;
  codPos = 0;
  camada = CAMADA_CODIGO;
}

int juntosui_evento_sdl(const SDL_Event *e) {
  const JsMotor *m = juntos_motor();
  if (juntos_ativo() && !juntos_no_player()) return 0;
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  SDL_Keycode k = e->key.keysym.sym;
  if (soltarOk && ehOk(k)) {
    if (e->type == SDL_KEYDOWN && e->key.repeat) return 1;
    soltarOk = 0;
    if (e->type == SDL_KEYUP) return 1;
  }
  if (stream_folha_aberta() || juntosui_opcoes_visiveis() || central_aberta()) {
    okSegurando = 0;
    return 0;
  }
  if (saidaCinema.ativo) {
    if ((Uint32)(agoraUlt - saidaCinema.desde) < (ajustes_animacoes_reduzidas_usuario() ? 60u : 566u)) {
      if (e->type == SDL_KEYDOWN && !e->key.repeat && !saidaCinema.temTecla) {
        saidaCinema.tecla = *e;
        saidaCinema.temTecla = 1;
      }
      return 1;
    }
    return 0;
  }
  if (camada == CAMADA_NADA && forma.tipo) return 1;
  if (camadaPlayer(camada) && camada != forma.tipo && !nv_tecla_voltar(e)) return 1;
  if (camada != CAMADA_NADA && camada == forma.tipo && !formaInterativa() && !nv_tecla_voltar(e)) return 1;
  if (camada == CAMADA_NADA && noPlayer() && !lobbyAberto && !escolhendoFilme &&
      ehOk(k) && e->type == SDL_KEYDOWN && !e->key.repeat && t28bAtivo()) {
    abrirPainel();
    return 1;
  }
  if (camada == CAMADA_NADA && noPlayer() && !lobbyAberto && !escolhendoFilme && !juntosui_player_ocupado() && ehOk(k)) {
    if (e->type == SDL_KEYDOWN) {
      if (e->key.repeat || okSegurando) return 1;
      okSegurando = 1;
      okDesceEm = tempoInput();
      okEvento = *e;
      return 1;
    }
    if (!okSegurando) return 0;
    Uint32 t = tempoInput() - okDesceEm;
    if (t >= SEGURAR_OK_MS) {
      concluirCarga();
      soltarOk = 0;
    } else {
      okSegurando = 0;
      recuoEm = tempoInput();
      recuoDe = ajustes_animacoes_reduzidas_usuario() ? 0 : (float)t / SEGURAR_OK_MS;
      player_evento(&okEvento);
    }
    return 1;
  }
  if (camada != CAMADA_NADA || !ehOk(k)) okSegurando = 0;
  if (e->type == SDL_KEYDOWN && e->key.repeat && camada != CAMADA_CODIGO) {
    if (k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT) return camada != CAMADA_NADA;
  }
  if (camada == CAMADA_NADA && juntos_ativo() && noPlayer() && !escolhendoFilme && !lobbyAberto && nv_tecla_voltar(e)) {
    if (e->type == SDL_KEYDOWN && !e->key.repeat && !juntosui_player_ocupado()) {
      juntosui_perguntar_sair();
      return 1;
    }
    return 0;
  }
  if (camada == CAMADA_NADA && e->type == SDL_KEYDOWN && !e->key.repeat && juntos_ativo() && noPlayer() &&
      !escolhendoFilme && !lobbyAberto && ehCanal(e, 1)) { abrirPainel(); return 1; }
  if (camada == CAMADA_NADA) return 0;
  if (e->type == SDL_KEYUP) return 1;
  switch (camada) {
    case CAMADA_FOLHA: {
      int n = folhaLinhas();
      if (nv_tecla_voltar(e)) camada = CAMADA_NADA;
      else if (k == SDLK_UP && foco > 0) foco--;
      else if (k == SDLK_DOWN && foco < n - 1) foco++;
      else if (ehOk(k)) {
        if (foco < nAmigos) marcado[foco] = !marcado[foco];
        else if (foco == nAmigos) soEu = !soEu;
        else if (foco == nAmigos + 1) abrirSala();
        else { codigoDeFolha = 1; camada = CAMADA_CODIGO; codPos = 0; }
      }
      return 1;
    }
    case CAMADA_CODIGO: {
      if (nv_tecla_voltar(e)) {
        if (lobbyAberto) juntosui_sala_abriu();
        else if (codigoDeFolha) camada = CAMADA_FOLHA;
        else camada = CAMADA_NADA;
      } else if (codPos == 6) {
        if (k == SDLK_LEFT || k == SDLK_UP) codPos = 5;
        else if ((k == SDLK_RIGHT || k == SDLK_DOWN) && !lobbyAberto) codPos = 7;
        else if (ehOk(k)) { juntos_entrar_codigo(cod); camada = CAMADA_NADA; }
      } else if (codPos == 7) {
        if (lobbyAberto) codPos = 6;
        else if (k == SDLK_LEFT || k == SDLK_UP) codPos = 6;
        else if (ehOk(k)) { pediuGrupo = 1; camada = CAMADA_NADA; }
      } else {
        const char *p = strchr(COD_ALFA, cod[codPos]);
        int i = p ? (int)(p - COD_ALFA) : 0;
        if (k == SDLK_LEFT && codPos > 0) codPos--;
        else if (k == SDLK_RIGHT) {
          if (codPos < 5) codPos++;
          else codPos = 6;
        }
        else if (k == SDLK_UP) cod[codPos] = COD_ALFA[(i + 1) % 32];
        else if (k == SDLK_DOWN) cod[codPos] = COD_ALFA[(i + 31) % 32];
        else if (k >= SDLK_0 && k <= SDLK_9) { cod[codPos] = (char)('0' + (k - SDLK_0)); if (codPos < 5) codPos++; }
        else if (k >= SDLK_a && k <= SDLK_z) {
          char c = (char)('A' + (k - SDLK_a));
          if (strchr(COD_ALFA, c)) { cod[codPos] = c; if (codPos < 5) codPos++; }
        } else if (ehOk(k)) { juntos_entrar_codigo(cod); camada = CAMADA_NADA; }
      }
      return 1;
    }
    case CAMADA_AJUSTES: {
      int maxFoco = ajustes_vidro() ? 4 : 5;
      if (focoAjustes < 0) focoAjustes = 0;
      if (focoAjustes > maxFoco) focoAjustes = maxFoco;
      if (nv_tecla_voltar(e)) {
        camada = CAMADA_SALA;
        foco = focoSala;
      } else if (k == SDLK_UP && focoAjustes > 0) {
        focoAjustes--;
      } else if (k == SDLK_DOWN && focoAjustes < maxFoco) {
        focoAjustes++;
      } else if (ehOk(k) || ((focoAjustes == 2 || focoAjustes == 3 || focoAjustes == 5) && (k == SDLK_LEFT || k == SDLK_RIGHT))) {
        switch (focoAjustes) {
          case 0:
            if (m && m->temSala) {
              escolhendoFilme = 1;
              pediuEscolherFilme = 1;
              camada = CAMADA_NADA;
            }
            break;
          case 1:
            pediuFontes = 1;
            camada = CAMADA_SALA;
            break;
          case 2:
            if (m) juntos_definir_espera(proxEspera(m));
            break;
          case 3:
            if (m) juntos_controle_anfitriao(!m->sala.controleAnf);
            break;
          case 4:
            camada = CAMADA_SAIR_ENTRAR;
            foco = 0;
            break;
          case 5:
            if (!ajustes_vidro()) arteFundoSolido = !arteFundoSolido;
            break;
        }
      }
      if (camada == CAMADA_AJUSTES) foco = focoAjustes;
      return 1;
    }
    case CAMADA_SAIR_ENTRAR: {
      if (nv_tecla_voltar(e)) {
        camada = CAMADA_AJUSTES;
        focoAjustes = 4;
        foco = focoAjustes;
      } else if (k == SDLK_LEFT) {
        foco = 0;
      } else if (k == SDLK_RIGHT) {
        foco = 1;
      } else if (ehOk(k)) {
        if (foco == 0) {
          camada = CAMADA_AJUSTES;
          focoAjustes = 4;
          foco = focoAjustes;
        } else {
          confirmarSairEntrar(m);
        }
      }
      return 1;
    }
    case CAMADA_SALA: {
      int b[BT_N], n = botoesSala(b);
      int temVazio = !t28bAtivo() && m && m->sala.n < 5;
      if (cinema) {
        int pausado = m && m->sala.rel.estado == JSE_PAUSADO;
        int nb = (juntos_pode_controlar() || !pausado) ? 2 : 1;
        if (foco < 0 || foco >= nb) foco = 0;
        if (k == SDLK_LEFT && foco > 0) foco--;
        else if (k == SDLK_RIGHT && foco < nb - 1) foco++;
        else if (ehOk(k) && foco == 1) {
          if (juntos_pode_controlar()) juntos_ao_alternar(m && m->sala.rel.estado == JSE_TOCANDO);
          else { juntos_pedir_pausa(); player_toast_ex(i18n("Pedido de pausa enviado"), 2500, "aj_pause", 0); }
        } else if (ehOk(k) || nv_tecla_voltar(e)) {
          sairCinema();
        }
        return 1;
      }
      if (mostrarQr) {
        int modo = convModoAtual();
        if (!convItemValido(focoConv, modo)) focoConv = convPrimeiroFoco(modo, m);
        if (nv_tecla_voltar(e)) {
          mostrarQr = qrPendente = 0;
          if (conviteSobrePlayer) camada = CAMADA_NADA;
          printf("[juntos] lobby: invite panel closed\n");
        } else if (k == SDLK_UP) {
          int nf = focoConv - 1;
          while (nf >= -2 && !convItemValido(nf, modo)) nf--;
          if (nf >= -2) focoConv = nf;
        } else if (k == SDLK_DOWN) {
          int nf = focoConv + 1;
          while (nf < nAmigos && !convItemValido(nf, modo)) nf++;
          if (nf < nAmigos) focoConv = nf;
        } else if (ehOk(k) && convItemValido(focoConv, modo)) {
          if (focoConv == -2 && modo == 1) {
            juntos_pedir_celular();
            forcarQr = 1;
          } else if (focoConv == -1) {
            if (modo == 2) {
              forcarQr = 1;
              juntos_pedir_celular();
              focoConv = convPrimeiroFoco(convModoAtual(), m);
            } else {
              enviarParaCelular();
            }
          } else {
            convidarAmigo(focoConv);
          }
        }
        return 1;
      }
      if (foco >= n) foco = n - 1;
      if (foco < 0) {
        int maxS = m ? (temVazio ? m->sala.n + 1 : (m->sala.n < 5 ? m->sala.n : 5)) : 1;
        if (maxS <= 0) foco = 0;
        else if (-foco > maxS) foco = -maxS;
      }
      if (nv_tecla_voltar(e)) {
        if (m && m->sala.n <= 1) {
          apertarSala(BT_SAIR);
        } else {
          juntosui_perguntar_sair();
        }
        return 1;
      }
      if (t28bAtivo()) {
        if (foco < 0 || foco > 1) foco = 0;
        if (k == SDLK_RIGHT && foco == 0) foco = 1;
        else if (k == SDLK_LEFT && foco == 1) foco = 0;
        else if (ehOk(k)) apertarSala(b[foco]);
        focoAcao = foco;
        return 1;
      }
      if (k == SDLK_UP) {
        if (foco >= 0 && m) {
          int maxS = temVazio ? m->sala.n + 1 : m->sala.n;
          if (maxS > 0) {
            int dst = foco < maxS ? foco : maxS - 1;
            focoAcao = foco;
            foco = -(dst + 1);
          }
        }
      } else if (k == SDLK_DOWN) {
        if (foco < 0) {
          int dst = (focoAcao >= 0 && focoAcao < n && !botaoLobbyDesabilitado(b[focoAcao])) ? focoAcao : 0;
          while (dst < n && botaoLobbyDesabilitado(b[dst])) dst++;
          if (dst < n) foco = dst;
        }
      } else if (foco < 0) {
        int maxS = m ? (temVazio ? m->sala.n + 1 : (m->sala.n < 5 ? m->sala.n : 5)) : 1;
        int si = -foco - 1;
        if (k == SDLK_LEFT && si > 0) foco = -(si);
        else if (k == SDLK_RIGHT && si + 1 < maxS) foco = -(si + 2);
        else if (ehOk(k)) {
          if (m && si >= m->sala.n) {
            printf("[juntos] lobby: OK on open seat\n");
            abrirConvite(0);
          }
        }
      } else if (k == SDLK_LEFT) {
        int j = foco - 1;
        while (j >= 0 && botaoLobbyDesabilitado(b[j])) j--;
        if (j >= 0) foco = j;
      } else if (k == SDLK_RIGHT) {
        int j = foco + 1;
        while (j < n && botaoLobbyDesabilitado(b[j])) j++;
        if (j < n) foco = j;
      } else if (ehOk(k)) {
        apertarSala(b[foco]);
      }
      if (foco >= 0 && foco < n) focoAcao = foco;
      return 1;
    }
    case CAMADA_PAINEL:
      if (!m || nv_tecla_voltar(e) || ehCanal(e, 1) || ehCanal(e, 0)) fecharPainel();
      else if (ehOk(k)) apertarPainel(foco);
      else { conferirPainel(m); moverPainel(m, k); }
      return 1;
    case CAMADA_FONTES: {
      int n = m ? (m->sala.n < 5 ? m->sala.n : 5) : 0;
      if (foco > n) foco = n;
      if (nv_tecla_voltar(e) || (ehOk(k) && foco == 0)) { camada = CAMADA_SALA; foco = focoSala; }
      else if (k == SDLK_DOWN && foco < n) foco++;
      else if (k == SDLK_UP && foco > 0) foco--;
      else if (ehOk(k) && m && foco > 0 && !strcmp(m->sala.m[foco - 1].id, m->eu)
               && stream_lista_do_alvo(m->sala.ep) && stream_item(stream_atual())) {
        pediuFontes = 1; camada = CAMADA_NADA;
      }
      return 1;
    }
    case CAMADA_PAUSA:
    case CAMADA_SAIR:
      if (nv_tecla_voltar(e)) pontAtivarPergunta(lobbyAberto ? 1 : 0, 0);
      else if (k == SDLK_LEFT) foco = 0;
      else if (k == SDLK_RIGHT) foco = 1;
      else if (ehOk(k)) pontAtivarPergunta(foco, 0);
      return 1;
    case CAMADA_PEDIDO:
      if (k == SDLK_LEFT) foco = 0;
      else if (k == SDLK_RIGHT) foco = 1;
      else if (ehOk(k) || nv_tecla_voltar(e)) {
        if (m) jsm_aceitar((JsMotor *)m, pedidoId, ehOk(k) && foco == 0);
        camada = CAMADA_NADA;
      }
      return 1;
    case CAMADA_REACOES:
      if (nv_tecla_voltar(e)) camada = CAMADA_NADA;
      else if (k == SDLK_LEFT && foco > 0) foco--;
      else if (k == SDLK_RIGHT && foco < (infantil() ? 4 : 7)) foco++;
      else if (ehOk(k)) { enviarReacao(foco); camada = CAMADA_NADA; }
      return 1;
    default: return 0;
  }
}

void juntosui_atualizar(Uint32 agora) {
  float dt = ultimoQuadro ? fminf((Uint32)(agora - ultimoQuadro) / 1000.0f, .05f) : 0;
  int red = ajustes_animacoes_reduzidas_usuario();
  ultimoQuadro = agora;
  agoraUlt = agora;
  if (juntos_ativo() && !juntos_no_player()) {
    camada = camadaVisual = CAMADA_NADA;
    entrada = 0;
    lobbyAberto = cinema = mostrarQr = conviteSobrePlayer = qrPendente = escolhendoFilme = okSegurando = 0;
    pediuReproduzir = pediuEscolherFilme = pediuFontes = pediuFecharPlayer = 0;
    ajustesAnim = sairEntrarAnim = convAnim = 0;
    memset(bolha, 0, sizeof bolha);
  }
  if (okSegurando && (!noPlayer() || camada != CAMADA_NADA || juntosui_player_ocupado() || central_aberta() ||
                       stream_folha_aberta() || juntosui_opcoes_visiveis() || t28bAtivo())) okSegurando = 0;
  if (okSegurando) {
    Uint32 ms = agora - okDesceEm;
    if ((Sint32)ms < 0) ms = 0;
    carga = (float)ms / SEGURAR_OK_MS;
    if (ms >= SEGURAR_OK_MS) concluirCarga();
  } else if (camada != CAMADA_REACOES || carga < 1) {
    carga = recuoDe * fmaxf(0, 1 - (agora - recuoEm) / 120.0f);
  }
  if (saidaCinema.ativo) {
    Uint32 t = agora - saidaCinema.desde;
    if (saidaCinema.temTecla && t >= (red ? 60u : 566u)) {
      player_evento(&saidaCinema.tecla);
      saidaCinema.temTecla = 0;
    }
    if (t >= (red ? 120u : 1023u)) {
      saidaCinema.ativo = 0;
      rostosAte = agora + BOLHA_MS;
      rostosSala = 1;
    }
  }
  for (int i = 0; i < BOLHAS; i++)
    bolha[i].y = red ? i * 52 : anim_mola(bolha[i].y, i * 52, dt, 25);
  if (!juntos_ativo() && (camada == CAMADA_SALA || camada == CAMADA_REACOES || camada == CAMADA_SAIR ||
      camada == CAMADA_PEDIDO || camada == CAMADA_FONTES || camada == CAMADA_PAINEL ||
      camada == CAMADA_AJUSTES || camada == CAMADA_SAIR_ENTRAR))
    camada = CAMADA_NADA;
  if (!noPlayer() && (camada == CAMADA_REACOES || camada == CAMADA_PAINEL)) camada = CAMADA_NADA;
  if (camada == CAMADA_PAINEL && central_aberta()) camada = CAMADA_NADA;

  const JsMotor *sala = juntos_motor();
  if (sala && camada == CAMADA_PAINEL) {
    if (t28aAtivo() && !reconectava) {
      const JsMembro *eu = jsm_membro(sala, sala->eu);
      if (eu) focarPainel((int)(eu - sala->sala.m));
    }
    conferirPainel(sala);
  }
  if (camada == CAMADA_REACOES && infantil() && foco > 4) foco = 0;
  if (pausaId[0]) {
    if (SDL_TICKS_PASSED(agora, pausaAte) || !sala || !noPlayer() || !juntos_sou_anfitriao() || !jsm_membro(sala, pausaId)) {
      pausaId[0] = 0;
      if (camada == CAMADA_PAUSA) camada = CAMADA_NADA;
    } else if (camada == CAMADA_NADA && !forma.tipo && !central_aberta() && !juntosui_opcoes_visiveis() && !stream_folha_aberta()) {
      camada = CAMADA_PAUSA;
      foco = 0;
    }
  }
  if (qrPendente && sala && sala->conectado) { qrPendente = 0; juntos_pedir_celular(); }
  if (sala) {
    const JsMembro *eu = jsm_membro(sala, sala->eu);
    if (eu && !strcmp(eu->st, "pronto")) { t38SemFonteLocal = 0; t38NenhumaFonte = 0; }
    else if (eu && !strcmp(eu->st, "semfonte")) t38SemFonteLocal = 1;
  }
  if (cinema == 0 && lobbyAberto && !stream_folha_aberta() && sala && sala->temSala &&
      sala->sala.rel.estado == JSE_TOCANDO &&
      jsr_servidor(&sala->rel, (double)nv_ticks64()) >= sala->sala.rel.t0 &&
      sala->prontoAnterior && !sala->playArmado) {
    cinema = 1; cinemaAnim = 0; foco = 0; mostrarQr = qrPendente = 0;
    if (camada != CAMADA_SAIR) camada = CAMADA_SALA;
    printf("[juntos] cinema: film started under the lobby\n");
  }
  if (!sala || !sala->temSala || sala->sala.rel.estado == JSE_LOBBY) cinema = 0;
  cinemaAnim = red ? cinema : anim_mola(cinemaAnim, cinema, dt, NV_MOLA_TELA * .5f);

  if (camada == CAMADA_SALA && !mostrarQr && !cinema) {
    if (t28bAtivo()) {
      if (foco < 0 || foco > 1) foco = 0;
    } else if (foco < 0) {
      int maxS = sala ? (sala->sala.n < 5 ? sala->sala.n + 1 : 5) : 1;
      if (maxS <= 0) foco = 0;
      else if (-foco > maxS) foco = -maxS;
    } else {
      int sb[BT_N], sn = botoesSala(sb);
      if (sn > 0) {
        if (foco >= sn) foco = sn - 1;
        if (botaoLobbyDesabilitado(sb[foco])) {
          int j = 0;
          while (j < sn && botaoLobbyDesabilitado(sb[j])) j++;
          if (j < sn) foco = j;
        }
      }
    }
  }

  if (camada != CAMADA_NADA && camada != camadaVisual) {
    Camada prev = camadaVisual;
    camadaVisual = camada;
    if (!(prev == CAMADA_SALA && (camada == CAMADA_AJUSTES || camada == CAMADA_SAIR_ENTRAR)) &&
        !((prev == CAMADA_AJUSTES || prev == CAMADA_SAIR_ENTRAR) && (camada == CAMADA_SALA || camada == CAMADA_AJUSTES || camada == CAMADA_SAIR_ENTRAR))) {
      entrada = tempoEntrada = 0;
      memset(focoAnim[camadaVisual], 0, sizeof focoAnim[0]);
      memset(lugarAnim, 0, sizeof lugarAnim);
      folhaScroll = folhaVel = 0;
    }
  }
  entrada = t21_entrada(entrada, dt, camada != CAMADA_NADA);
  float alvoScroll = camada == CAMADA_FONTES ? fmaxf(0, foco - 2) * 112 : camada == CAMADA_PAINEL ? 0 :
    fmaxf(0, 48 + 40 + 72 + 48 + (foco + 1) * 76.0f + 24 - corpoAltura(948));
  folhaScroll = anim_mola2(&folhaVel, folhaScroll, alvoScroll, dt, NV_MOLA2_SCROLL);
  if (camada != CAMADA_NADA) tempoEntrada += dt;
  else if (entrada <= 0 && !forma.tipo) { camadaVisual = CAMADA_NADA; conviteSobrePlayer = 0; if (!lobbyAberto) cinema = 0; }

  for (int c = 1; c < CAMADA_N; c++) for (int i = 0; i < FOCO_ANIM_N; i++) {
    // Ao fechar, o foco sai com o corpo da Folha, inclusive no fade reduzido.
    if (!camada && c == (int)forma.tipo) continue;
    int fAlvo = camada == CAMADA_CODIGO ? codPos :
                camada == CAMADA_AJUSTES ? focoAjustes : foco;
    int alvo = (int)camada == c && (fAlvo + FOCO_ANIM_OFF) == i;
    focoAnim[c][i] = red ? (float)alvo : anim_mola(focoAnim[c][i], alvo, dt, NV_MOLA_FOCO);
  }
  for (int i = 0; i < 5; i++) {
    const JsMotor *m = juntos_motor();
    const JsMembro *p = m && i < m->sala.n ? &m->sala.m[i] : NULL;
    const char *id = p ? p->id : "";
    if (strcmp(lugarId[i], id)) {
      snprintf(lugarId[i], sizeof lugarId[i], "%s", id);
      lugarAnim[i] = prontoAnim[i] = 0;
    }
    int presente = m && i <= m->sala.n;
    lugarAnim[i] = red ? (float)presente : anim_rampa(lugarAnim[i], presente, dt, LUGAR_MS);
    int pronto = p && p->on && (!strcmp(p->st, "pronto") || !strcmp(p->st, "tocando"));
    prontoAnim[i] = red ? (float)pronto : anim_mola(prontoAnim[i], pronto, dt, NV_MOLA_TELA);
    int local = m && i < m->sala.n && !strcmp(m->sala.m[i].id, m->eu) && fonteLocal(m);
    fonteExp[i] = red ? (float)(camada == CAMADA_FONTES && foco == i + 1 && local)
                      : anim_mola(fonteExp[i], camada == CAMADA_FONTES && foco == i + 1 && local, dt, NV_MOLA_TELA);
    anelAnim[i] = red ? (p && !pronto ? p->pct / 100.0f : (float)pronto)
                      : anim_mola(anelAnim[i], p && !pronto ? p->pct / 100.0f : pronto, dt, NV_MOLA_TELA);
  }
  prontinhaAnim = red ? 1.0f : anim_mola(prontinhaAnim, 1, dt, NV_MOLA_TELA);
  stream_folha_sala_h = salaFolhaH; stream_folha_sala_desenhar = salaFolhaDesenhar;

  convAnim = red ? (float)(camada == CAMADA_SALA && mostrarQr)
                 : anim_rampa(convAnim, camada == CAMADA_SALA && mostrarQr, dt, FOLHA_ENTRADA_MS);
  ajustesAnim = red ? (float)(camada == CAMADA_AJUSTES)
                    : anim_rampa(ajustesAnim, camada == CAMADA_AJUSTES, dt, FOLHA_ENTRADA_MS);
  sairEntrarAnim = red ? (float)(camada == CAMADA_SAIR_ENTRAR)
                       : anim_rampa(sairEntrarAnim, camada == CAMADA_SAIR_ENTRAR, dt, PERGUNTA_MS);
  arteFundoAnim = red ? (float)arteFundoSolido
                      : anim_rampa(arteFundoAnim, arteFundoSolido, dt, ARTE_FUNDO_MS);

  int avisoDesejado = t28bAtivo() ? 2 : t28aAtivo() ? 1 : t38NenhumaFonte ? 3 : 0;
  if (avisoDesejado) ilhaAvisoTipo = avisoDesejado;
  ilhaAvisoAnim = red ? (float)(avisoDesejado != 0) : anim_rampa(ilhaAvisoAnim, avisoDesejado != 0, dt, ILHA_AVISO_MS);
  if (!avisoDesejado && ilhaAvisoAnim <= 0.001f) ilhaAvisoTipo = 0;

  if (t39Ativo) {
#ifdef NV_SHOT_HOOKS
    if (shotT39Ativo) t39Anim = shotT39Prog > 0.0f ? shotT39Prog : 1.0f;
    else
#endif
    {
      if ((Uint32)(agora - t39Desde) >= T39_DURACAO_MS) t39Ativo = 0;
      t39Anim = red ? (float)t39Ativo : anim_rampa(t39Anim, t39Ativo, dt, ILHA_AVISO_MS);
    }
  } else {
    t39Anim = red ? 0.0f : anim_rampa(t39Anim, 0, dt, ILHA_AVISO_MS);
  }

  {
    int modoC = convModoAtual();
    float bodyH = convBodyH(modoC);
    float sheetH = fminf(1001.0f, bodyH);
    float top = convAmigosTopOffset(modoC);
    float listH = fmaxf(1.0f, sheetH - top - 20.0f);
    float maxScroll = fmaxf(0.0f, nAmigos * 68.0f - listH);
    float alvoConv = convScroll;
    if (camada == CAMADA_SALA && mostrarQr && !convItemValido(focoConv, modoC)) focoConv = convPrimeiroFoco(modoC, sala);
    if (camada == CAMADA_SALA && mostrarQr && focoConv >= 0 && focoConv < nAmigos && maxScroll > 0.5f) {
      float itemTop = focoConv * 68.0f;
      float itemBot = itemTop + 64.0f;
      if (itemTop < alvoConv) alvoConv = itemTop;
      else if (itemBot > alvoConv + listH) alvoConv = itemBot - listH;
    }
    if (alvoConv < 0.0f) alvoConv = 0.0f;
    if (alvoConv > maxScroll) alvoConv = maxScroll;
    if (camada != CAMADA_SALA || !mostrarQr) alvoConv = 0.0f;
    convScroll = red ? alvoConv : anim_mola(convScroll, alvoConv, dt, NV_MOLA_FOCO);
  }
  for (int i = 0; i < FOLHA_AMIGOS; i++)
    convFoco[i] = red ? (float)(mostrarQr && focoConv == i) : anim_mola(convFoco[i], mostrarQr && focoConv == i, dt, NV_MOLA_FOCO);
  if (ultimaContagem != contagemRestante()) { ultimaContagem = contagemRestante(); contagemAnim = 0; }
  contagemAnim = red ? 1.0f : anim_mola(contagemAnim, 1, dt, NV_MOLA_FOCO);
  pedirCorpo();
  atualizarForma();
  atualizarIlhaSala(dt);
  if (desenhaIlhaSala) plrilha_suprimir_quadro();

  ilhaTexto[0] = 0;

  if (!juntos_no_player() && juntos_ativo() && sala) {
    IlhaCartao c = {0};
    snprintf(c.chave, sizeof c.chave, "juntos:active:%s", juntos_id());
    snprintf(c.titulo, sizeof c.titulo, "%s", i18n("Assistir Juntos em andamento"));
    const JsMembro *host = NULL;
    for (int i = 0; i < sala->sala.n; i++) if (sala->sala.m[i].anf) host = &sala->sala.m[i];
    snprintf(c.pessoa, sizeof c.pessoa, "%s · %s", host ? host->nome : "", juntos_titulo());
    snprintf(c.poster, sizeof c.poster, "%s", sala->sala.poster);
    c.progresso = -1;
    ilha_cartao(ILHA_JUNTOS, &c);
  } else ilha_cartao(ILHA_JUNTOS, NULL);
}

// --- desenho ---------------------------------------------------------------------------------------
static void textoTok(TxtEstilo es, const char *s, float x, float y, uint32_t tok, float a, float maxW) {
  float cr, cg, cb, ca;
  unpackTok(tok, &cr, &cg, &cb, &ca);
  int ir = (int)(cr * 255.0f + 0.5f), ig = (int)(cg * 255.0f + 0.5f), ib = (int)(cb * 255.0f + 0.5f);
  TxtLinha l = maxW > 0 ? txt_linha_corta(es, s, ir, ig, ib, 255, maxW) : txt_linha(es, s, ir, ig, ib, 255);
  txt_desenhar_alpha(l, x, y, a * ca);
}
static void texto(TxtEstilo es, const char *s, float x, float y, int c, float a, float maxW) {
  TxtLinha l = maxW > 0 ? txt_linha_corta(es, s, c, c, c, 255, maxW) : txt_linha(es, s, c, c, c, 255);
  txt_desenhar_alpha(l, x, y, a);
}
static float largura(TxtEstilo es, const char *s) { return (float)txt_linha(es, s, 255, 255, 255, 255).w; }

static GfxRect telaReal(void) { return (GfxRect){ -origemX, -origemY, NV_VTELA_W, NV_VTELA_H }; }

static void pontSemAcao(int a, int b) { (void)a; (void)b; }
static void pontAlvo(GfxRect r, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  ponteiro_alvo(r.x + origemX, r.y + origemY, r.w, r.h, focar, ativar, a, b);
}
static void pontAlvoFaixa(GfxRect r, float y0, float y1, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  ponteiro_alvo_faixa(r.x + origemX, r.y + origemY, r.w, r.h, y0 + origemY, y1 + origemY, focar, ativar, a, b);
}
static void pontFocarGenerico(int a, int b) { (void)b; foco = a; }
static void pontFocarFolha(int a, int b) { (void)b; if (camada == CAMADA_FOLHA && a >= 0 && a < folhaLinhas()) foco = a; }
static void pontAtivarFolha(int a, int b) {
  (void)b;
  if (camada != CAMADA_FOLHA || a < 0 || a >= folhaLinhas()) return;
  foco = a;
  if (a < nAmigos) marcado[a] = !marcado[a];
  else if (a == nAmigos) soEu = !soEu;
  else if (a == nAmigos + 1) abrirSala();
  else { codigoDeFolha = 1; camada = CAMADA_CODIGO; codPos = 0; }
}
static void pontFecharFolha(int a, int b) { (void)a; (void)b; if (camada == CAMADA_FOLHA) camada = CAMADA_NADA; }
static void pontVoltarCodigo(int a, int b) {
  (void)a; (void)b;
  if (camada != CAMADA_CODIGO) return;
  if (lobbyAberto) juntosui_sala_abriu();
  else if (codigoDeFolha) camada = CAMADA_FOLHA;
  else camada = CAMADA_NADA;
}
static void pontFocarCodigo(int a, int b) {
  (void)b;
  if (camada == CAMADA_CODIGO && a >= 0 && a <= (lobbyAberto ? 6 : 7)) codPos = a;
}
static void pontAtivarCodigo(int a, int b) {
  (void)b;
  if (camada != CAMADA_CODIGO || a < 0 || a >= 6) return;
  if (codPos == a) {
    const char *p = strchr(COD_ALFA, cod[codPos]);
    int i = p ? (int)(p - COD_ALFA) : 0;
    cod[codPos] = COD_ALFA[(i + 1) % 32];
  } else codPos = a;
}
static void pontEntrarCodigo(int a, int b) {
  (void)a; (void)b;
  if (camada != CAMADA_CODIGO) return;
  juntos_entrar_codigo(cod);
  camada = CAMADA_NADA;
}
static void pontEscolherGrupo(int a, int b) {
  (void)a; (void)b;
  if (camada != CAMADA_CODIGO || lobbyAberto) return;
  pediuGrupo = 1;
  camada = CAMADA_NADA;
}
static void pontVoltarSair(int a, int b) {
  (void)a; (void)b;
  if (camada == CAMADA_SAIR) { camada = lobbyAberto ? CAMADA_SALA : CAMADA_NADA; foco = focoSala; }
  else if (camada == CAMADA_SAIR_ENTRAR) { camada = CAMADA_AJUSTES; focoAjustes = 4; foco = 4; }
}
static void pontAtivarPergunta(int a, int b) {
  const JsMotor *m = juntos_motor();
  (void)b;
  if (camada == CAMADA_PAUSA) {
    if (a == 1 && !SDL_TICKS_PASSED(tempoInput(), pausaAte) && juntos_sou_anfitriao() && m && jsm_membro(m, pausaId))
      juntos_ao_alternar(1);
    pausaId[0] = 0;
    camada = CAMADA_NADA;
  } else if (camada == CAMADA_SAIR) {
    int eraLobby = lobbyAberto && m && m->sala.rel.estado == JSE_LOBBY && juntos_sou_anfitriao();
    foco = a;
    camada = lobbyAberto ? CAMADA_SALA : CAMADA_NADA;
    if (a == (lobbyAberto ? 0 : 1)) {
      if (juntos_sou_anfitriao() && m && m->sala.n <= 1) juntos_encerrar();
      juntos_sair();
      pediuFecharPlayer = 1;
      if (eraLobby) juntosui_sala_descartada();
    } else foco = focoSala;
  } else if (camada == CAMADA_SAIR_ENTRAR) {
    foco = a;
    if (a == 0) {
      camada = CAMADA_AJUSTES; focoAjustes = 4; foco = 4;
    } else {
      confirmarSairEntrar(m);
    }
  } else if (camada == CAMADA_PEDIDO) {
    foco = a;
    if (m) jsm_aceitar((JsMotor *)m, pedidoId, a == 0);
    camada = CAMADA_NADA;
  }
}
static void pontAtivarReacao(int i, int b) {
  (void)b;
  if (camada != CAMADA_REACOES) return;
  enviarReacao(i);
  camada = CAMADA_NADA;
}
static void pontFecharReacoes(int a, int b) { (void)a; (void)b; if (camada == CAMADA_REACOES) camada = CAMADA_NADA; }
static void pontTrocarFonte(int a, int b) {
  const JsMotor *m = juntos_motor();
  (void)b;
  if (camada != CAMADA_FONTES || !m || a <= 0 || a > m->sala.n) return;
  foco = a;
  if (!strcmp(m->sala.m[a - 1].id, m->eu) && stream_lista_do_alvo(m->sala.ep) && stream_item(stream_atual())) {
    pediuFontes = 1; camada = CAMADA_NADA;
  }
}
static void pontAtivarFontes(int a, int b) {
  if (camada != CAMADA_FONTES) return;
  if (a == 0) { camada = CAMADA_SALA; foco = focoSala; return; }
  if (foco != a) { foco = a; return; }
  pontTrocarFonte(a, b);
}
static void pontFocarConvite(int a, int b) {
  (void)b;
  if (camada == CAMADA_SALA && mostrarQr && convItemValido(a, convModoAtual())) focoConv = a;
}
static void pontAtivarConvite(int a, int b) {
  const JsMotor *m = juntos_motor();
  int modo = convModoAtual();
  (void)b;
  if (camada != CAMADA_SALA || !mostrarQr || !convItemValido(a, modo)) return;
  focoConv = a;
  if (a == -2) { juntos_pedir_celular(); forcarQr = 1; }
  else if (a == -1) {
    if (modo == 2) {
      forcarQr = 1;
      juntos_pedir_celular();
      focoConv = convPrimeiroFoco(convModoAtual(), m);
    } else {
      enviarParaCelular();
    }
  } else convidarAmigo(a);
}
static void pontFecharConvite(int a, int b) {
  (void)a; (void)b;
  if (camada == CAMADA_SALA && mostrarQr) {
    mostrarQr = qrPendente = 0;
    if (conviteSobrePlayer) camada = CAMADA_NADA;
  }
}
static void pontFocarAjustes(int a, int b) { (void)b; if (camada == CAMADA_AJUSTES && a >= 0 && a <= (ajustes_vidro() ? 4 : 5)) focoAjustes = foco = a; }
static void pontAtivarAjustes(int a, int b) {
  const JsMotor *m = juntos_motor();
  (void)b;
  if (camada != CAMADA_AJUSTES || a < 0 || a > (ajustes_vidro() ? 4 : 5)) return;
  focoAjustes = foco = a;
  if (a == 0 && m && m->temSala) { escolhendoFilme = 1; pediuEscolherFilme = 1; camada = CAMADA_NADA; }
  else if (a == 1) { pediuFontes = 1; camada = CAMADA_SALA; }
  else if (a == 2 && m) juntos_definir_espera(proxEspera(m));
  else if (a == 3 && m) juntos_controle_anfitriao(!m->sala.controleAnf);
  else if (a == 4) { camada = CAMADA_SAIR_ENTRAR; foco = 0; }
  else if (a == 5 && !ajustes_vidro()) arteFundoSolido = !arteFundoSolido;
}
static void pontFecharAjustes(int a, int b) { (void)a; (void)b; if (camada == CAMADA_AJUSTES) { camada = CAMADA_SALA; foco = focoSala; } }
static void pontFocarCinema(int a, int b) { (void)b; if (camada == CAMADA_SALA && cinema) foco = a; }
static void pontAtivarCinema(int a, int b) {
  const JsMotor *m = juntos_motor();
  (void)b;
  if (camada != CAMADA_SALA || !cinema) return;
  foco = a;
  if (a == 1) {
    if (juntos_pode_controlar()) juntos_ao_alternar(m && m->sala.rel.estado == JSE_TOCANDO);
    else { juntos_pedir_pausa(); player_toast_ex(i18n("Pedido de pausa enviado"), 2500, "aj_pause", 0); }
  } else sairCinema();
}
static void pontFocarSala(int idx, int botao) {
  (void)botao;
  if (camada != CAMADA_SALA || mostrarQr || cinema) return;
  if (idx >= 0 && botaoLobbyDesabilitado(botao)) return;
  foco = idx;
  if (idx >= 0) focoAcao = idx;
}
static void pontAtivarSala(int idx, int botao) {
  int tmp[BT_N], n;
  if (camada != CAMADA_SALA || mostrarQr || cinema) return;
  if (idx < 0) {
    const JsMotor *m = juntos_motor();
    foco = idx;
    if (m && -idx - 1 >= m->sala.n) abrirConvite(0);
    return;
  }
  n = botoesSala(tmp);
  if (idx < n && tmp[idx] == botao && !botaoLobbyDesabilitado(botao)) {
    foco = idx; focoAcao = idx;
    apertarSala(botao);
  }
}
static void pontFocarPainel(int a, int b) {
  (void)b;
  if (camada != CAMADA_PAINEL) return;
  if (a == P_PASSAR || a == P_REMOVER) {
    // Os botões podem estar sob outro membro antes do primeiro movimento do ponteiro.
    snprintf(painelId, sizeof painelId, "%s", alvoDesenhado);
  }
  focarPainel(a);
}
static void pontAtivarPainel(int a, int b) {
  if (camada != CAMADA_PAINEL) return;
  pontFocarPainel(a, b);
  apertarPainel(a);
}
static void pontFecharPainel(int a, int b) {
  (void)a; (void)b;
  if (camada == CAMADA_PAINEL) fecharPainel();
}

static const char *estadoTexto(const JsMembro *p) {
  if (!p->on) return i18n("ausente");
  if (p->alc && (!strcmp(p->st, "tocando") || !strcmp(p->st, "carregando"))) return i18n("alcançando");
  if (!strcmp(p->st, "entrando")) return i18n("entrando");
  if (!strcmp(p->st, "procurando")) return i18n("procurando fonte");
  if (!strcmp(p->st, "carregando")) return i18n("carregando");
  if (!strcmp(p->st, "pronto")) return i18n("pronto");
  if (!strcmp(p->st, "tocando")) return i18n("assistindo");
  if (!strcmp(p->st, "pausado")) return i18n("pausado");
  if (!strcmp(p->st, "semfonte")) return i18n("sem fonte");
  if (!strcmp(p->st, "erro")) return i18n("erro");
  return i18n("fora");
}
static const char *fonteTexto(const char *f) {
  if (!strcmp(f, "mesma")) return i18n("mesma fonte");
  if (!strcmp(f, "parecida")) return i18n("fonte parecida");
  if (!strcmp(f, "diferente")) return i18n("versão diferente");
  if (!strcmp(f, "nenhuma")) return i18n("sem fonte");
  return "";
}

// --- QR N04: usa $qr-paper e $qr-ink (a 0.24 quando vencido) --------------------------------
static GLuint qrTextura(const char *u, int vencido) {
  Qr q; int lado, x, y; unsigned char *px;
  unsigned char bg[3], ink[3];
  float pr, pg, pb, pa, ir, ig, ib, ia;
  if (!u || !u[0]) return 0;
  if (texQr && texQrModo == vencido && !strcmp(texQrDe, u)) return texQr;
  if (!qr_gerar(&q, u)) return 0;
  unpackTok(NV_C_QR_PAPER, &pr, &pg, &pb, &pa);
  unpackTok(NV_C_QR_INK, &ir, &ig, &ib, &ia);
  bg[0] = (unsigned char)(pr * 255.0f + 0.5f);
  bg[1] = (unsigned char)(pg * 255.0f + 0.5f);
  bg[2] = (unsigned char)(pb * 255.0f + 0.5f);
  float inkA = vencido ? 0.24f : 1.0f;
  ink[0] = (unsigned char)((pr * (1.0f - inkA) + ir * inkA) * 255.0f + 0.5f);
  ink[1] = (unsigned char)((pg * (1.0f - inkA) + ig * inkA) * 255.0f + 0.5f);
  ink[2] = (unsigned char)((pb * (1.0f - inkA) + ib * inkA) * 255.0f + 0.5f);
  lado = q.lado;
  px = (unsigned char *)malloc((size_t)lado * lado * 3);
  if (!px) return 0;
  for (size_t k = 0; k < (size_t)lado * lado * 3; k += 3) {
    px[k] = bg[0]; px[k + 1] = bg[1]; px[k + 2] = bg[2];
  }
  for (y = 0; y < q.lado; y++)
    for (x = 0; x < q.lado; x++)
      if (qr_modulo(&q, x, y)) {
        size_t k = ((size_t)y * lado + x) * 3;
        px[k] = ink[0]; px[k + 1] = ink[1]; px[k + 2] = ink[2];
      }
  if (!texQr) glGenTextures(1, &texQr);
  glBindTexture(GL_TEXTURE_2D, texQr);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, lado, lado, 0, GL_RGB, GL_UNSIGNED_BYTE, px);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  free(px);
  snprintf(texQrDe, sizeof texQrDe, "%s", u);
  texQrModo = vencido;
  return texQr;
}

// --- TEvQG: Relogio e avatar (largura 129 px = 64 + 14 + 1 + 14 + 36, h=40) -------------------
static void obterHoraTexto(char *out, size_t n) {
#ifdef NV_SHOT_HOOKS
  if (shotHora[0]) { snprintf(out, n, "%s", shotHora); return; }
#endif
  time_t agoraT = time(NULL);
  struct tm *tm = localtime(&agoraT);
  if (tm) snprintf(out, n, "%02d:%02d", tm->tm_hour, tm->tm_min);
  else snprintf(out, n, "21:20");
}
static void inicialDeTexto(const char *s, char *out, size_t n) {
  if (!out || !n) return;
  if (!s || !s[0]) { snprintf(out, n, "?"); return; }
  snprintf(out, n, "%.*s", (int)((s[0] & 0xC0) == 0xC0 ? 2 : 1), s);
  if (out[0] >= 'a' && out[0] <= 'z') out[0] -= 32;
}
static void obterInicialPerfil(char *out, size_t n, const char **urlOut, const char **nomeOut) {
  const ContaPerfil *c = perfis_item_ativo();
  const JsMotor *m = juntos_motor();
  const JsMembro *eu = m ? jsm_membro(m, m->eu) : NULL;
  const char *nome = (c && c->nome[0]) ? c->nome : (eu && eu->nome[0] ? eu->nome : NULL);
  if (urlOut) *urlOut = c ? c->avatarUrl : NULL;
  if (nomeOut) *nomeOut = nome ? nome : "";
#ifdef NV_SHOT_HOOKS
  if (shotInicial[0]) { snprintf(out, n, "%s", shotInicial); return; }
#endif
  inicialDeTexto(nome, out, n);
}

void juntosui_desenhar_relogio(float rightEdge, float y, float a) {
  char hora[16], inic[8];
  const char *avUrl = NULL, *avNome = NULL;
  float x = rightEdge - 129.0f;
  obterHoraTexto(hora, sizeof hora);
  obterInicialPerfil(inic, sizeof inic, &avUrl, &avNome);
  TxtLinha th = txt_linha(TXT_PAPEL_BODY, hora, 243, 242, 239, 255);
  txt_desenhar_alpha(th, x + (64.0f - th.w) * 0.5f, y + (40.0f - th.h) * 0.5f, a);
  corTok((GfxRect){ x + 78.0f, y + 10.0f, 1.0f, 20.0f }, 0.0f, NV_C_GLASS_DIVIDER, a);
  GfxRect av = { x + 93.0f, y + 2.0f, 36.0f, 36.0f };
  if (avUrl && avUrl[0] && tex_obter_larg(avUrl, 36.0f)) {
    rec_avatar(av, avUrl, avNome, avNome, a);
  } else {
    corTok(av, 0.5f, NV_C_SOLID_CHIP, a);
    corTok(av, 0.5f, corPerfilToken(avNome, 0), 0.36f * a);
    gfx_anel(av, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.16f * a);
    float ir, ig, ib, ia;
    unpackTok(NV_C_GLASS_FG, &ir, &ig, &ib, &ia);
    TxtLinha ti = txt_linha(TXT_PAPEL_CAPTION, inic, (int)(ir * 255), (int)(ig * 255), (int)(ib * 255), 255);
    txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, a);
  }
}

static void avatarSala(GfxRect r, const char *nome, const char *url, float a) {
  if (url && url[0] && tex_obter_larg(url, r.w)) {
    rec_avatar(r, url, nome, nome, a);
    return;
  }
  char inicial[8];
  inicialDeTexto(nome, inicial, sizeof inicial);
  corTok(r, .5f, NV_C_GLASS_SOLID, a);
  corTok(r, .5f, corPerfilToken(nome, 0), .36f * a);
  gfx_anel(r, .5f, 1, 1, 1, 1, .10f * a);
  TxtLinha t = txt_linha(r.w > 36 ? TXT_PAPEL_BODY : TXT_PAPEL_CAPTION,
                         inicial, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
  txt_desenhar_alpha(t, r.x + (r.w - t.w) / 2, r.y + (r.h - t.h) / 2, a);
}

// M1b/c, M2, M8 e M9 usam o mesmo relógio da forma, inclusive na reversão.
static float progressoForma(Uint32 ms, int fechar, float inicio) {
  if (ajustes_animacoes_reduzidas_usuario()) {
    float t = fminf(1, ms / 120.0f);
    return fechar ? inicio * (1 - t) : t;
  }
  if (!fechar) return ms >= 320 ? 1 : 1 - exp2f(-(float)ms / 32.0f);
  if (inicio <= 0) return 0;
  float t = fminf(1, ms / (180 * inicio));
  return inicio * (1 - t * t * t);
}

static float alfaCorpo(float g) {
  return ajustes_animacoes_reduzidas_usuario() ? g : anim_clamp((g - .6f) / .4f, 0, 1);
}

static int formaInterativa(void) {
  return !forma.fechando && forma.g >= (ajustes_animacoes_reduzidas_usuario() ? .5f : .92f);
}

static int camadaPlayer(Camada c) {
  return c == CAMADA_PAINEL || c == CAMADA_REACOES || c == CAMADA_PAUSA || (c == CAMADA_SAIR && !lobbyAberto);
}

static float larguraRepouso(float g) {
  const JsMotor *m = juntos_motor();
  int n = m ? m->sala.n - (jsm_membro(m, m->eu) != NULL) : 0;
  return 173 + (n > 0 ? (10 + 34 * n) * g : 0);
}

static void atualizarForma(void) {
  if (!noPlayer() || lobbyAberto || (camada && !camadaPlayer(camada))) {
    forma.tipo = CAMADA_NADA;
    return;
  }
  if (camada && (forma.tipo != camada || forma.fechando)) {
    forma.origem = camada == CAMADA_PAINEL && quedaOrigem ? 505 : larguraRepouso(rostosSala);
    forma.tipo = camada;
    forma.desde = agoraUlt;
    forma.inicio = forma.g = 0;
    forma.fechando = 0;
  }
  if (!forma.tipo) return;
  if (!camada && !forma.fechando) {
    forma.inicio = forma.g;
    forma.desde = agoraUlt;
    forma.fechando = 1;
  }
  forma.g = progressoForma(agoraUlt - forma.desde, forma.fechando, forma.inicio);
  if (forma.fechando && forma.g <= 0) forma.tipo = CAMADA_NADA;
}

// Ao reverter durante a abertura, preserve a largura atual e volte ao repouso do player.
static float larguraOrigem(void) {
  if (!forma.fechando || forma.inicio <= 0) return forma.origem;
  if (forma.tipo == CAMADA_PAINEL && t28bAtivo()) return 505;
  return 173 + (forma.origem - 173) * forma.g / forma.inicio;
}

static void textoCentroY(TxtEstilo estilo, const char *txt, float x, float y, float w, uint32_t cor, float a) {
  TxtLinha l = txt_linha_corta(estilo, txt, GFX_TOK_BYTES(cor), 255, w);
  txt_desenhar_alpha(l, x, y - l.h * .5f, a * GFX_TOK_A(cor));
}

static AvisoSala avisoDaSala(const JsMotor *m) {
  AvisoSala v = {0};
  int segundos;
  char linha[384];
  const JsMembro *p = juntosui_esperando(&segundos);
  if (t28bAtivo()) {
    v = novoAviso("queda", i18n("A conexão com a sala caiu"), "aj_wifi-off", NULL);
    v.erro = 1;
    v.largura = 505;
  } else if (t28aAtivo()) {
    v = novoAviso("rede", i18n("Reconectando à sala…"), "aj_refresh-cw", NULL);
    v.girando = 1;
    v.largura = 445;
  } else if (p) {
    snprintf(linha, sizeof linha, i18n("Esperando %s · %d s"), p->nome, segundos);
    v = novoAviso("espera", linha, NULL, p);
    snprintf(linha, sizeof linha, i18n("Esperando %s · %d s"), p->nome, 88);
    v.largura = fmaxf(454, 240 + largura(TXT_PAPEL_BODY, linha));
  } else if (m->sala.controleEm > 0 && sucessor(m) == jsm_membro(m, m->eu)) {
    double falta = m->sala.controleEm - jsr_servidor(&m->rel, (double)nv_ticks64());
    for (int i = 0; i < m->sala.n; i++) {
      p = &m->sala.m[i];
      if (!p->anf || p->on || falta <= 0) continue;
      segundos = (int)ceil(fmin(30, falta / 1000.0));
      snprintf(linha, sizeof linha, i18n("%s saiu · o controle passa para você em %d s"), p->nome, segundos);
      v = novoAviso("controle", linha, NULL, p);
      snprintf(linha, sizeof linha, i18n("%s saiu · o controle passa para você em %d s"), p->nome, 88);
      v.largura = fmaxf(704, 240 + largura(TXT_PAPEL_BODY, linha));
      break;
    }
  } else if (avisoEvento.chave[0] && (Sint32)(avisoEvento.ate - agoraUlt) > 0) v = avisoEvento;
  return v;
}

static int mensagemViva(const MensagemSala *b) {
  return b->quem[0] && (Sint32)(b->ate - agoraUlt) > 0 && (!b->txt[0] || !infantil());
}

static void atualizarIlhaSala(float dt) {
  const JsMotor *m = juntos_motor();
  desenhaIlhaSala = 0;
  if (!m || !noPlayer() || lobbyAberto || central_aberta() || stream_folha_aberta() ||
      juntosui_opcoes_visiveis() || (camada && !camadaPlayer(camada))) return;
  if (reconectava && !t28aAtivo() && !t28bAtivo() && m->conectado) {
    AvisoSala v = novoAviso("voltou", i18n("Reconectado"), "aj_check", NULL);
    v.largura = 371;
    notificar(v, 2500);
  }
  reconectava = t28aAtivo();
  AvisoSala v = avisoDaSala(m);
  int contador = !strcmp(v.chave, "espera") || !strcmp(v.chave, "controle");
  if (strcmp(avisoAtual.chave, v.chave) || strcmp(avisoAtual.nome, v.nome) ||
      (!contador && strcmp(avisoAtual.texto, v.texto))) {
    avisoDesde = agoraUlt;
    avisoOrigem = fmaxf(larguraRepouso(rostosSala), avisoW);
    avisoAnterior = avisoAtual;
    if (v.chave[0]) v.largura = fminf(1300, fmaxf(v.largura, 240 + largura(TXT_PAPEL_BODY, v.texto)));
    avisoAtual = v;
  } else if (contador) snprintf(avisoAtual.texto, sizeof avisoAtual.texto, "%s", v.texto);
  int fecha = !v.chave[0];
  avisoProgresso = progressoForma(agoraUlt - avisoDesde, fecha, 1);
  int red = ajustes_animacoes_reduzidas_usuario();
  float g = red ? !fecha : avisoProgresso;
  avisoW = fecha ? 173 + (avisoOrigem - 173) * g : avisoOrigem + (avisoAtual.largura - avisoOrigem) * g;
  // A cápsula do P0 mede 173 px. Os outros rostos entram com o chat ou na saída do cinema.
  int aviso = !fecha || (avisoAnterior.chave[0] && avisoProgresso > 0);
  int rostos = rostosAte && !SDL_TICKS_PASSED(agoraUlt, rostosAte);
  if (!rostos) rostosAte = 0;
  for (int i = 0; i < BOLHAS; i++) rostos |= mensagemViva(&bolha[i]);
  if (forma.tipo || aviso) rostosSala = 0;
  else {
    rostos = rostos && !okSegurando && !carga && !osdVisivel() && !juntosui_player_ocupado();
    rostosSala = red ? (float)rostos : anim_rampa(rostosSala, rostos, dt, 120);
  }
  desenhaIlhaSala = forma.tipo || aviso || saidaCinema.ativo || okSegurando || carga > 0 || rostosSala > 0;
}

static void arcoSala(GfxRect r, float esp, float inicio, float volta, uint32_t tok, float a) {
  float cr, cg, cb, ca;
  unpackTok(tok, &cr, &cg, &cb, &ca);
  gfx_arco(r, esp, inicio, volta, cr, cg, cb, ca * a);
}

static void aroErro(GfxRect r, float a) {
  // A borda neutra é contínua. O vermelho perde força até a tangente de cada curva.
  gfx_anel(r, .5f, 1, GFX_TOK_RGB(NV_C_GLASS_FG), .085f * a);
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 4; j++) {
      float largura = r.h * (4 - j) / 8;
      float x = i ? r.x + r.w - largura : r.x;
      GfxRecorteAnt clip = gfx_recorte_dentro(x, r.y, largura, r.h);
      gfx_anel(r, .5f, 1, GFX_TOK_RGB(NV_C_V3_ERRO), .06f * a);
      gfx_recorte_voltar(clip);
    }
  }
}

static void capsulaSala(GfxRect r, float raio, int material, float a) {
  gfx_sombra_caixa(r, raio, 0, 6, 18, packRGBA(0, 0, 0, (int)(85 * a)));
  gfx_material_tv(r, raio / r.h, material, a);
  if (material == GFX_MAT_MODAL && ajustes_vidro()) corTok(r, raio / r.h, NV_C_GLASS_BG, .24f * a);
}

static void anelConexao(GfxRect r, Uint32 em, float fim, float a) {
  int red = ajustes_animacoes_reduzidas_usuario();
  float fase = (em % 1100) / 1100.0f;
  if (red) a *= (.8f + .2f * sinf(fase * 6.2831853f)) * (1 - fim);
  gfx_icone(r, "aj_refresh-cw", GFX_TOK_RGB(NV_C_GLASS_FG), .8f * a * (red ? 1 : 1 - fim));
  arcoSala(r, 2, red ? 0 : fase, .25f * (red ? 1 : 1 - anim_suave(fim)), NV_C_GLASS_FG, a);
}

static void conteudoAviso(const AvisoSala *v, GfxRect r, float a, int anterior) {
  if (!v->chave[0] || r.w < 190) return;
  int red = ajustes_animacoes_reduzidas_usuario();
  float tempo = agoraUlt - avisoDesde;
  // O arco termina no seu próprio relógio (M10), depois do crossfade do texto (M9).
  if (anterior && v->girando && tempo < (red ? 120 : 220)) {
    anelConexao((GfxRect){r.x + 22, 51, 24, 24}, avisoDesde, tempo / (red ? 120 : 220), 1);
  }
  if (a <= .001f) return;
  float x = r.x + 22;
  GfxRecorteAnt clip = gfx_recorte_dentro(x, r.y, r.w - 190, r.h);
  GfxRect ic = {x, 51, 24, 24};
  if (v->nome[0]) avatarSala(ic, v->nome, v->av, a);
  else if (v->girando) {
    if (!anterior) anelConexao(ic, agoraUlt, 0, a);
  } else {
    float entradaIcone = avisoAnterior.girando && !anterior && !ajustes_animacoes_reduzidas_usuario()
      ? anim_suave(((agoraUlt - avisoDesde) - 110.0f) / 110.0f) : 1;
    gfx_icone(ic, v->icone, GFX_TOK_RGB(NV_C_GLASS_FG), a * entradaIcone);
  }
  textoCentroY(TXT_PAPEL_BODY, v->texto, x + 38, 63, v->largura - 232, NV_C_GLASS_FG, a);
  gfx_recorte_voltar(clip);
  if (v->erro) aroErro(r, a);
}

static void desenharAvisoSala(void) {
  GfxRect r = {1872 - avisoW, 31, avisoW, 64};
  capsulaSala(r, 32, GFX_MAT_ILHA, 1);
  float a = alfaCorpo(avisoProgresso);
  int fecha = !avisoAtual.chave[0];
  conteudoAviso(&avisoAnterior, r, fecha ? a : 1 - a, 1);
  conteudoAviso(&avisoAtual, r, a, 0);
  corTok((GfxRect){1706, 53, 1, 20}, 0, NV_C_GLASS_DIVIDER, fecha || !avisoAnterior.chave[0] ? a : 1);
  juntosui_desenhar_relogio(1850, 43, 1);
}

// --- H4Dp31: Botao de acao do lobby e folhas (F4F5F7 foco, transparente repouso) -------------
static float medirBotaoLobby(const char *rot, const char *ic) {
  TxtLinha l = txt_linha(TXT_PAPEL_LABEL, rot, 255, 255, 255, 255);
  return 64.0f + (ic ? 20.0f + 10.0f : 0.0f) + l.w;
}
static void desenharBotaoLobby(GfxRect r, const char *rot, const char *ic, float f, int desabilitado, float a) {
  float alpha = desabilitado ? a * 0.38f : a;
  if (alpha <= 0.005f) return;
  float cr, cg, cb, ca;
  if (!desabilitado && f > 0.01f) {
    gfx_sombra_caixa(r, r.h * 0.5f, 0.0f, 4.0f, 16.0f, packRGBA(0, 0, 0, (int)(110 * f * alpha)));
    corTok(r, 0.5f, NV_C_AC_GRAFITE, f * alpha);
  }
  if (!desabilitado && f >= 0.5f) unpackTok(NV_C_GLASS_BG, &cr, &cg, &cb, &ca);
  else unpackTok(NV_C_GLASS_FG, &cr, &cg, &cb, &ca);
  int ir = (int)(cr * 255.0f + 0.5f), ig = (int)(cg * 255.0f + 0.5f), ib = (int)(cb * 255.0f + 0.5f);
  TxtLinha l = txt_linha(!desabilitado && f >= 0.5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, rot, ir, ig, ib, 255);
  float cw = l.w + (ic ? 30.0f : 0.0f);
  float cx = r.x + (r.w - cw) * 0.5f;
  if (ic) {
    gfx_icone((GfxRect){ cx, r.y + (r.h - 20.0f) * 0.5f, 20.0f, 20.0f }, ic, cr, cg, cb, alpha);
    cx += 30.0f;
  }
  txt_desenhar_alpha(l, cx, r.y + (r.h - l.h) * 0.5f, alpha);
}

// --- Linha de folha hyzYp ($glass-fg-38 + anel branco 2px em foco) ---------------------------
static void desenharLinhaFolha(GfxRect r, float f, int vidro, float a) {
  (void)vidro;
  if (f <= 0.01f) return;
  corTok(r, NV_R_CARD / r.h, NV_C_GLASS_FG_38, f * a);
  float tr, tg, tb, ta;
  unpackTok(NV_C_TEXT_PRIMARY, &tr, &tg, &tb, &ta);
  gfx_anel(r, NV_R_CARD / r.h, 2.0f, tr, tg, tb, f * a);
}

// --- dSCSV: Interruptor 64x36 ------------------------------------------------------------------
static void desenharSwitch(float x, float y, int ligado, int vidro, int desab, float a) {
  float op = desab ? a * 0.40f : a;
  GfxRect r = { x, y, 64.0f, 36.0f };
  if (ligado) {
    corTok(r, 0.5f, vidro ? NV_C_GLASS_SEG_ON : NV_C_SOLID_SEG_ON, op);
    float fr, fg, fb, fa;
    unpackTok(desab ? NV_C_GLASS_FG : NV_C_GLASS_FG_45, &fr, &fg, &fb, &fa);
    gfx_anel(r, 0.5f, 2.0f, fr, fg, fb, fa * op);
  } else {
    corTok(r, 0.5f, vidro ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, op);
    float fr, fg, fb, fa;
    unpackTok(NV_C_GLASS_DIVIDER, &fr, &fg, &fb, &fa);
    gfx_anel(r, 0.5f, 1.5f, fr, fg, fb, fa * op);
  }
  GfxRect knob = { ligado ? (x + 32.0f) : (x + 4.0f), y + 4.0f, 28.0f, 28.0f };
  corTok(knob, 0.5f, ligado ? NV_C_GLASS_FG : NV_C_GLASS_FG_45, op);
}

// --- Folha container Puad4/rngsC (x=1232, y=31, w=640, padding [12, 22, 32, 32]) --------------
static void desenharCascaFolha(GfxRect r, const char *titulo, float veuAlpha, float a) {
  int vid = ajustes_vidro();
  if (veuAlpha > 0.001f) {
    corTok(telaReal(), 0.0f, vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, veuAlpha * a);
  }
  gfx_sombra_caixa(r, NV_R_ISLAND, 0.0f, 6.0f, 18.0f, packRGBA(0, 0, 0, (int)((vid ? 150 : 190) * a)));
  if (vid) {
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    gfx_vidro_folha(r, NV_R_ISLAND / r.h, a);
    corTok(r, NV_R_ISLAND / r.h, NV_C_GLASS_ISLAND, a);
    gfx_luz_canto(r, NV_R_ISLAND / r.h, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.07f * a);
    gfx_vidro_sem_aro = rim;
  } else {
    corTok(r, NV_R_ISLAND / r.h, NV_C_GLASS_SOLID, a);
    gfx_luz_canto(r, NV_R_ISLAND / r.h, 0.0f, 0.0f, 0.65f, 1.0f, 1.0f, 1.0f, 0.04f * a);
    gfx_anel(r, NV_R_ISLAND / r.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.08f * a);
  }
  textoTok(TXT_PAPEL_TITLE, titulo, r.x + 32.0f, r.y + 12.0f + 3.0f, NV_C_GLASS_FG, a, r.w - 32.0f - 22.0f - 129.0f - 24.0f);
  juntosui_desenhar_relogio(r.x + r.w - 22.0f, r.y + 12.0f, a);
}

// --- Ilha de aviso (M9 no lobby, M15 T39 no Detalhe) -------------------------------------------
static void desenharIlhaAviso(const char *icone, const char *lbl, int rimTipo,
                              float prog, float xIni, float yIni, float wIni, float hIni, float a) {
  if (prog <= 0.005f || a <= 0.005f) return;
  float e = ajustes_animacoes_reduzidas_usuario() ? 1.0f : anim_suave(prog);
  int vid = ajustes_vidro();
  TxtLinha tl = txt_linha(TXT_PAPEL_BODY, lbl, 243, 242, 239, 255);
  float wAlvo = 22.0f + 24.0f + 12.0f + tl.w + 16.0f + 1.0f + 16.0f + 129.0f + 22.0f;
  float xAlvo = 1872.0f - wAlvo;
  float yAlvo = 31.0f, hAlvo = 64.0f;
  float x = xIni + (xAlvo - xIni) * e;
  float y = yIni + (yAlvo - yIni) * e;
  float w = wIni + (wAlvo - wIni) * e;
  float h = hIni + (hAlvo - hIni) * e;
  GfxRect r = { x, y, w, h };

  gfx_sombra_caixa(r, h * 0.5f, 0.0f, 6.0f, 18.0f, packRGBA(0, 0, 0, (int)((vid ? 150 : 190) * a)));
  if (vid) {
    int rim = gfx_vidro_sem_aro;
    gfx_vidro_sem_aro = 1;
    gfx_vidro_folha(r, 0.5f, a);
    corTok(r, 0.5f, NV_C_GLASS_ISLAND, a);
    gfx_vidro_sem_aro = rim;
  } else {
    corTok(r, 0.5f, NV_C_ISLAND_SOLID_FILL, a);
  }
  {
    float rr, rg, rb, ra;
    (void)rimTipo;
    unpackTok(vid ? NV_C_STROKE_SOFT : NV_C_ISLAND_SOLID_STROKE, &rr, &rg, &rb, &ra);
    gfx_anel(r, 0.5f, 1.0f, rr, rg, rb, ra * a);
  }
  float revela = anim_clamp((e - 0.35f) / 0.65f, 0.0f, 1.0f);
  if (revela > 0.02f) {
    float fgR, fgG, fgB, fgA;
    unpackTok(NV_C_GLASS_FG, &fgR, &fgG, &fgB, &fgA);
    GfxRecorteAnt clip = gfx_recorte_dentro(r.x + 8.0f, r.y, r.w - 16.0f, r.h);
    gfx_icone((GfxRect){ r.x + 22.0f, r.y + (r.h - 24.0f) * 0.5f, 24.0f, 24.0f }, icone, fgR, fgG, fgB, revela * a);
    txt_desenhar_alpha(tl, r.x + 58.0f, r.y + (r.h - tl.h) * 0.5f, revela * a);
    corTok((GfxRect){ r.x + 58.0f + tl.w + 16.0f, r.y + (r.h - 20.0f) * 0.5f, 1.0f, 20.0f }, 0.0f, NV_C_GLASS_DIVIDER, revela * a);
    gfx_recorte_voltar(clip);
  }
  juntosui_desenhar_relogio(r.x + r.w - 22.0f, r.y + (r.h - 40.0f) * 0.5f, a);
}

// --- folha inicial (caso aberta direto antes da sala) -----------------------------------------
static void desenharFolha(void) {
  float h = corpoAltura(fminf(948, 48 + 40 + 72 + 48 + folhaLinhas() * 76.0f + 12 + 40));
  GfxRect r = { 560, (1080 - h) / 2, 800, h };
  float y = r.y + 48, clipY0, clipY1;
  int i;
  if (camada == CAMADA_FOLHA) {
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontFecharFolha, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  texto(TXT_CAPTION, i18n("Assistir Juntos"), r.x + 48, y, 200, 1, 0);
  y += 40;
  texto(TXT_ILHA_TITULO, folhaTitulo, r.x + 48, y, 245, 1, r.w - 96);
  y += 72;
  texto(TXT_ILHA_CORPO, nAmigos ? i18n("Quem vai assistir com você") : i18n("Nenhum amigo ainda. Quem tiver o código entra pedindo."),
        r.x + 48, y, 190, 1, r.w - 96);
  y += 48;
  clipY0 = y; clipY1 = r.y + r.h - 32;
  GfxRecorteAnt fora = gfx_recorte_dentro(r.x, y, r.w, r.y + r.h - 32 - y);
  y -= folhaScroll;
  for (i = 0; i < folhaLinhas(); i++) {
    GfxRect l = { r.x + 32, y, r.w - 64, 64 };
    float f = focoDe(i);
    if (camada == CAMADA_FOLHA)
      pontAlvoFaixa(l, clipY0, clipY1, pontFocarFolha, pontAtivarFolha, i, 0);
    if (i < nAmigos) {
      plrui_linha_foco(l, T21_R_ROW, f);
      rec_avatar((GfxRect){ l.x + 16, l.y + 10, 44, 44 }, amigoAv[i], amigoNome[i], amigoId[i], 1);
      texto(TXT_ILHA_NOME, amigoNome[i], l.x + 76, l.y + 16, 245, 1, l.w - 160);
      gfx_icone((GfxRect){ l.x + l.w - 56, l.y + 16, 32, 32 }, marcado[i] ? "aj_circle-check" : "aj_circle-dot",
                1.0f, 1.0f, 1.0f, marcado[i] ? 1.0f : 0.35f);
    } else if (i == nAmigos) {
      int c = botao_superficie(l, f, 1);
      gfx_icone((GfxRect){ l.x + 18, l.y + 16, 32, 32 }, "aj_users", c / 255.0f, c / 255.0f, c / 255.0f, 1);
      texto(TXT_ILHA_NOME, soEu ? i18n("Só eu controlo") : i18n("Todos controlam"), l.x + 76, l.y + 16, c, 1, l.w - 100);
    } else {
      botao_pilula(l, i == nAmigos + 1 ? i18n("Abrir sala") : i18n("Entrar com código"),
                   i == nAmigos + 1 ? "aj_play" : "aj_key-round", f, i == nAmigos + 1, 1, 1);
    }
    y += 76;
    if (i == nAmigos) y += 12;
  }
  gfx_recorte_voltar(fora);
}

static void desenharCodigo(void) {
  float ch = lobbyAberto ? 470.0f : 512.0f;
  float cy = lobbyAberto ? 290.0f : 269.0f;
  GfxRect r = { 610, cy, 700, ch };
  int i;
  if (camada == CAMADA_CODIGO) {
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontVoltarCodigo, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  texto(TXT_CAPTION, i18n("Código da sala"), r.x + 48, r.y + 48, 200, 1, 0);
  txt_bloco_corta(TXT_ILHA_CORPO, i18n("Peça o código a quem abriu a sala. CIMA e BAIXO trocam a letra."),
                  190, 190, 190, r.x + 48, r.y + 92, r.w - 96, 34, 1, 2);
  for (i = 0; i < 6; i++) {
    GfxRect c = { r.x + 64 + i * 98.0f + (i >= 3 ? 20 : 0), r.y + 190, 80, 110 };
    char s[2] = { cod[i], 0 };
    float f = focoDe(i);
    if (camada == CAMADA_CODIGO) pontAlvo(c, pontFocarCodigo, pontAtivarCodigo, i, 0);
    int tinta = botao_superficie(c, f, 1);
    TxtLinha l = txt_linha(TXT_ILHA_TITULO, s, tinta, tinta, tinta, 255);
    txt_desenhar_alpha(l, c.x + (c.w - l.w) / 2, c.y + (c.h - l.h) / 2, 1);
  }
  GfxRect btn = { r.x + 48, r.y + 360, r.w - 96, BOTAO_H_SECUNDARIO };
  if (camada == CAMADA_CODIGO) pontAlvo(btn, pontFocarCodigo, pontEntrarCodigo, 6, 0);
  botao_pilula(btn, i18n("Entrar na sala"), "aj_users", focoDe(6), 1, 0, 1);
  if (!lobbyAberto) {
    GfxRect btnGrp = { r.x + 48, r.y + 430, r.w - 96, BOTAO_H_SECUNDARIO };
    if (camada == CAMADA_CODIGO) pontAlvo(btnGrp, pontFocarCodigo, pontEscolherGrupo, 7, 0);
    botao_pilula(btnGrp, i18n("Escolher em grupo"), "aj_users", focoDe(7), 0, 0, 1);
  }
}

// --- Fundo do lobby (Vidro x Solido + M13 push-in + M14 crossfade + scrims) -------------------
static const CatItem *itemSala(void) {
  static char poster[NV_ARTE_URL_MAX];
  static int idx = -1;
  const JsMotor *m = juntos_motor();
  int i, n;
  if (!m || !m->sala.poster[0]) return NULL;
  if (strcmp(poster, m->sala.poster)) {
    snprintf(poster, sizeof poster, "%s", m->sala.poster);
    idx = -1;
    for (i = 0, n = cat_n(); i < n; i++) {
      const CatItem *ci = cat_item(i);
      if (ci && !strcmp(ci->poster, poster)) { idx = i; break; }
    }
  }
  return idx >= 0 ? cat_item(idx) : NULL;
}

static const char *arteSala(void) {
  const CatItem *ci = itemSala();
#ifdef NV_SHOT_HOOKS
  if (shotArte[0]) return shotArte;
#endif
  return ci && ci->backdrop[0] ? ci->backdrop : NULL;
}

static void desenharScrimsLobby(GfxRect r, int vidro, float a) {
  corTok(r, 0.0f, vidro ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, a);
  {
    const float posL[3] = { 0.0f, 0.55f, 1.0f };
    const unsigned corL[3] = { packRGBA(0, 0, 0, (int)(199 * a)), packRGBA(0, 0, 0, (int)(153 * a)), packRGBA(0, 0, 0, 0) };
    gfx_degrade((GfxRect){ r.x, r.y, 1240.0f, r.h }, 0.0f, 1, 3, posL, corL);
  }
  {
    const float posB[2] = { 0.0f, 1.0f };
    const unsigned corB[2] = { packRGBA(0, 0, 0, 0), packRGBA(0, 0, 0, (int)(204 * a)) };
    float yB = r.y + r.h * (560.0f / 1080.0f);
    gfx_degrade((GfxRect){ r.x, yB, r.w, (r.y + r.h) - yB + 2.0f }, 0.0f, 0, 2, posB, corB);
  }
  {
    const float posT[2] = { 0.0f, 1.0f };
    const unsigned corT[2] = { packRGBA(0, 0, 0, (int)(89 * a)), packRGBA(0, 0, 0, 0) };
    gfx_degrade((GfxRect){ r.x, r.y, r.w, 200.0f }, 0.0f, 0, 2, posT, corT);
  }
}

static void desenharFundoLobby(GfxRect r, float a) {
  int vid = ajustes_vidro();
  float arteAlfa = vid ? 1.0f : anim_suave(arteFundoAnim);
  corTok(r, 0.0f, NV_C_SOLID_INFO, a);
  if (arteAlfa > 0.005f) {
    const char *arte = arteSala();
    GLuint t = arte ? tex_obter_hero(arte) : 0;
    if (t) {
      float z = ajustes_animacoes_reduzidas_usuario() ? 0.0f : 0.04f * (1.0f - expf(-tempoEntrada / 9.0f));
      GfxRect zr = { r.x - r.w * z * 0.5f, r.y - r.h * z * 0.5f, r.w * (1.0f + z), r.h * (1.0f + z) };
      gfx_arte_cover(zr, t, tex_aspecto(arte), 0.0f, 0, arteAlfa * a);
    }
    desenharScrimsLobby(r, vid, arteAlfa * a);
  }
}

static float linhaCentro(TxtEstilo es, const char *s, float cx, float y, uint32_t tok, float a, float maxW) {
  float cr, cg, cb, ca;
  unpackTok(tok, &cr, &cg, &cb, &ca);
  TxtLinha l = txt_linha_corta(es, s, (int)(cr * 255 + 0.5f), (int)(cg * 255 + 0.5f), (int)(cb * 255 + 0.5f), 255, maxW);
  txt_desenhar_alpha(l, cx - l.w * 0.5f, y, a * ca);
  return (float)l.h;
}

static void rostoMembro(const JsMembro *p, const char **url, const char **nome) {
  const JsMotor *m = juntos_motor();
  *url = p->av; *nome = p->nome;
  if (m && !strcmp(p->id, m->eu)) {
    const ContaPerfil *c = perfis_item_ativo();
    if (c && !p->av[0]) *url = c->avatarUrl;
    if (c && !p->nome[0]) *nome = c->nome;
  } else if (!p->av[0]) {
    for (int i = 0; i < nAmigos; i++) if (!strcmp(amigoId[i], p->id)) *url = amigoAv[i];
  }
}

static const char *plataformaFonte(int idx, const JsMembro *p) {
#ifdef NV_SHOT_HOOKS
  if (idx >= 0 && idx < 5 && shotMembroDisp[idx][0]) return shotMembroDisp[idx];
#else
  (void)idx;
#endif
  if (!strcmp(p->plat, "lg")) return "LG · webOS";
  if (!strcmp(p->plat, "wgt")) return "Samsung · Tizen";
  if (!strcmp(p->plat, "android")) return "Android TV";
  if (!strcmp(p->plat, "mac")) return "Mac";
  if (!strcmp(p->plat, "windows")) return "Windows";
  if (!strcmp(p->plat, "linux")) return "Linux";
  if (!strcmp(p->plat, "celular")) return i18n("Pelo celular");
  return "TV";
}

// --- Assentos horizontais do lobby (120, 330), 312x246, gap 24 ------------------------------
static int membroPronto(const JsMembro *p) { return p->on && (!strcmp(p->st, "pronto") || !strcmp(p->st, "tocando")); }

static int membroSemFonte(int idx, const JsMembro *p) {
  const JsMotor *m = juntos_motor();
  if (m && !strcmp(p->id, m->eu) && (t38SemFonteLocal || t38NenhumaFonte)) return 1;
  (void)idx;
  return !strcmp(p->st, "semfonte") || !strcmp(p->st, "erro");
}

static void desenharLugar(int i, const JsMembro *p, int vazio, float f, float x, float y, float cardW, float a) {
  int vid = ajustes_vidro();
  float cardH = 246.0f;
  float s = 1.0f + 0.05f * f;
  GfxRect c = { x, y, cardW, cardH };
  float cx = x + cardW * 0.5f;
  float maxW = cardW - 48.0f;
  const JsMotor *m = juntos_motor();
  int pronto = !vazio && !membroSemFonte(i, p) && membroPronto(p);
  int semFonte = !vazio && membroSemFonte(i, p);
  int podeFocar = camada == CAMADA_SALA && !mostrarQr && !cinema && !stream_folha_aberta() && !t28bAtivo();

  if (podeFocar) {
    navigationTarget(-(i + 1), c);
    pontAlvo(c, pontFocarSala, pontAtivarSala, -(i + 1), -(i + 1));
  }
  if (a <= 0.01f) return;

  gfx_transformar(cx, y + cardH * 0.5f, s, origemX, origemY);
  if (f > 0.01f) {
    gfx_sombra_caixa(c, NV_R_PANEL, 0.0f, 8.0f, 24.0f, packRGBA(0, 0, 0, (int)(120 * f * a)));
  }
  if (f > 0.01f) corTok(c, NV_R_PANEL / cardH, vid ? NV_C_GLASS_ROW_FOCUS : NV_C_SOLID_ROW_FOCUS, a);
  else corTok(c, NV_R_PANEL / cardH, vid ? NV_C_GLASS_INFO : NV_C_SOLID_CHIP, a);

  GfxRect avBox = { cx - 58.0f, y + 32.0f, 116.0f, 116.0f };
  GfxRect avCir = { avBox.x + 10.0f, avBox.y + 10.0f, 96.0f, 96.0f };

  if (vazio) {
    corTok(avCir, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_SEG_ON, a);
    float fgR, fgG, fgB, fgA;
    unpackTok(f > 0.5f ? NV_C_GLASS_FG : NV_C_GLASS_FG_66, &fgR, &fgG, &fgB, &fgA);
    gfx_icone((GfxRect){ avCir.x + 30.0f, avCir.y + 30.0f, 36.0f, 36.0f }, "aj_user-plus", fgR, fgG, fgB, a);
    linhaCentro(f > 0.5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, i18n("Mais um lugar"), cx, y + 160.0f, NV_C_GLASS_FG, a, maxW);
    linhaCentro(TXT_PAPEL_CAPTION, i18n("Lugar livre"), cx, y + 199.0f, vid ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66, a, maxW);
    gfx_transformar(960, 540, 1, origemX, origemY);
    return;
  }

  const char *url = NULL, *quem = NULL;
  rostoMembro(p, &url, &quem);
  float opa = (p->on ? 1.0f : 0.45f) * a;
  if (url && url[0] && tex_obter_larg(url, 72.0f)) {
    rec_avatar(avCir, url, quem, p->id, opa);
  } else {
    char ini[8];
    snprintf(ini, sizeof ini, "%.*s", (int)((quem && (quem[0] & 0xC0) == 0xC0) ? 2 : 1), quem && quem[0] ? quem : "?");
    if (ini[0] >= 'a' && ini[0] <= 'z') ini[0] -= 32;
    corTok(avCir, 0.5f, NV_C_SOLID_CHIP, opa);
    corTok(avCir, 0.5f, corPerfilToken(p->nome, i), 0.36f * opa);
    {
      float pr, pg, pb, pa;
      unpackTok(corPerfilToken(p->nome, i), &pr, &pg, &pb, &pa);
      gfx_anel(avCir, 0.5f, 1.5f, pr, pg, pb, 0.78f * opa);
    }
    float fgR, fgG, fgB, fgA;
    unpackTok(NV_C_GLASS_FG, &fgR, &fgG, &fgB, &fgA);
    TxtLinha ti = txt_linha(TXT_PAPEL_TITLE, ini, (int)(fgR * 255), (int)(fgG * 255), (int)(fgB * 255), 255);
    txt_desenhar_alpha(ti, avCir.x + (avCir.w - ti.w) * 0.5f, avCir.y + (avCir.h - ti.h) * 0.5f, opa);
  }

  if (semFonte) {
    float ar, ag, ab, aa;
    unpackTok(NV_C_AMBER, &ar, &ag, &ab, &aa);
    gfx_anel(avBox, 0.5f, 3.0f, ar, ag, ab, a);
  } else if (pronto) {
    float pr, pg, pb, pa, br, bg, bb, ba;
    unpackTok(NV_C_PRESSURE_OK, &pr, &pg, &pb, &pa);
    unpackTok(NV_C_GLASS_BG, &br, &bg, &bb, &ba);
    gfx_anel(avBox, 0.5f, 3.0f, pr, pg, pb, a);
    GfxRect selo = { avBox.x + 84.0f, avBox.y + 84.0f, 32.0f, 32.0f };
    corTok(selo, 0.5f, NV_C_PRESSURE_OK, a);
    gfx_icone((GfxRect){ selo.x + 7.0f, selo.y + 7.0f, 18.0f, 18.0f }, "aj_check", br, bg, bb, a);
  } else if (p->on) {
    float dr, dg, db, da, fr, fg, fb, fa;
    unpackTok(NV_C_GLASS_DIVIDER, &dr, &dg, &db, &da);
    unpackTok(NV_C_GLASS_FG, &fr, &fg, &fb, &fa);
    gfx_anel(avBox, 0.5f, 3.0f, dr, dg, db, a * da);
    float frac = p->pct > 0 ? (float)p->pct / 100.0f : 0.62f;
    float spinIni = (t28bAtivo() || ajustes_animacoes_reduzidas_usuario() || p->pct > 0) ? 0.0f : fmodf(agoraUlt / 1100.0f, 1.0f);
    gfx_arco(avBox, 3.0f, spinIni, fmaxf(0.08f, frac), fr, fg, fb, a);
  }

  char nomeBuf[160];
  if (m && !strcmp(p->id, m->eu)) {
    if (p->anf) snprintf(nomeBuf, sizeof nomeBuf, "%s · %s", i18n("Você"), i18n("anfitrião"));
    else snprintf(nomeBuf, sizeof nomeBuf, "%s", i18n("Você"));
  } else if (p->anf && quem && quem[0]) {
    snprintf(nomeBuf, sizeof nomeBuf, "%s · %s", quem, i18n("anfitrião"));
  } else {
    snprintf(nomeBuf, sizeof nomeBuf, "%s", quem ? quem : "");
  }
  linhaCentro(f > 0.5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, nomeBuf, cx, y + 160.0f, NV_C_GLASS_FG, a, maxW);

  char stTxt[120];
  const char *stIc = "aj_loader";
  uint32_t icTok = vid ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66;
  uint32_t txTok = vid ? NV_C_GLASS_FG_88 : NV_C_GLASS_FG_66;
  if (semFonte) {
    stIc = "aj_triangle-alert";
    icTok = txTok = NV_C_AMBER;
    snprintf(stTxt, sizeof stTxt, "%s", i18n("Sem fonte"));
  } else if (pronto) {
    stIc = "aj_check";
    icTok = NV_C_PRESSURE_OK;
    if (p->altura > 0) snprintf(stTxt, sizeof stTxt, "%s · %dp", i18n("Pronto"), p->altura);
    else snprintf(stTxt, sizeof stTxt, "%s", i18n("Pronto"));
  } else {
    const char *disp = plataformaFonte(i, p);
    if (!strcmp(disp, i18n("Pelo celular"))) snprintf(stTxt, sizeof stTxt, "%s · %s", i18n("Carregando"), i18n("pelo celular"));
    else if (!strcmp(p->st, "procurando")) snprintf(stTxt, sizeof stTxt, "%s", i18n("Procurando fonte"));
    else if (p->pct > 0) snprintf(stTxt, sizeof stTxt, "%s %d%%", i18n("Carregando"), p->pct);
    else snprintf(stTxt, sizeof stTxt, "%s", i18n("Carregando"));
  }
  {
    float ir, ig, ib, ia, tr, tg, tb, ta;
    unpackTok(icTok, &ir, &ig, &ib, &ia);
    unpackTok(txTok, &tr, &tg, &tb, &ta);
    TxtLinha tl = txt_linha_corta(TXT_PAPEL_CAPTION, stTxt, (int)(tr * 255 + 0.5f), (int)(tg * 255 + 0.5f), (int)(tb * 255 + 0.5f), 255, maxW - 26.0f);
    float totW = 18.0f + 8.0f + tl.w;
    float sx = cx - totW * 0.5f;
    gfx_icone((GfxRect){ sx, y + 200.0f + (tl.h - 18.0f) * 0.5f, 18.0f, 18.0f }, stIc, ir, ig, ib, ia * a);
    txt_desenhar_alpha(tl, sx + 26.0f, y + 200.0f, ta * a);
  }
  gfx_transformar(960, 540, 1, origemX, origemY);
}

static int todosProntos(const JsMotor *m) {
  for (int i = 0; i < m->sala.n; i++)
    if (membroSemFonte(i, &m->sala.m[i]) || !membroPronto(&m->sala.m[i])) return 0;
  return m->sala.n > 0;
}

static const char *fraseEspera(const JsMembro *p) {
  if (!p->on) return i18n("%s está ausente.");
  if (!strcmp(p->st, "procurando")) return i18n("%s está procurando fonte.");
  if (!strcmp(p->st, "carregando")) return i18n("%s está carregando o título.");
  if (!strcmp(p->st, "entrando")) return i18n("%s está entrando.");
  if (!strcmp(p->st, "semfonte")) return i18n("%s está sem fonte.");
  if (!strcmp(p->st, "erro")) return i18n("%s teve um erro.");
  return i18n("%s está se preparando.");
}

// --- L-13: Bloco da sala abaixo da lista na Folha Fontes (wqyR0/BUAiF 616722bd) --------------
static int salaFolhaN(void) {
  const JsMotor *m = juntos_motor();
  if (!juntos_no_player() || !m) return 0;
  return m->sala.n < 5 ? m->sala.n : 5;
}
static float salaFolhaH(void) {
  int n = salaFolhaN();
  return n ? (44.0f + 12.0f + n * 60.0f + 16.0f) : 0.0f;
}
static void salaFolhaDesenhar(float x, float y, float w, float a) {
  const JsMotor *m = juntos_motor();
  int n = salaFolhaN();
  int vid = ajustes_vidro();
  char linha[160];
  if (!m || !n) return;

  textoTok(TXT_PAPEL_BODY_L, juntos_sou_anfitriao() ? i18n("Escolha uma fonte para começar")
           : i18n("Esperando o anfitrião escolher uma fonte"),
           x + 16.0f, y + 8.0f, NV_C_GLASS_FG, a, w - 32.0f);
  y += 44.0f;

  float blockH = n * 60.0f + 12.0f;
  GfxRect card = { x, y, w, blockH };
  corTok(card, 22.0f / blockH, NV_C_CARD_SOFT, a);

  for (int i = 0; i < n; i++) {
    const JsMembro *p = &m->sala.m[i];
    const char *url = NULL, *quem = NULL;
    float ry = y + 6.0f + i * 60.0f;
    rostoMembro(p, &url, &quem);
    GfxRect av = { x + 16.0f, ry + 8.0f, 44.0f, 44.0f };
    if (url && url[0] && tex_obter_larg(url, 44.0f)) {
      rec_avatar(av, url, quem, p->id, p->on ? a : 0.45f * a);
    } else {
      char ini[8];
      if (!strcmp(p->id, m->eu)) obterInicialPerfil(ini, sizeof ini, NULL, NULL);
      else inicialDeTexto(quem, ini, sizeof ini);
      corTok(av, 0.5f, vid ? NV_C_GLASS_CHIP : NV_C_SOLID_CHIP, a);
      float fr, fg, fb, fa; unpackTok(NV_C_GLASS_FG, &fr, &fg, &fb, &fa);
      TxtLinha ti = txt_linha(TXT_PAPEL_BODY, ini, (int)(fr * 255), (int)(fg * 255), (int)(fb * 255), 255);
      txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, a);
    }

    const char *nomeExib = !strcmp(p->id, m->eu) ? i18n("Você") : (quem ? quem : "");
    textoTok(TXT_PAPEL_BODY, nomeExib, x + 76.0f, ry + 8.0f, NV_C_GLASS_FG, a, w * 0.42f);
    if (p->on && p->fonte[0] && !membroSemFonte(i, p)) snprintf(linha, sizeof linha, p->altura ? "%s · %dp" : "%s", fonteTexto(p->fonte), p->altura);
    else snprintf(linha, sizeof linha, "%s", plataformaFonte(i, p));
    textoTok(TXT_PAPEL_CAPTION, linha, x + 76.0f, ry + 34.0f, NV_C_GLASS_FG_66, a, w * 0.42f);

    int sem = membroSemFonte(i, p);
    int pr = !sem && membroPronto(p);
    const char *ic = sem ? "aj_triangle-alert" : pr ? "aj_check" : !strcmp(p->st, "procurando") ? "aj_search" : "aj_loader-circle";
    uint32_t tok = sem ? NV_C_AMBER : pr ? NV_C_PRESSURE_OK : NV_C_GLASS_FG_88;
    char stBuf[80];
    if (sem) snprintf(stBuf, sizeof stBuf, "%s", i18n("Sem fonte"));
    else if (pr) snprintf(stBuf, sizeof stBuf, p->altura ? "%s · %dp" : "%s", i18n("Pronto"), p->altura);
    else if (!strcmp(p->st, "procurando")) snprintf(stBuf, sizeof stBuf, "%s", i18n("Procurando fonte"));
    else if (p->pct > 0) snprintf(stBuf, sizeof stBuf, "%s %d%%", i18n("Carregando"), p->pct);
    else snprintf(stBuf, sizeof stBuf, "%s", i18n("Carregando"));

    float cr, cg, cb, ca; unpackTok(tok, &cr, &cg, &cb, &ca);
    TxtLinha ts = txt_linha_corta(TXT_PAPEL_CAPTION_STRONG, stBuf, (int)(cr * 255 + 0.5f), (int)(cg * 255 + 0.5f), (int)(cb * 255 + 0.5f), 255, w * 0.42f);
    float rx = x + w - 16.0f - ts.w;
    if (!sem && !pr && strcmp(p->st, "procurando")) {
      float dr, dg, db, da; unpackTok(NV_C_GLASS_DIVIDER, &dr, &dg, &db, &da);
      GfxRect irSp = { rx - 30.0f, ry + 20.0f, 20.0f, 20.0f };
      gfx_anel(irSp, 0.5f, 2.2f, dr, dg, db, da * a);
      float frac = (p->pct > 0 && p->pct < 100) ? fmaxf(0.25f, p->pct / 100.0f) : 0.72f;
      float spin = ajustes_animacoes_reduzidas_usuario() ? 0.0f : fmodf(agoraUlt / 1100.0f, 1.0f);
      gfx_arco(irSp, 2.2f, spin, frac, cr, cg, cb, ca * a);
    } else {
      gfx_icone((GfxRect){ rx - 32.0f, ry + 19.0f, 22.0f, 22.0f }, ic, cr, cg, cb, ca * a);
    }
    txt_desenhar_alpha(ts, rx, ry + (60.0f - ts.h) * 0.5f, ca * a);
  }
}

// --- L-02/L-03: Folha Ajustes da sala (1232, 31, 640x488) ------------------------------------
static void desenharAjustesFolha(float a) {
  const JsMotor *m = juntos_motor();
  float e = anim_suave(ajustesAnim);
  if (e <= 0.005f || !m) return;
  float alpha = a * e;
  int vid = ajustes_vidro();
  float x = 1232.0f + (1.0f - e) * 688.0f;
  GfxRect r = { x, 31.0f, 640.0f, 488.0f };
  int ativos = camada == CAMADA_AJUSTES;

  if (ativos) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontFecharAjustes, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  desenharCascaFolha(r, i18n("Ajustes da sala"), 1.0f, alpha);

  char valTitulo[160], valFontes[64], valEspera[32];
  const char *tit = m->sala.titulo[0] ? m->sala.titulo : juntos_titulo();
  int tNum = 0, eNum = 0;
  const char *colon = strchr(m->sala.ep, ':');
  if (colon) sscanf(colon + 1, "%d:%d", &tNum, &eNum);
  if (tNum > 0 && eNum > 0) snprintf(valTitulo, sizeof valTitulo, "%s · T%d E%d", tit, tNum, eNum);
  else snprintf(valTitulo, sizeof valTitulo, "%s", tit);
  {
    const JsMembro *eu = jsm_membro(m, m->eu);
    if (eu && eu->fonte[0] && strcmp(eu->fonte, "nenhuma"))
      snprintf(valFontes, sizeof valFontes, "%s · %dp", fonteTexto(eu->fonte), eu->altura > 0 ? eu->altura : 1080);
    else snprintf(valFontes, sizeof valFontes, "%s", i18n("Mesma fonte · 1080p"));
    if (valFontes[0] >= 'a' && valFontes[0] <= 'z') valFontes[0] -= 32;
  }
  snprintf(valEspera, sizeof valEspera, i18n("%d s"), m->sala.espera > 0 ? m->sala.espera : 20);

  const char *icons[6] = { "aj_clapperboard", "aj_layers", "aj_timer", "aj_lock", "aj_users", "aj_image" };
  const char *labels[6] = {
    i18n("Escolher título"), i18n("Fontes"), i18n("Espera por quem chega"),
    i18n("Controle"), i18n("Entrar com código"), i18n("Arte do título no fundo")
  };
  const char *vals[6] = {
    valTitulo, valFontes, valEspera,
    m->sala.controleAnf ? i18n("Só eu") : i18n("Todos"),
    "", ""
  };

  float ry = r.y + 76.0f;
  for (int i = 0; i < 6; i++, ry += 64.0f) {
    GfxRect lr = { r.x + 32.0f, ry, 576.0f, 60.0f };
    int desab = (i == 5 && vid);
    float f = !desab && ativos ? focoAnim[CAMADA_AJUSTES][i + FOCO_ANIM_OFF] : 0.0f;
    if (ativos && !desab) pontAlvo(lr, pontFocarAjustes, pontAtivarAjustes, i, 0);
    desenharLinhaFolha(lr, f, vid, alpha);
    float ir, ig, ib, ia;
    uint32_t txtTok = desab ? NV_C_GLASS_FG_66 : (f > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG);
    unpackTok(desab ? NV_C_GLASS_FG_66 : (f > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_88), &ir, &ig, &ib, &ia);
    gfx_icone((GfxRect){ lr.x + 16.0f, lr.y + 18.0f, 24.0f, 24.0f }, icons[i], ir, ig, ib, ia * alpha);
    textoTok(f > 0.5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, labels[i], lr.x + 54.0f, lr.y + 16.0f, txtTok, alpha, i == 5 ? 400.0f : 310.0f);
    if (i < 5) {
      float rx = lr.x + lr.w - 16.0f;
      unpackTok(f > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_66, &ir, &ig, &ib, &ia);
      gfx_icone((GfxRect){ rx - 20.0f, lr.y + 20.0f, 20.0f, 20.0f }, "aj_chevron-right", ir, ig, ib, ia * alpha);
      if (vals[i][0]) {
        TxtLinha vl = txt_linha_corta(TXT_PAPEL_BODY, vals[i], (int)(ir * 255), (int)(ig * 255), (int)(ib * 255), 255, 210.0f);
        txt_desenhar_alpha(vl, rx - 30.0f - vl.w, lr.y + (lr.h - vl.h) * 0.5f, ia * alpha);
      }
    } else {
      desenharSwitch(lr.x + lr.w - 16.0f - 64.0f, lr.y + 12.0f, vid ? 1 : arteFundoSolido, vid, vid, alpha);
    }
  }
}

// --- L-04: Pergunta "Sair desta sala para entrar em outra?" (540, 398, 840x284) ---------------
static void desenharPerguntaSairEntrar(float a) {
  float e = anim_suave(sairEntrarAnim);
  if (e <= 0.005f) return;
  float alpha = a * e;
  int vid = ajustes_vidro();
  float sc = ajustes_animacoes_reduzidas_usuario() ? 1.0f : (0.96f + 0.04f * e);
  GfxRect r = { 540.0f, 398.0f, 840.0f, 284.0f };
  GfxRect rb0 = { r.x + 48.0f, r.y + r.h - 48.0f - 60.0f, 366.0f, 60.0f };
  GfxRect rb1 = { rb0.x + 366.0f + 12.0f, rb0.y, 366.0f, 60.0f };

  corTok(telaReal(), 0.0f, vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, alpha);
  if (camada == CAMADA_SAIR_ENTRAR) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontVoltarSair, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
    pontAlvo(rb0, pontFocarGenerico, pontAtivarPergunta, 0, 0);
    pontAlvo(rb1, pontFocarGenerico, pontAtivarPergunta, 1, 0);
  }
  gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, sc, origemX, origemY);
  gfx_sombra_caixa(r, NV_R_ISLAND, 0.0f, 12.0f, 32.0f, packRGBA(0, 0, 0, (int)(180 * alpha)));
  if (vid) {
    int rim = gfx_vidro_sem_aro; gfx_vidro_sem_aro = 1;
    gfx_vidro_folha(r, NV_R_ISLAND / r.h, alpha);
    corTok(r, NV_R_ISLAND / r.h, NV_C_GLASS_MODAL, alpha);
    gfx_vidro_sem_aro = rim;
  } else {
    corTok(r, NV_R_ISLAND / r.h, NV_C_SOLID_INFO, alpha);
    gfx_anel(r, NV_R_ISLAND / r.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.08f * alpha);
  }
  textoTok(TXT_PAPEL_TITLE, i18n("Sair desta sala para entrar em outra?"),
           r.x + 48.0f, r.y + 48.0f, NV_C_GLASS_FG, alpha, r.w - 96.0f - 129.0f - 24.0f);
  juntosui_desenhar_relogio(r.x + r.w - 48.0f, r.y + 44.0f, alpha);
  textoTok(TXT_PAPEL_BODY, i18n("A sala continua para os outros, e o controle passa para outra pessoa."),
           r.x + 48.0f, r.y + 112.0f, NV_C_GLASS_FG_66, alpha, r.w - 96.0f);
  desenharBotaoLobby(rb0, i18n("Ficar nesta sala"), NULL, camada == CAMADA_SAIR_ENTRAR ? focoDe(0) : 0.0f, 0, alpha);
  desenharBotaoLobby(rb1, i18n("Sair e entrar"), NULL, camada == CAMADA_SAIR_ENTRAR ? focoDe(1) : 0.0f, 0, alpha);
  gfx_transformar(960, 540, 1, origemX, origemY);
}

// --- L-06/L-07/L-08: Folha Convidar (1232, 31, w=640, QR / N04 Vencido / Companion) -----------
static void desenharConvite(float a) {
  const JsMotor *m = juntos_motor();
  float e = anim_suave(convAnim);
  if (e <= 0.005f) return;
  float alpha = a * e;
  int vid = ajustes_vidro();
  int modo = convModoAtual();
  float x = 1232.0f + (1.0f - e) * 688.0f;
  float bodyH = convBodyH(modo);
  GfxRect r = { x, 31.0f, 640.0f, fminf(1001.0f, bodyH) };
  char codFmt[64];

  if (camada == CAMADA_SALA && mostrarQr) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontFecharConvite, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  desenharCascaFolha(r, i18n("Convidar"), 1.0f, alpha);

  float bx = r.x + 32.0f, bw = 576.0f, y = r.y + 76.0f;
  if (juntos_codigo()[0]) snprintf(codFmt, sizeof codFmt, "%.3s-%s", juntos_codigo(), juntos_codigo() + 3);
  else snprintf(codFmt, sizeof codFmt, "%s", i18n("Preparando…"));

  if (modo == 2) {
    GfxRect av = { bx, y, 56.0f, 56.0f };
    corTok(av, 0.5f, NV_C_PROFILE_1, alpha);
    char ini[8];
    obterInicialPerfil(ini, sizeof ini, NULL, NULL);
    float fr, fg, fb, fa; unpackTok(NV_C_GLASS_FG, &fr, &fg, &fb, &fa);
    TxtLinha ti = txt_linha(TXT_PAPEL_LABEL, ini, (int)(fr * 255), (int)(fg * 255), (int)(fb * 255), 255);
    txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, alpha);

    char msgEnv[160];
    const char *celNome = nomeCelularAtual();
    if (celNome) snprintf(msgEnv, sizeof msgEnv, i18n("Enviado para o celular de %s"), celNome);
    else snprintf(msgEnv, sizeof msgEnv, "%s", i18n("Pelo celular"));
    textoTok(TXT_PAPEL_BODY_L, msgEnv, bx + 76.0f, y + 4.0f, NV_C_GLASS_FG, alpha, bw - 76.0f);
    textoTok(TXT_PAPEL_CAPTION, i18n("Conversa, reações e pedido de pausa"), bx + 76.0f, y + 34.0f, NV_C_GLASS_FG_66, alpha, bw - 76.0f);
    y += 76.0f;

    textoTok(TXT_PAPEL_CAPTION, i18n("Código da sala"), bx, y, NV_C_GLASS_FG_66, alpha, 320.0f);
    textoTok(TXT_PAPEL_HERO, codFmt, bx, y + 22.0f, NV_C_GLASS_FG, alpha, 340.0f);
    float wQrBtn = medirBotaoLobby(i18n("Usar QR"), "aj_qr-code");
    GfxRect bQr = { bx + bw - wQrBtn, y + 22.0f, wQrBtn, 60.0f };
    if (camada == CAMADA_SALA && mostrarQr) pontAlvo(bQr, pontFocarConvite, pontAtivarConvite, -1, 0);
    desenharBotaoLobby(bQr, i18n("Usar QR"), "aj_qr-code", focoConv == -1 ? 1.0f : 0.0f, 0, alpha);
    y += 102.0f;
  } else {
    float fr, fg, fb, fa; unpackTok(NV_C_GLASS_FG_66, &fr, &fg, &fb, &fa);
    y += txt_bloco_corta(TXT_PAPEL_BODY,
        i18n("Pelo celular, a pessoa entra na sala, conversa, manda reações e pode pedir uma pausa."),
        (int)(fr * 255), (int)(fg * 255), (int)(fb * 255), bx, y, bw, 28.0f, alpha * fa, 2) + 20.0f;

    GfxRect qrCard = { bx, y + 4.0f, 198.0f, 198.0f };
    GLuint t = qrTextura(juntos_url_celular(), modo == 1);
    corTok(qrCard, NV_R_BADGE / qrCard.h, NV_C_QR_PAPER, alpha);
    if (t) {
      gfx_rect((GfxRect){ qrCard.x + 16.0f, qrCard.y + 16.0f, 166.0f, 166.0f }, t, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, alpha);
    } else {
      float qr, qg, qb, qa;
      GfxRect anel = { qrCard.x + 63.0f, qrCard.y + 63.0f, 72.0f, 72.0f };
      unpackTok(NV_C_QR_INK, &qr, &qg, &qb, &qa);
      gfx_anel(anel, 0.5f, 4.0f, qr, qg, qb, 0.16f * alpha);
      gfx_arco(anel, 4.0f, fmodf(agoraUlt / 1100.0f, 1.0f), 0.25f, qr, qg, qb, qa * alpha);
    }

    float cx = bx + 230.0f, cw = bw - 230.0f, cy = y + 4.0f;
    textoTok(TXT_PAPEL_CAPTION, i18n("Código da sala"), cx, cy, NV_C_GLASS_FG_66, alpha, cw);
    cy += 26.0f;
    textoTok(TXT_PAPEL_HERO, codFmt, cx, cy, NV_C_GLASS_FG, alpha, cw);
    cy += 64.0f;
    if (modo == 1) {
      unpackTok(NV_C_GLASS_FG_88, &fr, &fg, &fb, &fa);
      cy += txt_bloco_corta(TXT_PAPEL_BODY_L, i18n("O QR venceu. O código continua valendo."),
          (int)(fr * 255), (int)(fg * 255), (int)(fb * 255), cx, cy, cw, 28.0f, alpha * fa, 2) + 12.0f;
      float wGerar = medirBotaoLobby(i18n("Gerar outro"), "aj_refresh-cw");
      GfxRect bGer = { cx, cy, fminf(cw, wGerar), 60.0f };
      if (camada == CAMADA_SALA && mostrarQr) pontAlvo(bGer, pontFocarConvite, pontAtivarConvite, -2, 0);
      desenharBotaoLobby(bGer, i18n("Gerar outro"), "aj_refresh-cw", focoConv == -2 ? 1.0f : 0.0f, 0, alpha);
      y += 222.0f;
    } else {
      textoTok(TXT_PAPEL_CAPTION, i18n("O QR vale 10 minutos"), cx, cy, NV_C_GLASS_FG_66, alpha, cw);
      y += 218.0f;
    }

    if (temLinhaCelularConvite()) {
      const char *celNome = nomeCelularAtual();
      GfxRect rowCel = { bx, y, bw, 60.0f };
      if (camada == CAMADA_SALA && mostrarQr) pontAlvo(rowCel, pontFocarConvite, pontAtivarConvite, -1, 0);
      float fCel = focoConv == -1 ? 1.0f : 0.0f;
      desenharLinhaFolha(rowCel, fCel, vid, alpha);
      float sr, sg, sb, sa;
      unpackTok(fCel > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_88, &sr, &sg, &sb, &sa);
      gfx_icone((GfxRect){ rowCel.x + 26.0f, rowCel.y + 18.0f, 24.0f, 24.0f }, "aj_smartphone", sr, sg, sb, sa * alpha);
      {
        char envTxt[120];
        snprintf(envTxt, sizeof envTxt, i18n("Enviar para o celular de %s"), celNome ? celNome : "");
        textoTok(fCel > 0.5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, envTxt,
                 rowCel.x + 74.0f, rowCel.y + 16.0f, fCel > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG, alpha, bw - 120.0f);
      }
      unpackTok(fCel > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_66, &sr, &sg, &sb, &sa);
      gfx_icone((GfxRect){ rowCel.x + rowCel.w - 36.0f, rowCel.y + 20.0f, 20.0f, 20.0f }, "aj_chevron-right", sr, sg, sb, sa * alpha);
      y += 80.0f;
    }
  }

  if (!juntos_pode_convidar_amigos()) return;
  textoTok(TXT_PAPEL_CAPTION, i18n("Amigos"), bx + 16.0f, y, NV_C_GLASS_FG_66, alpha, bw - 32.0f);
  y += 26.0f;
  float clipY0 = y - 4.0f, clipY1 = r.y + r.h - 16.0f;
  GfxRecorteAnt fora = gfx_recorte_dentro(r.x, clipY0, r.w, fmaxf(1.0f, clipY1 - clipY0));
  y -= convScroll;
  if (!nAmigos) {
    textoTok(TXT_PAPEL_BODY, i18n("Nenhum amigo na lista ainda."), bx + 16.0f, y + 8.0f, NV_C_GLASS_FG_66, alpha, bw - 32.0f);
  }
  for (int i = 0; i < nAmigos; i++, y += 68.0f) {
    GfxRect lr = { bx, y, bw, 64.0f };
    int dentro = 0;
    for (int j = 0; m && j < m->sala.n; j++) dentro |= !strcmp(m->sala.m[j].id, amigoId[i]);
    if (camada == CAMADA_SALA && mostrarQr)
      pontAlvoFaixa(lr, clipY0, clipY1, pontFocarConvite, pontAtivarConvite, i, 0);
    float foc = focoConv == i ? 1.0f : 0.0f;
    desenharLinhaFolha(lr, foc, vid, alpha);
    GfxRect av = { lr.x + 16.0f, lr.y + 10.0f, 44.0f, 44.0f };
    if (amigoAv[i][0] && tex_obter_larg(amigoAv[i], 44.0f)) {
      rec_avatar(av, amigoAv[i], amigoNome[i], amigoId[i], alpha);
    } else {
      char ini[8];
      snprintf(ini, sizeof ini, "%.*s", (int)((amigoNome[i][0] & 0xC0) == 0xC0 ? 2 : 1), amigoNome[i][0] ? amigoNome[i] : "?");
      corTok(av, 0.5f, NV_C_SOLID_CHIP, alpha);
      corTok(av, 0.5f, corPerfilToken(amigoNome[i], i + 1), 0.36f * alpha);
      {
        float pr, pg, pb, pa;
        unpackTok(corPerfilToken(amigoNome[i], i + 1), &pr, &pg, &pb, &pa);
        gfx_anel(av, 0.5f, 1.5f, pr, pg, pb, 0.78f * alpha);
      }
      float ir, ig, ib, ia; unpackTok(NV_C_GLASS_FG, &ir, &ig, &ib, &ia);
      TxtLinha ti = txt_linha(TXT_PAPEL_BODY, ini, (int)(ir * 255), (int)(ig * 255), (int)(ib * 255), 255);
      txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, alpha);
    }
    textoTok(foc > 0.5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, amigoNome[i],
             lr.x + 74.0f, lr.y + 18.0f, foc > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG, alpha, bw - 240.0f);

    int confirmado = juntos_convite_confirmado(amigoId[i]);
    const char *ic = dentro || confirmado ? "aj_circle-check" : "aj_user-plus";
    const char *stRot = dentro ? i18n("Na sala") : confirmado ? i18n("Convidado") : foc > 0.5f ? i18n("Convidar") : "";
    uint32_t stTok = dentro || confirmado ? NV_C_PRESSURE_OK : foc > 0.5f ? NV_C_TEXT_PRIMARY : NV_C_GLASS_FG_66;
    float ir, ig, ib, ia; unpackTok(stTok, &ir, &ig, &ib, &ia);
    float rx = lr.x + lr.w - 16.0f;
    if (stRot[0]) {
      TxtLinha sl = txt_linha(TXT_PAPEL_CAPTION, stRot, (int)(ir * 255), (int)(ig * 255), (int)(ib * 255), 255);
      rx -= sl.w;
      txt_desenhar_alpha(sl, rx, lr.y + (lr.h - sl.h) * 0.5f, ia * alpha);
      rx -= 10.0f;
    }
    gfx_icone((GfxRect){ rx - 22.0f, lr.y + 21.0f, 22.0f, 22.0f }, ic, ir, ig, ib, ia * alpha);
  }
  gfx_recorte_voltar(fora);
}

// --- C-04: Cinema ("O titulo comecou", 120,39 + acoes em 120,928 + TEvQG em 1721,43) --------
static void desenharCinema(GfxRect tela, float L, float B, float e) {
  const JsMotor *m = juntos_motor();
  int vid = ajustes_vidro();
  float y = 928.0f, x = L;
  int i, pausado = m && m->sala.rel.estado == JSE_PAUSADO;
  int nb = (juntos_pode_controlar() || !pausado) ? 2 : 1;
  if (camada == CAMADA_SALA) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontSemAcao, 0, 0);
  }
#ifdef NV_SHOT_HOOKS
  if (shotCinemaArte[0]) {
    GLuint ft = tex_obter_hero(shotCinemaArte);
    if (ft) gfx_arte_cover(tela, ft, tex_aspecto(shotCinemaArte), 0.0f, 0, 1.0f);
  }
#endif
  corTok(tela, 0.0f, vid ? NV_C_VEU_TELA_VIDRO : NV_C_VEU_TELA_SOLIDO, e);
  {
    const float posB[2] = { 0.0f, 1.0f };
    const unsigned corB[2] = { packRGBA(0, 0, 0, 0), packRGBA(0, 0, 0, (int)(204 * e)) };
    float yB = tela.y + tela.h * (660.0f / 1080.0f);
    gfx_degrade((GfxRect){ tela.x, yB, tela.w, (tela.y + tela.h) - yB + 2.0f }, 0.0f, 0, 2, posB, corB);
    const float posT[2] = { 0.0f, 1.0f };
    const unsigned corT[2] = { packRGBA(0, 0, 0, (int)(89 * e)), packRGBA(0, 0, 0, 0) };
    gfx_degrade((GfxRect){ tela.x, tela.y, tela.w, 200.0f }, 0.0f, 0, 2, posT, corT);
  }

  TxtLinha th = txt_linha(TXT_PAPEL_DISPLAY, i18n("O título começou"), 243, 242, 239, 255);
  txt_desenhar_alpha(th, 120.0f, 39.0f, e);
  if (m) {
    char leg[240];
    int tNum = 0, eNum = 0;
    const char *colon = strchr(m->sala.ep, ':');
    if (colon) sscanf(colon + 1, "%d:%d", &tNum, &eNum);
    const char *tit = m->sala.titulo[0] ? m->sala.titulo : juntos_titulo();
    const char *outro = NULL;
    int outros = 0;
    for (int j = 0; j < m->sala.n; j++) {
      if (strcmp(m->sala.m[j].id, m->eu)) {
        if (!outro) outro = m->sala.m[j].nome;
        outros++;
      }
    }
    if (outros == 1 && outro && outro[0] && tNum > 0 && eNum > 0) {
      snprintf(leg, sizeof leg, i18n("Você e %s · %s · Temporada %d · Episódio %d"), outro, tit, tNum, eNum);
    } else if (outros >= 2 && outro && outro[0]) {
      char eMais[96], epTit[200];
      snprintf(eMais, sizeof eMais, i18n("%s e mais %d"), outro, outros - 1);
      if (tNum > 0 && eNum > 0) snprintf(epTit, sizeof epTit, i18n("%s · Temporada %d · Episódio %d"), tit, tNum, eNum);
      else snprintf(epTit, sizeof epTit, "%s", tit);
      snprintf(leg, sizeof leg, "%s, %s · %s", i18n("Você"), eMais, epTit);
    } else if (outros == 1 && outro && outro[0]) {
      char vc[96];
      snprintf(vc, sizeof vc, i18n("Você e %s"), outro);
      snprintf(leg, sizeof leg, "%s · %s", vc, tit);
    } else if (tNum > 0 && eNum > 0) {
      snprintf(leg, sizeof leg, i18n("%s · Temporada %d · Episódio %d"), tit, tNum, eNum);
    } else {
      snprintf(leg, sizeof leg, "%s", tit);
    }
    textoTok(TXT_PAPEL_CAPTION, leg, 120.0f + th.w + 24.0f, 39.0f + (48.0f - 20.0f) * 0.5f, NV_C_GLASS_FG_88, e, 1100.0f);
  }
  if (!saidaCinema.ativo) juntosui_desenhar_relogio(1850.0f, 43.0f, e);

  for (i = 0; i < nb; i++) {
    const char *rot = i == 0 ? i18n("Assistir") : !juntos_pode_controlar() ? i18n("Pedir pausa") : pausado ? i18n("Continuar") : i18n("Pausar");
    const char *ic = i == 0 ? "aj_play" : !juntos_pode_controlar() ? "aj_pause" : pausado ? "aj_play" : "aj_pause";
    float w = medirBotaoLobby(rot, ic);
    GfxRect rb = { x, y, w, 60.0f };
    if (camada == CAMADA_SALA) pontAlvo(rb, pontFocarCinema, pontAtivarCinema, i, 0);
    desenharBotaoLobby(rb, rot, ic, focoDe(i), 0, e);
    x += w + 12.0f;
  }
  (void)B;
}

// --- Lobby principal (L-01, L-05, L-09..L-12) ------------------------------------------------
static void desenharSala(void) {
  const JsMotor *m = juntos_motor();
  GfxRect tela = telaReal();
  int vid = ajustes_vidro();
  float L = 120.0f, R = 1800.0f;
  int i, b[BT_N], totalBotoes = botoesSala(b), nm, k;
  char linha[220];
  if (!m) return;
  nm = m->sala.n < 5 ? m->sala.n : 5;
  k = nm < 5 ? nm + 1 : 5;

  if (cinema) { desenharCinema(tela, L, 1080.0f, anim_suave(cinemaAnim)); custoCamada(4); return; }
  if (conviteSobrePlayer) {
    if (camada == CAMADA_SALA) ponteiro_camada();
    desenharConvite(1.0f);
    custoCamada(3);
    return;
  }

  desenharFundoLobby(tela, 1.0f);
  if (camada == CAMADA_SALA && !mostrarQr) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontSemAcao, 0, 0);
  }
  custoCamada(0);

  TxtLinha tt = txt_linha(TXT_PAPEL_DISPLAY, i18n("Assistir Juntos"), 243, 242, 239, 255);
  txt_desenhar_alpha(tt, 120.0f, 39.0f, 1.0f);
  snprintf(linha, sizeof linha, i18n("Sua sala privada · %d de %d lugares"), nm, 5);
  textoTok(TXT_PAPEL_CAPTION, linha, 120.0f + tt.w + 24.0f, 39.0f + 14.0f, NV_C_GLASS_FG_66, 1.0f, 800.0f);

  int folhaOuAvisoVisivel = mostrarQr || convAnim > 0.01f || camada == CAMADA_AJUSTES || ajustesAnim > 0.01f ||
                            camada == CAMADA_SAIR_ENTRAR || sairEntrarAnim > 0.01f || camada == CAMADA_SAIR ||
                            ilhaAvisoTipo != 0 || ilhaAvisoAnim > 0.01f || stream_folha_aberta();
  if (!folhaOuAvisoVisivel) {
    juntosui_desenhar_relogio(1850.0f, 43.0f, 1.0f);
  }

  {
    const char *logoPath = NULL;
    const char *metaLine = NULL;
#ifdef NV_SHOT_HOOKS
    if (shotLogo[0]) logoPath = shotLogo;
    if (shotMeta[0]) metaLine = shotMeta;
#endif
    const char *tit = m->sala.titulo[0] ? m->sala.titulo : juntos_titulo();
    GLuint lt = logoPath ? tex_obter_hero(logoPath) : 0;
    if (lt) {
      float asp = tex_aspecto(logoPath);
      float dw = 480.0f, dh = 80.0f;
      if (asp > 0.01f) { if (480.0f / 80.0f > asp) dw = 80.0f * asp; else dh = 480.0f / asp; }
      gfx_logo((GfxRect){ 120.0f, 156.0f + (80.0f - dh) * 0.5f, dw, dh }, lt, 1.0f);
    } else {
      logotitulo_desenhar(itemSala(), tit, TXT_PAPEL_HERO, 120.0f, 156.0f, 480.0f, 80.0f, 600.0f, 1.0f);
    }
    if (metaLine) {
      textoTok(TXT_PAPEL_CAPTION, metaLine, 120.0f, 252.0f, NV_C_GLASS_FG_88, 1.0f, 900.0f);
    } else {
      int tNum = 0, eNum = 0;
      const char *colon = strchr(m->sala.ep, ':');
      if (colon) sscanf(colon + 1, "%d:%d", &tNum, &eNum);
      if (tNum > 0 && eNum > 0) snprintf(linha, sizeof linha, i18n("Série · Temporada %d · Episódio %d"), tNum, eNum);
      else snprintf(linha, sizeof linha, "%s", tit);
      textoTok(TXT_PAPEL_CAPTION, linha, 120.0f, 252.0f, NV_C_GLASS_FG_88, 1.0f, 900.0f);
    }
  }
  custoCamada(1);

  float cardW = 312.0f, gapCard = 24.0f;
  float xCard = 120.0f;
  for (i = 0; i < k; i++) {
    int fIdx = -(i + 1);
    float foc = (camada == CAMADA_SALA && !mostrarQr && !stream_folha_aberta()) ? focoDe(fIdx) : 0.0f;
    if (i < nm) desenharLugar(i, &m->sala.m[i], 0, foc, xCard, 330.0f, cardW, 1.0f);
    else desenharLugar(i, NULL, 1, foc, xCard, 330.0f, cardW, 1.0f);
    xCard += cardW + gapCard;
  }
  custoCamada(2);

  {
    const JsMembro *eu = jsm_membro(m, m->eu);
    int euSem = eu && membroSemFonte(0, eu);
    int pr = !euSem && todosProntos(m);
    int prontos = 0, falta = -1;
    for (int j = 0; j < m->sala.n; j++) {
      if (!membroSemFonte(j, &m->sala.m[j]) && membroPronto(&m->sala.m[j])) prontos++;
      else if (falta < 0) falta = j;
    }
    if (euSem) {
      snprintf(linha, sizeof linha, i18n("%d de %d prontos. Você está sem fonte."), prontos, m->sala.n);
    } else if (pr) {
      snprintf(linha, sizeof linha, "%s", i18n("Todos prontos. O filme está preparado em cada TV."));
    } else if (falta >= 0) {
      const char *url, *quem;
      char fr[160];
      rostoMembro(&m->sala.m[falta], &url, &quem);
      snprintf(fr, sizeof fr, fraseEspera(&m->sala.m[falta]), quem);
      snprintf(linha, sizeof linha, i18n("%d de %d prontos. %s"), prontos, m->sala.n, fr);
    } else {
      snprintf(linha, sizeof linha, "%s", i18n("Esperando os outros ficarem prontos"));
    }
    int faltaSemAny = !euSem && falta >= 0 && membroSemFonte(falta, &m->sala.m[falta]);
    if (m->sala.rel.estado == JSE_LOBBY && m->sala.autoMs > 0 && !euSem && !faltaSemAny) {
      int faltaS = (int)ceil(fmax(0.0, (jsr_local(&m->rel, m->sala.autoMs) - (double)nv_ticks64()) / 1000.0));
      if (t28bAtivo()) {
        if (congeladoS < 0) congeladoS = faltaS > 0 ? faltaS : 12;
        faltaS = congeladoS;
      } else congeladoS = -1;
      if (faltaS > 0) {
        size_t len = strlen(linha);
        snprintf(linha + len, sizeof linha - len, i18n(" · %d s"), faltaS);
      }
    }

    GfxRect ic = { 120.0f, 614.0f, 28.0f, 28.0f };
    int faltaSem = !euSem && falta >= 0 && membroSemFonte(falta, &m->sala.m[falta]);
    if (euSem || faltaSem) {
      float ar, ag, ab, aa; unpackTok(NV_C_AMBER, &ar, &ag, &ab, &aa);
      gfx_icone(ic, "aj_triangle-alert", ar, ag, ab, 1.0f);
    } else if (pr) {
      float okr, okg, okb, oka; unpackTok(NV_C_PRESSURE_OK, &okr, &okg, &okb, &oka);
      gfx_icone(ic, "aj_circle-check", okr, okg, okb, 1.0f);
    } else {
      float dr, dg, db, da, fr, fg, fb, fa;
      unpackTok(NV_C_GLASS_DIVIDER, &dr, &dg, &db, &da);
      unpackTok(NV_C_GLASS_FG, &fr, &fg, &fb, &fa);
      gfx_anel(ic, 0.5f, 3.0f, dr, dg, db, da);
      float spinIni = (t28bAtivo() || ajustes_animacoes_reduzidas_usuario()) ? 0.0f : fmodf(agoraUlt / 1100.0f, 1.0f);
      gfx_arco(ic, 3.0f, spinIni, 0.72f, fr, fg, fb, 1.0f);
    }
    textoTok(TXT_PAPEL_BODY_L, linha, 162.0f, 614.0f, NV_C_GLASS_FG, 1.0f, R - 162.0f);
  }

  {
    float ax = 120.0f, ay = 690.0f;
    int permiteFocoAcao = (camada == CAMADA_SALA && !mostrarQr && !stream_folha_aberta());
    for (i = 0; i < totalBotoes; i++) {
      const char *rot = rotuloBotao(b[i]);
      const char *ic = iconeBotao(b[i]);
      float bw = medirBotaoLobby(rot, ic);
      if (ax + bw > R && ax > 120.0f) { ax = 120.0f; ay += 68.0f; }
      GfxRect br = { ax, ay, bw, 60.0f };
      int desab = botaoLobbyDesabilitado(b[i]);
      float f = permiteFocoAcao && !desab ? focoDe(i) : 0.0f;
      if (!desab) {
        navigationTarget(i, br);
        if (permiteFocoAcao) pontAlvo(br, pontFocarSala, pontAtivarSala, i, b[i]);
      }
      desenharBotaoLobby(br, rot, ic, f, desab, 1.0f);
      ax += bw + 12.0f;
    }
  }

  if (ilhaAvisoTipo && ilhaAvisoAnim > 0.01f && !mostrarQr && camada != CAMADA_AJUSTES && camada != CAMADA_SAIR_ENTRAR && !stream_folha_aberta()) {
    const char *ic = ilhaAvisoTipo == 3 ? "aj_triangle-alert" : ilhaAvisoTipo == 1 ? "aj_refresh-cw" : "aj_wifi-off";
    const char *txt = ilhaAvisoTipo == 1 ? i18n("Reconectando à sala…") :
                      ilhaAvisoTipo == 2 ? i18n("A conexão com a sala caiu") : i18n("Nenhuma fonte encontrada");
    int rim = ilhaAvisoTipo == 2 ? 2 : ilhaAvisoTipo == 3 ? 3 : 1;
    desenharIlhaAviso(ic, txt, rim, ilhaAvisoAnim, 1699.0f, 31.0f, 173.0f, 64.0f, 1.0f);
  }

  desenharConvite(1.0f);
  desenharAjustesFolha(1.0f);
  desenharPerguntaSairEntrar(1.0f);
  (void)vid;
  custoCamada(3);
}

// --- Barra lateral CH+ / Pergunta / Reacoes / Fontes ------------------------------------------
static void cabecalhoSala(float esquerda, float direita, float y, float a) {
  const char *c = i18n("Sala em andamento");
  float w = largura(TXT_ILHA_NOME, c);
  gfx_icone((GfxRect){ esquerda, y, 36, 36 }, "aj_users", 0.92f, 0.92f, 0.9f, a);
  txt_tracking(TXT_V2_KICK, i18n("Assistir Juntos"), 245, 245, 245, esquerda + 56, y + 6, a, 2.5f);
  float viva = ajustes_animacoes_reduzidas_usuario() ? 1 : .55f + .45f * sinf(agoraUlt / 420.0f);
  gfx_cor((GfxRect){ direita - w - 24, y + 12, 10, 10 }, 0.5f, 0.45f, 0.9f, 0.6f, viva * a);
  texto(TXT_ILHA_NOME, c, direita - w, y, 225, a, 0);
}

static const Stream *fonteLocal(const JsMotor *m) {
  return m && stream_lista_do_alvo(m->sala.ep) ? stream_item(stream_atual()) : NULL;
}

static void desenharFontes(GfxRect A, float a) {
  const JsMotor *m = juntos_motor();
  float y = A.y - folhaScroll;
  int i, n;
  if (!m) return;
  n = m->sala.n < 5 ? m->sala.n : 5;
  GfxRecorteAnt fora = gfx_recorte_dentro(A.x, A.y, A.w, A.h);
  GfxRect cab = { A.x, y, A.w, 60 };
  if (camada == CAMADA_FONTES) pontAlvoFaixa(cab, A.y, A.y + A.h, pontFocarGenerico, pontAtivarFontes, 0, 0);
  plrui_linha_foco(cab, T21_R_ROW, focoDe(0) * a);
  cabecalhoSala(A.x + 20, A.x + A.w - 20, y + 12, a);
  y += 68;
  for (i = 0; i < n; i++) {
    const JsMembro *p = &m->sala.m[i];
    const Stream *euS = !strcmp(p->id, m->eu) ? fonteLocal(m) : NULL;
    float expA = fonteExp[i], h = 112 + (euS ? 48 * expA : 0);
    GfxRect c = { A.x, y, A.w, h };
    if (y + h >= A.y && y <= A.y + A.h) {
      if (camada == CAMADA_FONTES) pontAlvoFaixa(c, A.y, A.y + A.h, pontFocarGenerico, pontAtivarFontes, i + 1, 0);
      plrui_linha_foco(c, T21_R_ROW, focoDe(i + 1) * a);
      const char *url, *nome;
      rostoMembro(p, &url, &nome);
      rec_avatar((GfxRect){ A.x + 20, y + 20, 56, 56 }, url, nome, p->id, p->on ? a : .45f * a);
      texto(TXT_ILHA_NOME, nome, A.x + 92, y + 20, 245, a, 320);
      if (euS) {
        char res[40] = "", inf[120] = "";
        if (euS->altura > 0) snprintf(res, sizeof res, "%dp", euS->altura);
        if (euS->dolbyVision) snprintf(inf, sizeof inf, "%s%sDV", res, res[0] ? " · " : "");
        else snprintf(inf, sizeof inf, "%s", res);
        if (euS->tamanhoMB > 0) {
          size_t len = strlen(inf);
          snprintf(inf + len, sizeof inf - len, "%s%.1f GB", len ? " · " : "", euS->tamanhoMB / 1024.0f);
        }
        texto(TXT_CAPTION, euS->rotulo, A.x + 92, y + 54, 195, a, A.w - 116);
        if (expA > .02f) {
          char det[200];
          snprintf(det, sizeof det, "%s · %s · %s", inf[0] ? inf : euS->provedor, euS->provedor, i18n("OK para trocar"));
          texto(TXT_ILHA_META, det, A.x + 92, y + 114, 160, a * expA, A.w - 116);
        }
      } else {
        texto(TXT_CAPTION, fonteTexto(p->fonte), A.x + 92, y + 54, 185, a, A.w - 280);
      }
    }
    y += h + 16;
  }
  gfx_recorte_voltar(fora);
}

static void desenharPergunta(const char *titulo, const char *corpo, const char *rostoUrl, const char *rostoNome,
                             const char *b0, const char *b1) {
  GfxRect r = { 610, 360, 700, 340 };
  float w0 = botao_largura(b0, NULL, 1), w1 = botao_largura(b1, NULL, 0);
  float x = r.x + 48;
  GfxRect rb0 = { r.x + 48, r.y + r.h - 48 - BOTAO_H_SECUNDARIO, w0, BOTAO_H_SECUNDARIO };
  GfxRect rb1 = { r.x + 48 + w0 + BOTAO_GAP, r.y + r.h - 48 - BOTAO_H_SECUNDARIO, w1, BOTAO_H_SECUNDARIO };
  if (camada == CAMADA_SAIR || camada == CAMADA_PEDIDO) {
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, camada == CAMADA_SAIR ? pontVoltarSair : pontSemAcao, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
    pontAlvo(rb0, pontFocarGenerico, pontAtivarPergunta, 0, 0);
    pontAlvo(rb1, pontFocarGenerico, pontAtivarPergunta, 1, 0);
  }
  if (rostoNome) { rec_avatar((GfxRect){ r.x + 48, r.y + 44, 64, 64 }, rostoUrl, rostoNome, rostoNome, 1); x = r.x + 132; }
  texto(TXT_ILHA_TITULO, titulo, x, r.y + 52, 245, 1, r.w - (x - r.x) - 48);
  if (corpo) txt_bloco_corta(TXT_ILHA_CORPO, corpo, 190, 190, 190, r.x + 48, r.y + 136, r.w - 96, 34, 1, 3);
  botao_pilula(rb0, b0, NULL, focoDe(0), 1, 0, 1);
  botao_pilula(rb1, b1, NULL, focoDe(1), 0, 0, 1);
}

// Glifos do painel que ainda não estão no atlas de ícones do app.
static void tracosSala(const signed char *pts, int n, float x, float y, uint32_t cor, float a) {
  for (int i = 2; i < n; i += 2) {
    float x0 = pts[i - 2], y0 = pts[i - 1], x1 = pts[i], y1 = pts[i + 1];
    GfxRect q = { x + fminf(x0, x1) - 2, y + fminf(y0, y1) - 2, fabsf(x1 - x0) + 4, fabsf(y1 - y0) + 4 };
    gfx_rect(q, 0, GFX_LINHA, .85f / q.h, (x1 - x0) * (y1 - y0) < 0, 0, 2 / q.h, GFX_TOK_RGB(cor), a);
  }
}

static void glifoSala(const char *ic, float x, float y, uint32_t cor, float a) {
  static const signed char coroa[] = {1,4, 6,8, 10,2, 14,8, 19,4, 16,15, 4,15, 1,4};
  static const signed char fogo[] = {9,1, 8,5, 10,9, 7,11, 4,8, 3,13, 5,17, 10,19, 15,17, 17,13, 15,8, 9,1};
  static const signed char festa[] = {2,18, 6,7, 13,14, 2,18, 6,14};
  static const signed char raio[] = {10,7, 12,4, 14,4, 16,1};
  x -= 10; y -= 10;
  if (!strcmp(ic, "coroa")) {
    tracosSala(coroa, sizeof coroa, x, y, cor, a);
    corTok((GfxRect){x + 4, y + 17, 12, 1.7f}, .5f, cor, a);
  } else if (!strcmp(ic, "jt_remover")) {
    gfx_icone((GfxRect){x - 2, y, 18, 20}, "aj_user", GFX_TOK_RGB(cor), a);
    gfx_icone((GfxRect){x + 12, y + 2, 10, 10}, "aj_x", GFX_TOK_RGB(cor), a);
  } else if (!strcmp(ic, "jt_fogo")) tracosSala(fogo, sizeof fogo, x, y, cor, a);
  else if (!strcmp(ic, "jt_festa")) {
    tracosSala(festa, sizeof festa, x, y, cor, a);
    tracosSala(raio, sizeof raio, x, y, cor, a);
    for (int i = 0; i < 4; i++) corTok((GfxRect){x + 5 + i * 4, y + (i < 2 ? i : 8 + 6 * (i - 2)), 2, 2}, .5f, cor, a);
  } else {
    if (!strcmp(ic, "jt_coracao")) ic = "aj_heart";
    if (!strcmp(ic, "jt_risada")) ic = "aj_smile";
    if (!strcmp(ic, "jt_curtir")) ic = "aj_thumbs-up";
    gfx_icone((GfxRect){x, y, 20, 20}, ic, GFX_TOK_RGB(cor), a);
  }
}

static void linhaMensagem(const MensagemSala *b, float y, float a, int painel, float dx) {
  if (a <= .001f || !b->quem[0] || (b->txt[0] && infantil())) return;
  int celular = !strcmp(b->icone, "aj_message-square");
  const char *marca = i18n("pelo celular");
  TxtEstilo nome = painel ? TXT_PAPEL_CAPTION : TXT_PAPEL_BODY_L;
  TxtEstilo msg = painel ? TXT_PAPEL_BODY : TXT_PAPEL_BODY_L;
  float tam = painel ? 28 : 36;
  float nw = fminf(176, largura(nome, b->nome));
  float mw = celular ? largura(TXT_PAPEL_CAPTION, marca) + 12 : 0;
  float tw = b->txt[0] ? fminf(largura(msg, b->txt), (painel ? 620 : 980) - nw - mw) : 20;
  float x = (painel ? 1160 : 1872 - tam - 24 - nw - tw - mw) + dx;
  avatarSala((GfxRect){x, y - tam * .5f, tam, tam}, b->nome, b->av, a);
  x += tam + 12;
  textoCentroY(nome, b->nome, x, y, nw, NV_C_GLASS_FG, a);
  x += nw + 12;
  if (b->txt[0]) textoCentroY(msg, b->txt, x, y, tw, NV_C_GLASS_FG, a);
  else glifoSala(b->icone, x + 10, y, !strcmp(b->icone, "jt_coracao") ? NV_C_V3_ERRO : NV_C_GLASS_FG, a);
  if (celular) textoCentroY(TXT_PAPEL_CAPTION, marca, x + tw + 12, y + 1, mw, NV_C_GLASS_FG, a);
}

static void desenharRostos(void) {
  const JsMotor *m = juntos_motor();
  GfxRect ir = { 0 };
  int irOk = plrilha_rect(&ir);
  int dir = plrilha_direita();
  int i, n;
  float rightEdge = 1920.0f - NV_ILHA_MARGEM_D;
  float y = NV_ILHA_Y + 10.0f;
  if (!m || !m->temSala || m->sala.n <= 0) return;
  n = m->sala.n > 5 ? 5 : m->sala.n;
  if (dir) {
    float clockLeft = (irOk && ir.x > 960.0f) ? ir.x : (1920.0f - NV_ILHA_MARGEM_D - 440.0f);
    rightEdge = clockLeft - 24.0f;
    if (rightEdge - (n * 30.0f + 10.0f) < 960.0f) {
      rightEdge = 1920.0f - NV_ILHA_MARGEM_D;
      y = fmaxf(NV_ILHA_Y + NV_ILHA_H + 18.0f, irOk ? ir.y + ir.h + 18.0f : 110.0f);
    }
  }
  {
    float w = n * 30.0f + 10.0f;
    float x = rightEdge - w - 12.0f;
    gfx_vidro_painel((GfxRect){ x, y - 6.0f, w + 12.0f, 52.0f }, 0.5f, 0.72f, 0.85f);
    for (i = 0; i < n; i++) {
      const JsMembro *p = &m->sala.m[i];
      float ax = x + 8.0f + i * 30.0f;
      rec_avatar((GfxRect){ ax, y, 40.0f, 40.0f }, p->av, p->nome, p->id, p->on ? 0.92f : 0.42f);
      if (!strcmp(p->st, "carregando") || !strcmp(p->st, "procurando"))
        gfx_cor((GfxRect){ ax + 28.0f, y + 28.0f, 10.0f, 10.0f }, 0.5f, 1.0f, 0.8f, 0.3f, 0.95f);
    }
  }
}

static void desenharBolhas(float g) {
  int red = ajustes_animacoes_reduzidas_usuario();
  for (int i = 0; i < BOLHAS; i++) {
    const MensagemSala *b = &bolha[i];
    if (!mensagemViva(b)) continue;
    float ms = red ? 120 : 220;
    float e = anim_suave((agoraUlt - b->desde) / ms);
    float a = e * anim_suave((b->ate - agoraUlt) / ms);
    linhaMensagem(b, 137 + b->y + g * 16, a, 0, red ? 0 : 24 * (1 - e));
  }
}

static void repousoSala(float g, float a) {
  const JsMotor *m = juntos_motor();
  float w = larguraRepouso(g);
  GfxRect r = {1872 - w, 31, w, 64};
  capsulaSala(r, 32, GFX_MAT_ILHA, saidaCinema.ativo ? a : 1);
  float x = r.x + 22;
  if (g > .6f && m) for (int i = 0; i < m->sala.n; i++) {
    const JsMembro *p = &m->sala.m[i];
    if (!strcmp(p->id, m->eu)) continue;
    avatarSala((GfxRect){x, 49, 28, 28}, p->nome, p->av, alfaCorpo(a) * (p->on ? 1 : .4f));
    x += 34;
  }
  juntosui_desenhar_relogio(1850, 43, 1);
}

static void botaoSala(GfxRect r, int id, const char *txt, const char *ic, float a, int desab) {
  int painel = forma.tipo == CAMADA_PAINEL;
  if (!desab && formaInterativa() && !(painel && t28aAtivo() && id != P_SAIR))
    pontAlvo(r, painel ? pontFocarPainel : pontFocarGenerico,
             painel ? pontAtivarPainel : pontAtivarReacao, id, 0);
  float f = desab ? 0 : focoDe(id);
  if (desab) a *= .38f;
  if (f > .01f) {
    gfx_sombra_caixa(r, 30, 0, 4, 16, packRGBA(0, 0, 0, (int)(110 * a * f)));
    corTok(r, .5f, NV_C_AC_GRAFITE, f * a);
  }
  uint32_t cor = f >= .5f ? NV_C_GLASS_BG : NV_C_GLASS_FG;
  TxtEstilo estilo = f >= .5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L;
  float esp = ic ? (txt ? 30 : 20) : 0;
  float tw = txt ? fminf(r.w - esp - 10, largura(estilo, txt)) : 0;
  float x = r.x + (r.w - esp - tw) * .5f;
  if (ic) glifoSala(ic, x + 10, r.y + 30, cor, a);
  if (txt) textoCentroY(estilo, txt, x + esp, r.y + 30, tw, cor, a);
}

static void reguaSala(float x, float y, float a, int painel, int desab) {
  for (int i = 0; i < 5; i++) {
    char ic[32];
    iconeReacao(ic, sizeof ic, REACOES[i]);
    botaoSala((GfxRect){x + i * 94, y, 86, 60}, (painel ? P_REACAO : 0) + i, NULL, ic, a, desab);
  }
  if (infantil()) return;
  corTok((GfxRect){x + 470, y + 14, 1, 32}, 0, NV_C_GLASS_DIVIDER, a);
  if (painel) {
    botaoSala((GfxRect){x + 480, y, 164, 60}, P_FRASES, i18n("Frases"), "aj_message-square", a, desab);
  } else {
    for (int i = 0; i < 3; i++)
      botaoSala((GfxRect){x + 478 + i * 178, y, 170, 60}, i + 5, frase(FRASES[i]), NULL, a, 0);
  }
}

static void desenharReacoes(float g, float a, float material) {
  float origem = larguraOrigem();
  float w = origem + ((infantil() ? 642 : 1170) - origem) * g;
  GfxRect r = {1872 - w, 31, w, 64 + 16 * g};
  capsulaSala(r, r.h / 2, GFX_MAT_MODAL, material);
  if (formaInterativa()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontFecharReacoes, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  if (a > .001f) {
    GfxRecorteAnt clip = gfx_recorte_dentro(r.x, r.y, r.w - 162, r.h);
    reguaSala(r.x + 12, r.y + r.h / 2 - 30, a, 0, 0);
    gfx_recorte_voltar(clip);
    corTok((GfxRect){1712, 53 + 8 * g, 1, 20}, 0, NV_C_GLASS_DIVIDER, a);
  }
  juntosui_desenhar_relogio(1850, 43 + 8 * g, 1);
  if (carga > 0 && !forma.fechando) arcoSala((GfxRect){1809, 40 + 8 * g, 46, 46}, 3, 0, carga, NV_C_ACCENT, 1 - forma.g);
  desenharBolhas(g);
}

static void linhaMembro(const JsMotor *m, int i, float y, float a) {
  const JsMembro *p = &m->sala.m[i];
  GfxRect linha = {1144, y - 36, 696, 72};
  if (formaInterativa() && !t28bAtivo()) pontAlvo(linha, pontFocarPainel, pontAtivarPainel, i, 0);
  desenharLinhaFolha(linha, focoDe(i), ajustes_vidro(), a);
  avatarSala((GfxRect){1160, y - 22, 44, 44}, p->nome, p->av, p->on ? a : a * .4f);
  const char *nome = !strcmp(p->id, m->eu) ? i18n("Você") : p->nome;
  textoCentroY(focoDe(i) > .5f ? TXT_PAPEL_LABEL : TXT_PAPEL_BODY_L, nome, 1218, y - 11, 600, NV_C_GLASS_FG, a);
  char detalhe[256];
  const char *estado = estadoTexto(p);
  if (p->on && !strcmp(p->st, "tocando")) estado = i18n("Assistindo");
  if (p->on && !strcmp(p->st, "carregando")) estado = i18n("Carregando");
  const char *fonte = !strcmp(p->fonte, "diferente") ? i18n("Fonte diferente") : fonteTexto(p->fonte);
  snprintf(detalhe, sizeof detalhe, "%s%s%s", estado, *fonte ? " · " : "", fonte);
  const char *sub = p->infantil ? i18n("Chat desligado · perfil infantil") :
    p->anf && p->on ? i18n("Anfitrião · controla a reprodução") : detalhe;
  textoCentroY(TXT_PAPEL_CAPTION, sub, 1218, y + 15, 600, NV_C_GLASS_FG_66, a);
}

static void desenharPainel(float g, float a, float material) {
  const JsMotor *m = juntos_motor();
  if (!m) return;
  int caiu = t28bAtivo(), rede = caiu || t28aAtivo();
  int alvo = indicePainel(m);
  if (alvo < 0 || m->sala.m[alvo].anf) {
    const JsMembro *p = sucessor(m);
    alvo = p ? (int)(p - m->sala.m) : -1;
  }
  int acoes = juntos_sou_anfitriao() && alvo >= 0;
  snprintf(alvoDesenhado, sizeof alvoDesenhado, "%s", acoes ? m->sala.m[alvo].id : "");
  float dy = rede ? 37 : 0;
  float extra = dy + (m->sala.n - 3) * 76 - (acoes ? 0 : 84);
  float origem = larguraOrigem();
  float w = origem + (760 - origem) * g;
  GfxRect r = {1872 - w, 31, w, 64 + (778 + extra) * g};
  capsulaSala(r, 32, ajustes_vidro() ? GFX_MAT_MODAL : GFX_MAT_ILHA, material);
  juntosui_desenhar_relogio(1850, 43, 1);
  if (formaInterativa()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontFecharPainel, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  if (a <= .001f) return;
  GfxRecorteAnt clip = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  textoCentroY(TXT_PAPEL_TITLE, i18n("Sala"), 1144, 60, 540, NV_C_GLASS_FG, a);
  char texto[160];
  snprintf(texto, sizeof texto, i18n("Na sala · %d de %d"), m->sala.n, m->sala.max > 0 ? m->sala.max : 5);
  textoCentroY(TXT_PAPEL_CAPTION, texto, 1160, 117, 640, NV_C_GLASS_FG_66, a);
  if (rede) {
    if (caiu) glifoSala("aj_wifi-off", 1170, 150, NV_C_GLASS_FG, a);
    else anelConexao((GfxRect){1160, 140, 20, 20}, agoraUlt, 0, a);
    textoCentroY(TXT_PAPEL_BODY, caiu ? i18n("A conexão com a sala caiu") : i18n("Reconectando à sala…"),
                 1193, 150, 630, NV_C_GLASS_FG, a);
  }
  for (int i = 0; i < m->sala.n; i++) {
    float y = 170 + dy + 76 * i;
    linhaMembro(m, i, y, a);
    if (acoes && i == alvo) {
      botaoSala((GfxRect){1220, y + 44, 283, 60}, P_PASSAR, i18n("Passar o controle"), "coroa", a, rede || !m->sala.m[i].on);
      botaoSala((GfxRect){1515, y + 44, 270, 60}, P_REMOVER, i18n("Remover da sala"), "jt_remover", a, rede);
      dy += 84;
    }
  }
  textoCentroY(TXT_PAPEL_CAPTION, i18n("Mensagens"), 1160, 472 + extra, 640, NV_C_GLASS_FG_66, a);
  for (int i = 0; i < BOLHAS; i++) linhaMensagem(&bolha[i], 509 + 44 * i + extra, a, 1, 0);
  reguaSala(1152, 637 + extra, a, 1, caiu);
  if (juntos_sou_anfitriao()) {
    botaoSala((GfxRect){1152, 717 + extra, 256, 60}, P_CONTROLE,
              m->sala.controleAnf ? i18n("Controle: só eu") : i18n("Controle: todos"), "aj_lock", a, caiu);
    snprintf(texto, sizeof texto, i18n("Espera por quem chega: %d s"), m->sala.espera);
    botaoSala((GfxRect){1420, 717 + extra, 400, 60}, P_ESPERA, texto, "aj_timer", a, caiu);
  } else if (!juntos_pode_controlar()) {
    botaoSala((GfxRect){1152, 717 + extra, 240, 60}, P_CONTROLE, i18n("Pedir pausa"), "aj_pause", a, caiu);
  }
  if (caiu) botaoSala((GfxRect){1152, 781 + extra, 257, 60}, P_TENTAR, i18n("Tentar de novo"), "aj_refresh-cw", a, 0);
  botaoSala((GfxRect){caiu ? 1416 : 1152, 781 + extra, 219, 60}, P_SAIR, i18n("Sair da sala"), "aj_log-out", a, 0);
  gfx_recorte_voltar(clip);
}

static void desenharPerguntaPlayer(float g, float a, float material) {
  const JsMotor *m = juntos_motor();
  int pausa = forma.tipo == CAMADA_PAUSA;
  float origem = larguraOrigem();
  float w = origem + (840 - origem) * g;
  GfxRect r = {1872 - 492 * g - w, 31 + 367 * g, w, 64 + 220 * g};
  capsulaSala(r, 32, GFX_MAT_MODAL, material);
  juntosui_desenhar_relogio(1850 - 518 * g, 43 + 403 * g, 1);
  if (a <= .001f) return;
  GfxRecorteAnt clip = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  char titulo[192], detalhe[384];
  const JsMembro *prox = sucessor(m);
  const char *sub = i18n("Os outros continuam assistindo sem você.");
  if (pausa) {
    snprintf(titulo, sizeof titulo, i18n("%s pediu uma pausa"), pausaNome);
    sub = i18n("Só você controla a reprodução nesta sala.");
  } else if (juntos_sou_anfitriao() && prox) {
    snprintf(detalhe, sizeof detalhe, i18n("%s passa a controlar a sala. Os outros continuam assistindo sem você."), prox->nome);
    sub = detalhe;
  }
  textoCentroY(TXT_PAPEL_TITLE, pausa ? titulo : i18n("Sair da sala?"), 588, 466, 580, NV_C_GLASS_FG, a);
  textoCentroY(TXT_PAPEL_BODY, sub, 588, 525, 744, NV_C_GLASS_FG_66, a);
  if (formaInterativa()) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontAtivarPergunta, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  for (int i = 0; i < 2; i++) {
    GfxRect b = {588 + 378 * i, 579, 366, 60};
    const char *t = pausa ? (i ? i18n("Pausar") : i18n("Continuar")) : (i ? i18n("Sair da sala") : i18n("Ficar"));
    if (formaInterativa()) pontAlvo(b, pontFocarGenerico, pontAtivarPergunta, i, 0);
    desenharBotaoLobby(b, t, NULL, focoDe(i), 0, a);
  }
  gfx_recorte_voltar(clip);
}

static void desenharIlhaSala(void) {
  int red = ajustes_animacoes_reduzidas_usuario();
  float g = red ? 1 : forma.g;
  float a = alfaCorpo(forma.g);
  float material = red ? a : 1;
  if (!forma.tipo || forma.tipo == CAMADA_REACOES) {
    float leitura = 0;
    for (int i = 0; i < BOLHAS; i++) {
      if (!mensagemViva(&bolha[i])) continue;
      float ms = red ? 120 : 220;
      leitura = fmaxf(leitura, anim_suave((agoraUlt - bolha[i].desde) / ms) * anim_suave((bolha[i].ate - agoraUlt) / ms));
    }
    if (leitura > 0 && (forma.tipo || !avisoAtual.chave[0]))
      gfx_luz_canto((GfxRect){780, -650, 1200, 1700}, 0, 980, 760, 950, 0, 0, 0, leitura);
  }
  if (forma.tipo == CAMADA_REACOES) desenharReacoes(g, a, material);
  else if (forma.tipo) {
    corTok(telaReal(), 0, ajustes_vidro() ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, forma.g);
    if (forma.tipo == CAMADA_PAINEL) desenharPainel(g, a, material);
    else desenharPerguntaPlayer(g, a, material);
  } else if (okSegurando || carga > 0) {
    repousoSala(rostosSala, rostosSala);
    arcoSala((GfxRect){1809, 40, 46, 46}, 3, 0, carga, NV_C_ACCENT, 1);
    desenharBolhas(0);
  } else if (avisoAtual.chave[0] || (avisoAnterior.chave[0] && avisoProgresso > 0)) desenharAvisoSala();
  else {
    repousoSala(rostosSala, rostosSala);
    desenharBolhas(0);
  }
}

static int contagemRestante(void) {
  const JsMotor *m = juntos_motor();
  double falta;
#ifdef NV_SHOT_HOOKS
  if (shotContagem) return shotContagem;
#endif
  if (!m || !m->temSala || m->sala.rel.estado != JSE_TOCANDO) return 0;
  falta = m->sala.rel.t0 - jsr_servidor(&m->rel, (double)nv_ticks64());
  if (falta <= 0 || falta > 3200) return 0;
  return (int)ceil(falta / 1000.0);
}

static void desenharContagem(int num) {
  const JsMotor *m = juntos_motor();
  GfxRect tela = telaReal();
  int vid = ajustes_vidro();
  float a = 1.0f;
  float e = ajustes_animacoes_reduzidas_usuario() ? 1.0f : anim_suave(contagemAnim);
  char s[8], meta[180];

  if (vid || arteFundoSolido) desenharFundoLobby(tela, a);
  else corTok(tela, 0.0f, NV_C_SOLID_INFO, a);
  if (vid) corTok(tela, 0.0f, NV_C_GLASS_BG, 0.45f * a);

  TxtLinha th = txt_linha(TXT_PAPEL_DISPLAY, i18n("Começando juntos"), 243, 242, 239, 255);
  txt_desenhar_alpha(th, 120.0f, 39.0f, a);
  {
    const char *tit = m && m->sala.titulo[0] ? m->sala.titulo : juntos_titulo();
    int tNum = 0, eNum = 0;
    const char *colon = m ? strchr(m->sala.ep, ':') : NULL;
    if (colon) sscanf(colon + 1, "%d:%d", &tNum, &eNum);
    if (tNum > 0 && eNum > 0) snprintf(meta, sizeof meta, i18n("%s · Temporada %d · Episódio %d"), tit, tNum, eNum);
    else snprintf(meta, sizeof meta, "%s", tit);
    textoTok(TXT_PAPEL_CAPTION, meta, 120.0f + th.w + 24.0f, 39.0f + 14.0f, NV_C_GLASS_FG_66, a, 900.0f);
  }
  juntosui_desenhar_relogio(1850.0f, 43.0f, a);

  snprintf(s, sizeof s, "%d", num);
  float sc = 0.94f + 0.06f * e;
  TxtLinha lNum = txt_linha(TXT_PAPEL_FLOW00_INITIAL, s, 243, 242, 239, 255);
  gfx_transformar(960.0f, 300.0f + lNum.h * 0.5f, sc, origemX, origemY);
  txt_desenhar_alpha(lNum, (1920.0f - lNum.w) * 0.5f, 300.0f, a * e);
  gfx_transformar(960.0f, 540.0f, 1.0f, origemX, origemY);

  float yFrase = 300.0f + lNum.h + 20.0f;
  const char *fraseTxt = i18n("As luzes se apagam. Juntos.");
  TxtLinha lFr = txt_linha(TXT_PAPEL_BODY_L, fraseTxt, 243, 242, 239, 255);
  float fr, fg, fb, fa; unpackTok(NV_C_GLASS_FG_88, &fr, &fg, &fb, &fa);
  txt_desenhar_alpha(lFr, (1920.0f - lFr.w) * 0.5f, yFrase, a * fa);

  if (m && m->sala.n > 0) {
    int nm = m->sala.n < 5 ? m->sala.n : 5;
    float gap = 40.0f, itemW = 88.0f;
    float totW = nm * itemW + (nm - 1) * gap;
    float px = (1920.0f - totW) * 0.5f;
    float py = yFrase + lFr.h + 60.0f;
    float okR, okG, okB, okA; unpackTok(NV_C_PRESSURE_OK, &okR, &okG, &okB, &okA);
    for (int i = 0; i < nm; i++, px += itemW + gap) {
      const JsMembro *p = &m->sala.m[i];
      const char *url = NULL, *quem = NULL;
      rostoMembro(p, &url, &quem);
      GfxRect ring = { px, py, 88.0f, 88.0f };
      GfxRect av = { px + 8.0f, py + 8.0f, 72.0f, 72.0f };
      gfx_anel(ring, 0.5f, 3.0f, okR, okG, okB, a);
      if (url && url[0] && tex_obter_larg(url, 72.0f)) rec_avatar(av, url, quem, p->id, a);
      else {
        char ini[8];
        if (!strcmp(p->id, m->eu)) obterInicialPerfil(ini, sizeof ini, NULL, NULL);
        else inicialDeTexto(quem, ini, sizeof ini);
        corTok(av, 0.5f, NV_C_SOLID_CHIP, a);
        corTok(av, 0.5f, corPerfilToken(p->nome, i), 0.36f * a);
        {
          float pr, pg, pb, pa;
          unpackTok(corPerfilToken(p->nome, i), &pr, &pg, &pb, &pa);
          gfx_anel(av, 0.5f, 1.5f, pr, pg, pb, 0.78f * a);
        }
        TxtLinha ti = txt_linha(TXT_PAPEL_TITLE, ini, 243, 242, 239, 255);
        txt_desenhar_alpha(ti, av.x + (av.w - ti.w) * 0.5f, av.y + (av.h - ti.h) * 0.5f, a);
      }
      const char *nmRot = !strcmp(p->id, m->eu) ? i18n("Você") : (quem ? quem : "");
      linhaCentro(TXT_PAPEL_CAPTION, nmRot, px + 44.0f, py + 100.0f, NV_C_GLASS_FG_88, a, 110.0f);
    }
  }
}

static int camadaCorpo(Camada c) {
  return !camadaPlayer(c) && c != CAMADA_NADA && c != CAMADA_SALA && c != CAMADA_AJUSTES && c != CAMADA_SAIR_ENTRAR && c != CAMADA_PAINEL;
}

float juntosui_shot_corpo_alfa(void) { return corpoAlfaAtual; }
static void desenharCorpo(GfxRect c, float a, void *u) {
  if (juntos_ativo() && !juntos_no_player()) return;
  Camada visual = (Camada)(intptr_t)u;
  float opacidade = gfx_opacidade_grupo;
  Camada anterior = camadaVisual;
  camadaVisual = visual;
  origemX = c.x - corpoBase.x;
  origemY = c.y + (noPlayer() ? 0 : NV_ILHA_H_ABERTA) - corpoBase.y;
  gfx_transformar(0, 0, 1, origemX, origemY);
  gfx_opacidade_grupo *= a;
  corpoAlfaAtual = a;
  corpoDesenhando = 1;
  if (camada == visual) ponteiro_camada();
  switch (visual) {
    case CAMADA_FOLHA: desenharFolha(); break;
    case CAMADA_CODIGO: desenharCodigo(); break;
    case CAMADA_SAIR:
      desenharPergunta(i18n("Sair da sala?"),
                       juntos_sou_anfitriao() ? i18n("Se outro entrou, a sala passa o controle.")
                                              : i18n("Os outros continuam assistindo sem você."),
                       NULL, NULL, i18n("Sair da sala"), i18n("Continuar assistindo"));
      break;
    case CAMADA_PEDIDO:
      desenharPergunta(i18n("Quer entrar na sala"), pedidoNome, pedidoAv, pedidoNome,
                       i18n("Deixar entrar"), i18n("Recusar"));
      break;
    case CAMADA_FONTES: desenharFontes(corpoBase, 1.0f); break;
    default: break;
  }
  corpoDesenhando = 0;
  gfx_opacidade_grupo = opacidade;
  gfx_sem_transformar();
  camadaVisual = anterior;
}

static void pedirCorpo(void) {
  if (juntos_ativo() && !juntos_no_player()) return;
  if (camadaCorpo(camada)) {
    switch (camada) {
      case CAMADA_FOLHA: {
        float h = corpoAltura(fminf(948, 48 + 40 + 72 + 48 + folhaLinhas() * 76.0f + 12 + 40));
        corpoBase = (GfxRect){ 560, (1080 - h) / 2, 800, h };
        break;
      }
      case CAMADA_CODIGO:
        corpoBase = (GfxRect){ 610, lobbyAberto ? 290.0f : 269.0f, 700, lobbyAberto ? 470.0f : 512.0f };
        break;
      case CAMADA_FONTES:
        corpoBase = (GfxRect){ 600, 140, 720, 760 };
        break;
      default:
        corpoBase = (GfxRect){ 610, 360, 700, 340 };
        break;
    }
    if (noPlayer()) {
      PlrIlhaPedido p = { 0 };
      p.w = corpoBase.w; p.h = corpoBase.h;
      p.corpo = desenharCorpo; p.u = (void *)(intptr_t)camada;
      p.texto = i18n("Assistir Juntos"); p.video = 1;
      plrilha_pedir(&p);
    } else {
      ilha_corpo(corpoBase.w, corpoBase.h + NV_ILHA_H_ABERTA, desenharCorpo, (void *)(intptr_t)camada);
    }
  }
}

void juntosui_desenhar(Uint32 agora) {
  int c = contagemRestante();
  if (juntos_ativo() && !juntos_no_player() && t39Anim <= 0.005f) return;
  if (camadaVisual == CAMADA_PAINEL && central_aberta()) return;
  navigationCount = 0;

  int lobbyVis = (camadaVisual == CAMADA_SALA || camadaVisual == CAMADA_AJUSTES || camadaVisual == CAMADA_SAIR_ENTRAR) &&
                 entrada > 0.005f && c == 0;
  int medir = lobbyVis && !cinema && !conviteSobrePlayer;
  if (medir) custoInicio();

  float esc = gfx_escala_entrar();
  origemX = (NV_VTELA_W - 1920) / 2;
  origemY = (NV_VTELA_H - 1080) / 2;
  gfx_transformar(960, 540, 1, origemX, origemY);

  if (desenhaIlhaSala) lobbyVis = 0;
  if (desenhaIlhaSala && saidaCinema.ativo) {
    float t = agora - saidaCinema.desde;
    int red = ajustes_animacoes_reduzidas_usuario();
    float g = red ? fminf(1, t / 120) : 1 - expf(-4.5f * t / 1000);
    desenharCinema(telaReal(), 120, 1080, 1 - g);
    repousoSala(red ? 1 : g, g);
    lobbyVis = 0;
  } else if (desenhaIlhaSala) desenharIlhaSala();
  else if (noPlayer() && osdVisivel() && !lobbyAberto && !camada && !central_aberta() &&
           !juntosui_opcoes_visiveis() && !stream_folha_aberta() && !c) desenharRostos();

  float opacidade = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= anim_suave(entrada);
  if (lobbyVis) desenharSala();
  gfx_transformar(960, 540, 1, origemX, origemY);
  gfx_opacidade_grupo = opacidade;
  if (c > 0 && (juntos_no_player() || noPlayer())) desenharContagem(c);
  if (t39Anim > 0.005f && !lobbyVis)
    desenharIlhaAviso("aj_log-out", i18n("Sala descartada"), 1, t39Anim, 1743.0f, 32.0f, 113.0f, 60.0f, 1.0f);
  gfx_sem_transformar();
  gfx_escala_sair(esc);

  if (medir) { custoCamada(5); custoFim(); }
}
