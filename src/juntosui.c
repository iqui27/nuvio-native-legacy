// Watch Together (Fluxo 10): costura completa de interface — ver juntosui.h.
// Orquestra Trilha A (juntosui_sala.inc: Sala L-01..L-13, Contagem C-01..C-04,
// Detalhe D-01), Trilha B (juntosui_player.inc: Player P-01..P-23), folhas
// pre-sala (FOLHA/CODIGO) e pedido de entrada F09 (CAMADA_PEDIDO, prazo 30 s).
#include "juntosui.h"
#ifdef _WIN32
void app_cena_congelar(void);
#endif
#include "juntos_mov.h"
#include "juntos_regras.h"
#include "juntosui_priv.h"
#include "folhatv.h"
#include "ajustes.h"
#include "botoes.h"
#include "catalogo.h"
#include "central.h"
#include "companion.h"
#include "gfx.h"
#include "f07_social.h"
#include "modal21.h"
#include "pessoas.h"
#include "telefoneui.h"
#include "idioma.h"
#include "ilha.h"
#include "juntos.h"
#include "juntosfonte.h"
#include "layout.h"
#include "relogiocap.h"
#include "nv_ticks.h"
#include "nv_tokens.h"
#include "perfis.h"
#include "player.h"
#include "plrilha.h"
#include "plrui.h"
#include "ponteiro.h"
#include "recomenda.h"
#include "socialvis.h"
#include "streams.h"
#include "teclavoltar.h"
#include "tela21.h"
#include "tex_cache.h"
#include "text.h"
#include "papel_texto.h"
#include "juntosui_sala.inc"
#include "juntosui_player.inc"
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
extern __attribute__((weak)) int travaui_aberta(void);
extern __attribute__((weak)) void app_cena_congelar(void);
extern __attribute__((weak)) int travaui_abrir_espera(int idxCat, int t, int e);
extern __attribute__((weak)) int player_opcoes_aberta(void);
#else
#include "travaui.h"
void app_cena_congelar(void);
int  player_opcoes_aberta(void);
#endif
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define FOLHA_AMIGOS    F10_UI_FRIENDS_MAX
#define PEDIDO_PRAZO_MS 30000u

// Contexto principal unificado do Fluxo 10 (Trilha A + Trilha B).
static F10UiCtx f10;
static int f10Iniciado;
static void plEvento(const JsEvento *e);
static void plEncerrar(void);
static void plAtualizar(float dt, int emCinema);
static int plEntrada(const SDL_Event *e);
static int plPedir(void);
static int plUsaIlha(void);

// Relogio monotonico para curvas M1..M15 e prazo F09.
static uint64_t f10RelogioMs = 1000u;
static Uint32 ultimoQuadro;
static Uint32 agoraUlt;
static int relogioIniciado;

// Estado das camadas pre-sala (FOLHA / CODIGO) e pedido de entrada F09 (PEDIDO).
static int foco, focoSala;
static int qrPendente;
static int folhaIdx, folhaT, folhaE, soEu;
static char folhaTitulo[160];
static char cod[7] = "000000";
enum { CODIGO_SALA, CODIGO_FOLHA, CODIGO_DIRETO };
static int codPos, origemCodigo;
static const char *const COD_ALFA = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
static char pedidoId[96], pedidoNome[64], pedidoAv[256];
static Uint32 pedidoAte;
static JuntosConvite conv;
static GfxRect corpoBase;
static float origemX, origemY, folhaScroll, folhaVel;
static void juntosOrigem(float dx, float dy);
static float corpoAlfaAtual;

#ifdef NV_SHOT_HOOKS
static int shotOsd, shotPlayer;
static char shotArte[512], shotLogo[512], shotMeta[256], shotCinemaArte[512], shotTmdb[16];
static char shotHora[16], shotInicial[8], shotCelNome[64];
static char shotMembroDisp[5][48];
static int shotT28, shotT38, shotQrModo = -1, shotT39Ativo, shotAmigosLock;
static float shotT39Prog;
#endif

static uint64_t f10AgoraMs(void) {
  if (relogioIniciado) return f10RelogioMs;
  return nv_ticks64();
}

static int travaAbertaSegura(void) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  return travaui_aberta ? travaui_aberta() : 0;
#else
  return travaui_aberta();
#endif
}

static int playerOpcoesAbertaSegura(void) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  return player_opcoes_aberta ? player_opcoes_aberta() : 0;
#else
  return player_opcoes_aberta();
#endif
}

static int playerVisivel(void) {
#ifdef NV_SHOT_HOOKS
  return player_aberto() || shotPlayer;
#else
  return player_aberto();
#endif
}

static int noPlayer(void) { return juntos_no_player() && playerVisivel(); }

static int osdVisivel(void) {
#ifdef NV_SHOT_HOOKS
  return player_controles_visiveis() || shotOsd;
#else
  return player_controles_visiveis();
#endif
}

static void unpackTok(uint32_t tok, float *r, float *g, float *b, float *a) {
  *r = (float)((tok >> 24) & 255u) / 255.0f;
  *g = (float)((tok >> 16) & 255u) / 255.0f;
  *b = (float)((tok >> 8) & 255u) / 255.0f;
  if (a) *a = (float)(tok & 255u) / 255.0f;
}

static void corTok(GfxRect r, float raio, uint32_t tok, float aMult) {
  float cr, cg, cb, ca;
  unpackTok(tok, &cr, &cg, &cb, &ca);
  gfx_cor(r, raio, cr, cg, cb, ca * aMult);
}

static void textoTok(TxtEstilo es, const char *s, float x, float y, uint32_t tok, float a, float maxW) {
  float cr, cg, cb, ca;
  int ir, ig, ib;
  TxtLinha l;
  if (!s || !s[0] || a <= 0.001f) return;
  unpackTok(tok, &cr, &cg, &cb, &ca);
  ir = (int)(cr * 255.0f + 0.5f);
  ig = (int)(cg * 255.0f + 0.5f);
  ib = (int)(cb * 255.0f + 0.5f);
  l = maxW > 0.0f ? txt_linha_corta(es, s, ir, ig, ib, 255, maxW)
                  : txt_linha(es, s, ir, ig, ib, 255);
  txt_desenhar_alpha(l, x, y, a * ca);
}

static float corpoAltura(float h) {
  return fminf(h, (NV_LAYOUT_REAL_H - NV_ILHA_Y - 24.0f) / gfx_escala_ui() - NV_ILHA_H_ABERTA);
}

static const char *arteSala(void) {
  const JsMotor *m = juntos_motor();
  const CatItem *ci = f10s_item_sala(m);
#ifdef NV_SHOT_HOOKS
  if (shotArte[0]) return shotArte;
#endif
  return (ci && ci->backdrop[0]) ? ci->backdrop : NULL;
}

// --- callbacks da camada hospedeira (F10UiHost) para Trilha A e Trilha B -----------------------
static int hostVidro(void *u) { (void)u; return ajustes_vidro() ? 1 : 0; }
static int hostReduzido(void *u) { (void)u; return ajustes_animacoes_reduzidas_usuario() ? 1 : 0; }
static int hostOsdVisivel(void *u) { (void)u; return osdVisivel() ? 1 : 0; }
static int hostNoPlayer(void *u) { (void)u; return noPlayer() ? 1 : 0; }

static void hostDesenharRelogio(void *u, float rightEdge, float y, float a) {
  (void)u;
  juntosui_desenhar_relogio(rightEdge, y, a);
}

/* So a base e a arte: o veu e as rampas sao de f10s_desenhar_fundo, que sabe se
 * a tela e o lobby ou a contagem. */
static void hostDesenharFundoLobby(void *u, GfxRect tela, float a, double pushScale, double artAlpha) {
  (void)u;
  corTok(tela, 0.0f, NV_C_SOLID_LOBBY_BG, a);
  if (artAlpha > 0.005) {
    const char *arte = arteSala();
    GLuint t = arte ? tex_obter_hero(arte) : 0;
    static char dono;   /* a arte que chega do disco acende, em vez de estalar */
    float pronta = foco_vivo(&dono, 0, t != 0), aa = (float)artAlpha * a * pronta * pronta;
    if (t) {
      float z = (float)(pushScale - 1.0);
      GfxRect zr = {
        tela.x - tela.w * z * 0.5f,
        tela.y - tela.h * z * 0.5f,
        tela.w * (1.0f + z),
        tela.h * (1.0f + z)
      };
      gfx_arte_cover(zr, t, tex_aspecto(arte), 0.0f, 0, aa);
    }
  }
}

/* A sala cobre a tela inteira: sair dela dissolve o que se via no que havia
 * por baixo, como toda troca de tela. */
static void hostCongelarCena(void *u) {
  (void)u;
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
  if (app_cena_congelar && juntos_motor() && juntosui_cobre_tela()) app_cena_congelar();
#else
  if (juntos_motor() && juntosui_cobre_tela()) app_cena_congelar();
#endif
}

static void hostAbrirFontes(void *u) {
  (void)u;
  f10.pediuFontes = 1;
}

static void hostAbrirTrava(void *u, const char *imdb, int t, int e, const char *donoNome) {
  int i, n, idx = -1;
  (void)u;
  (void)donoNome;
  if (imdb && imdb[0]) {
    for (i = 0, n = cat_n(); i < n; i++) {
      const CatItem *ci = cat_item(i);
      if (ci && !strcmp(ci->imdb, imdb)) { idx = i; break; }
    }
  }
  if (idx >= 0) {
#if (defined(__GNUC__) || defined(__clang__)) && !defined(_WIN32)
    if (travaui_abrir_espera && travaui_abrir_espera(idx, t, e)) {
      f10_surf_reset(&f10.surfTrava);
      if (f10.camada == F10_CAM_TRAVA) f10.camada = F10_CAM_NADA;
    }
#else
    if (travaui_abrir_espera(idx, t, e)) {
      f10_surf_reset(&f10.surfTrava);
      if (f10.camada == F10_CAM_TRAVA) f10.camada = F10_CAM_NADA;
    }
#endif
  }
}

static void hostEncaminharOkCurto(void *u, const SDL_Event *okEv) {
  (void)u;
  if (okEv) player_evento(okEv);
}

static void f10GarantirInit(void) {
  if (f10Iniciado) return;
  memset(&f10, 0, sizeof f10);
  f10.host.u = &f10;
  f10.host.vidro = hostVidro;
  f10.host.reduzido = hostReduzido;
  f10.host.osd_visivel = hostOsdVisivel;
  f10.host.no_player = hostNoPlayer;
  f10.host.desenhar_relogio = hostDesenharRelogio;
  f10.host.desenhar_fundo_lobby = hostDesenharFundoLobby;
  f10.host.desenhar_foco_linha = NULL;
  f10.host.desenhar_ilha_aviso = NULL;
  f10.host.abrir_fontes = hostAbrirFontes;
  f10.host.congelar_cena = hostCongelarCena;
  f10.host.abrir_trava = hostAbrirTrava;
  f10.host.encaminhar_ok_curto = hostEncaminharOkCurto;
  f10_sala_init(&f10);
  f10_player_init(&f10);
  f10.plateia = layout_tv_ativo();
  f10Iniciado = 1;
}

// --- relogio + avatar TEvQG --------------------------------------------------------------------
static void obterHoraTexto(char *out, size_t n) {
#ifdef NV_SHOT_HOOKS
  if (shotHora[0]) { snprintf(out, n, "%s", shotHora); return; }
#endif
  f10s_obter_hora(out, n);
}

static void obterInicialPerfil(char *out, size_t n, const char **urlOut, const char **nomeOut) {
  const JsMotor *m = juntos_motor();
  f10s_obter_perfil(m, out, n, urlOut, nomeOut);
#ifdef NV_SHOT_HOOKS
  if (shotInicial[0]) snprintf(out, n, "%s", shotInicial);
#endif
}

void juntosui_desenhar_relogio(float rightEdge, float y, float a) {
  char hora[16], inic[8];
  const char *avUrl = NULL, *avNome = NULL;
  float yc = y + 20.0f, fim = rightEdge - REL_COLA;   // fim da vaga da hora
  GfxRect av;
  if (a <= 0.005f) return;
  obterHoraTexto(hora, sizeof hora);
  obterInicialPerfil(inic, sizeof inic, &avUrl, &avNome);
  rel_so_hora(fim, yc, hora, a);
  rel_fio(fim + REL_GAP, yc, a);
  av = (GfxRect){ rightEdge - REL_AV, yc - REL_AV * 0.5f, REL_AV, REL_AV };
  if (avUrl && avUrl[0] && tex_obter_larg(avUrl, REL_AV)) {
    rec_avatar(av, avUrl, avNome, avNome, a);
  } else {
    float sr, sg, sb, sa;
    TxtLinha ti;
    corTok(av, 0.5f, NV_C_SOLID_CHIP, a);
    corTok(av, 0.5f, f10_ui_cor_perfil(avNome, 0), 0.36f * a);
    unpackTok(NV_C_STROKE_SOFT, &sr, &sg, &sb, &sa);
    gfx_anel(av, 0.5f, 1.0f, sr, sg, sb, sa * a);
    ti = txt_linha(TXT_PAPEL_CAPTION, inic, GFX_TOK_BYTES(NV_C_GLASS_FG), 255);
    txt_desenhar_alpha(ti, av.x + (av.w - (float)ti.w) * 0.5f, av.y + (av.h - (float)ti.h) * 0.5f, a);
  }
}

// --- Hooks fortes correspondentes aos weak hooks da Onda 1 (streams.c e player.c) --------------
float f10_streams_sala_bloco_h(void) {
  f10GarantirInit();
  if (!juntos_no_player() || f10.plateia) return 0.0f;      // Plateia: a folha do titulo, sem o bloco da sala
  return f10_sala_bloco_fontes_h(&f10, juntos_motor());
}

void f10_streams_sala_bloco_desenhar(float x, float y, float w, float a) {
  f10GarantirInit();
  if (!juntos_no_player()) return;
  f10_sala_bloco_fontes_desenhar(&f10, juntos_motor(), x, y, w, a);
}

void f10_streams_sala_retornar_foco(void) {
  f10GarantirInit();
  f10_sala_retorno_fontes(&f10, f10AgoraMs());
}

int juntosui_abrir_regua_player(void) {
  f10GarantirInit();
  if (!juntos_no_player()) return 0;
  return f10_player_abrir_regua(&f10, f10AgoraMs());
}

void juntosui_cancelar_pressao_foco(void) {
  if (!f10Iniciado) return;
  f10_player_cancelar_pressao_foco(&f10);
}

static void f10SincronizarMetaCtx(void) {
  const ContaPerfil *cp = perfis_item_ativo();
  const JsMotor *jm = juntos_motor();
  char tImdb[24] = "";
  int tT = 0, tE = 0;
  if (cp && cp->nome[0]) snprintf(f10.euAvatarNome, sizeof f10.euAvatarNome, "%s", cp->nome);
  else if (jm && jm->temSala) {
    const JsMembro *eu = jsm_membro(jm, jm->eu);
    if (eu && eu->nome[0]) snprintf(f10.euAvatarNome, sizeof f10.euAvatarNome, "%s", eu->nome);
  }
  if (cp && cp->avatarUrl[0]) snprintf(f10.euAvatarUrl, sizeof f10.euAvatarUrl, "%s", cp->avatarUrl);
  else f10.euAvatarUrl[0] = '\0';

  if (juntos_trava_bloqueado(tImdb, sizeof tImdb, &tT, &tE, NULL, 0u)) {
    const CatItem *ci = NULL;
    int i, n;
    if (tImdb[0]) {
      for (i = 0, n = cat_n(); i < n; i++) {
        const CatItem *c = cat_item(i);
        if (c && !strcmp(c->imdb, tImdb)) { ci = c; break; }
      }
    }
    if (ci) {
      snprintf(f10.travaTitulo, sizeof f10.travaTitulo, "%s", ci->titulo);
      f10.travaThumb[0] = '\0';
      if (ci->backdrop[0]) snprintf(f10.travaThumb, sizeof f10.travaThumb, "%s", ci->backdrop);
      else if (ci->poster[0]) snprintf(f10.travaThumb, sizeof f10.travaThumb, "%s", ci->poster);
    }
#ifdef NV_SHOT_HOOKS
    if (!f10.travaThumb[0] && shotArte[0]) snprintf(f10.travaThumb, sizeof f10.travaThumb, "%s", shotArte);
#endif
  }
#ifdef NV_SHOT_HOOKS
  if (shotHora[0]) snprintf(f10.shotHora, sizeof f10.shotHora, "%s", shotHora);
  if (shotInicial[0]) snprintf(f10.shotInicial, sizeof f10.shotInicial, "%s", shotInicial);
  if (shotCelNome[0]) snprintf(f10.shotCelNome, sizeof f10.shotCelNome, "%s", shotCelNome);
  if (shotMeta[0]) snprintf(f10.shotMeta, sizeof f10.shotMeta, "%s", shotMeta);
#endif
}

double juntosui_anel_carga_player(uint64_t agoraMs, double *alphaOut) {
  if (!f10Iniciado) {
    if (alphaOut) *alphaOut = 0.0;
    return 0.0;
  }
  if (agoraMs == 0u) agoraMs = f10AgoraMs();
  return f10_player_anel_carga(&f10, agoraMs, alphaOut);
}

int juntosui_suprime_plrilha_player(void) {
  if (!f10Iniciado) return 0;
  if (f10.escolhendoFilme) return 0;
  if (plUsaIlha()) return 0;
  if (f10_player_suprime_plrilha(&f10)) return 1;
  if (f10.lobbyAberto || f10.countdown.active || f10.cinemaAtivo || f10.conviteSobrePlayer ||
      f10.surfSala.active || f10.surfAjustes.active || f10.surfConvite.active) {
    return 1;
  }
  return 0;
}

// --- avisos fora do player ---------------------------------------------------------------------
static void avisoForaPlayer(const char *chave, int tipo, const char *textoTxt, const char *icone,
                            const char *quem, unsigned ms) {
  const JsMotor *m = juntos_motor();
  const JsMembro *p = m && quem ? jsm_membro(m, quem) : NULL;
  if (!textoTxt || !*textoTxt || (juntos_ativo() && !juntos_no_player())) return;
  if (!noPlayer() && juntos_id()[0] && !juntos_banner()) return;
  if (noPlayer()) {
    player_toast_ex(textoTxt, ms, icone ? icone : "aj_users",
                    tipo == ILHA_ERRO ? PLR_TOM_FALHA : tipo == ILHA_LIMITE ? PLR_TOM_LIMITE : PLR_TOM_INFO);
    return;
  }
  {
    IlhaAvisoEx e;
    memset(&e, 0, sizeof e);
    e.chave = chave;
    e.tipo = tipo;
    e.icone = icone ? icone : "aj_users";
    e.texto = textoTxt;
    e.ms = ms;
    if (p) { e.rosto = p->av; e.rostoNome = p->nome; }
    ilha_avisar_ex(&e);
  }
}

// O ESTADO DE CADA CONVITE, para a linha responder ao OK. O servidor nao tem
// recibo de leitura: "enviado" e o que ele aceitou; recebido e a pessoa na sala.
enum { PL_ENVIANDO = 1, PL_ENVIADO, PL_ERRO };
static struct { char id[JSP_ID]; int e; Uint32 em; } plEnvio[F10_UI_FRIENDS_MAX];
static int plEnvioDe(const char *id, Uint32 *em) {
  for (int i = 0; i < F10_UI_FRIENDS_MAX; i++) if (plEnvio[i].e && !strcmp(plEnvio[i].id, id)) {
    if (plEnvio[i].e == PL_ENVIANDO && SDL_GetTicks() - plEnvio[i].em > 15000u) { plEnvio[i].e = PL_ERRO; plEnvio[i].em = SDL_GetTicks(); }
    *em = plEnvio[i].em; return plEnvio[i].e;
  }
  *em = 0; return 0;
}
static void plEnvioPor(const char *id, int e) {
  int i, livre = 0;
  for (i = 0; i < F10_UI_FRIENDS_MAX; i++) {
    if (plEnvio[i].e && !strcmp(plEnvio[i].id, id)) break;
    if (!plEnvio[i].e) livre = i;
  }
  if (i == F10_UI_FRIENDS_MAX) i = livre;
  snprintf(plEnvio[i].id, sizeof plEnvio[i].id, "%s", id);
  plEnvio[i].e = e; plEnvio[i].em = SDL_GetTicks() ? SDL_GetTicks() : 1;
}

void juntosui_convites_limpar(void) {
  int i;
  f10GarantirInit();
  for (i = 0; i < f10.nAmigos; i++) f10.amigos[i].marcado = 0;
  memset(plEnvio, 0, sizeof plEnvio);
}

void juntosui_convite_falhou(const char *id) {
  if (id && *id) plEnvioPor(id, PL_ERRO);
}

void juntosui_convite_confirmado(const char *id) {
  int i;
  if (!id || !id[0]) return;
  f10GarantirInit();
  for (i = 0; i < f10.nAmigos; i++)
    if (!strcmp(f10.amigos[i].id, id)) f10.amigos[i].marcado = 1;
  plEnvioPor(id, PL_ENVIADO);
}

// --- convite (ilha externa / toast) ------------------------------------------------------------
static int convSeguro;   // na TV a ordem e Agora nao, Entrar
void juntosui_convite(const JuntosConvite *c) {
  static IlhaModal m;
  IlhaAvisoEx e;
  char txt[320], f1[120], f2[200], chave[64];
  if (!c) return;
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
  convSeguro = layout_tv_ativo();
  if (convSeguro) {   // I07 (EF7JT): a pergunta no titulo, "Agora não" primeiro e em foco
    snprintf(m.titulo, sizeof m.titulo, i18n("Assistir %s juntos?"), c->titulo);
    m.linha[0] = 0;
    snprintf(m.texto, sizeof m.texto, "%s",
             i18n("Cada pessoa assiste na própria conta. Se sua fonte for outra versão, o Nuvio avisa."));
    snprintf(m.botao[0], sizeof m.botao[0], "%s", i18n("Agora não"));
    snprintf(m.botao[1], sizeof m.botao[1], "%s", i18n("Entrar"));
    m.nBotoes = 2;
    memset(m.botaoIcone, 0, sizeof m.botaoIcone);
    snprintf(m.botaoIcone[0], sizeof m.botaoIcone[0], "aj_clock");
    snprintf(m.botaoIcone[1], sizeof m.botaoIcone[1], "aj_check");
    snprintf(m.cabIcone, sizeof m.cabIcone, "aj_users");
    snprintf(m.linha, sizeof m.linha, i18n("De %s"), c->deNome);
    if (c->imp.rotulo[0]) snprintf(m.estado, sizeof m.estado, i18n("Fonte de %s: %s"), c->deNome, c->imp.rotulo);
    m.midia = ILHA_MIDIA_CARTAZ;
  }
  snprintf(txt, sizeof txt, i18n("%s te chamou para assistir %s"), ilha_forte(f1, sizeof f1, c->deNome),
           ilha_forte(f2, sizeof f2, c->titulo));
  snprintf(chave, sizeof chave, "juntos:c:%s", c->id);
  memset(&e, 0, sizeof e);
  e.chave = chave;
  e.tipo = ILHA_ACENTO;
  e.texto = txt;
  e.ms = 12000u;
  e.modal = &m;
  e.rosto = c->deAv;
  e.rostoNome = c->deNome;
  e.capa = c->poster;
  ilha_avisar_ex(&e);
  if (playerVisivel()) player_toast_ex(txt, 5000, "aj_users", PLR_TOM_NOVO);
}

void juntosui_acao(const char *chave, int botao) {
  if (!chave) return;
  if (!strncmp(chave, "juntos:c:", 9)) {
    const char *id = chave + 9;
    if (strcmp(id, conv.id)) return;
    if (convSeguro && (botao == 1 || botao == 2)) botao = 3 - botao;
    if (botao == 1) juntos_entrar_id(id);
    else if (botao == 2) juntos_recusar(id);
    else if (botao == 3) { juntos_silenciar(conv.deId); juntos_recusar(id); }
  }
}

// --- Fluxo 09: CAMADA_PEDIDO (prazo 30 s, foco seguro 1 = Recusar) -----------------------------
static void responderPedido(int aceitar) {
  if (f10.camada != F10_CAM_PEDIDO) return;
  const JsMotor *m = juntos_motor();
  f10.camada = f10.lobbyAberto ? F10_CAM_SALA : F10_CAM_NADA;
  f10.camadaVisual = f10.camada;
  foco = focoSala;
  // A entrada pode chegar antes da atualização do quadro que encerra o prazo.
  if (m && juntos_sou_anfitriao())
    jsm_aceitar((JsMotor *)m, pedidoId, aceitar && !SDL_TICKS_PASSED(SDL_GetTicks(), pedidoAte));
}

// --- eventos da sala (de juntos.c) -------------------------------------------------------------
void juntosui_evento(const JsEvento *e) {
  const JsMotor *m;
  char t[300];
  f10GarantirInit();
  if (!e || !juntos_no_player()) return;
  m = juntos_motor();

  switch (e->tipo) {
    case JSV_PEDIDO:
      // Na troca de anfitrião o relay pode reenviar o pedido antes do novo retrato da sala.
      if (!e->quem[0]) break;
      if (f10.camada == F10_CAM_PEDIDO) {
        if (!strcmp(pedidoId, e->quem)) break;
        responderPedido(0);
      }
      if (f10.camada == F10_CAM_SALA) focoSala = foco;
      snprintf(pedidoId, sizeof pedidoId, "%s", e->quem);
      snprintf(pedidoNome, sizeof pedidoNome, "%s", e->nome[0] ? e->nome : "?");
      snprintf(pedidoAv, sizeof pedidoAv, "%s", e->txt);
      pedidoAte = SDL_GetTicks() + PEDIDO_PRAZO_MS;
      f10.camada = F10_CAM_PEDIDO;
      f10.camadaVisual = F10_CAM_PEDIDO;
      foco = 1;
      break;
    case JSV_CELULAR:
      qrPendente = 0;
      break;
    case JSV_RECUSADO:
      if (!strcmp(e->k, "anfitriao"))
        avisoForaPlayer("juntos:erro", ILHA_ERRO, i18n("O anfitrião não aceitou a entrada"), "aj_user-x", NULL, 5000u);
      break;
    case JSV_AGUARDANDO:
      avisoForaPlayer("juntos:aguarda", ILHA_INFO, i18n("Esperando o anfitrião aceitar…"), "aj_users", NULL, 8000u);
      break;
    case JSV_FIM: {
      char dur[48] = "";
      if (e->n >= 3600) snprintf(dur, sizeof dur, "%d h %d min", e->n / 3600, (e->n % 3600) / 60);
      else snprintf(dur, sizeof dur, "%d min", e->n / 60 > 0 ? e->n / 60 : 1);
      snprintf(t, sizeof t, i18n("Sala encerrada · %s"), dur);
      avisoForaPlayer("juntos:fim", ILHA_INFO, t, "aj_users", NULL, 6000u);
      break;
    }
    case JSV_ACAO:
      if (!strcmp(e->k, "comecar")) {
        f10.mostrarConvite = 0;
        f10_surf_reset(&f10.surfConvite);
      }
      f10_player_on_evento(&f10, m, e, f10AgoraMs());
      break;
    case JSV_REACAO:
    case JSV_FRASE:
    case JSV_CHAT:
    case JSV_DIGITANDO:
      if (f10.plateia) { plEvento(e); break; }
      f10_player_on_evento(&f10, m, e, f10AgoraMs());
      break;
    case JSV_PEDIR_PAUSA:
    case JSV_AVISO:
    case JSV_SINCRONIZANDO:
      f10_player_on_evento(&f10, m, e, f10AgoraMs());
      break;
    default:
      break;
  }
}

void juntosui_erro(const char *k) {
  const char *t = NULL;
  if (!k) return;
  if (!strcmp(k, "recusado")) t = i18n("O pedido não foi aceito");
  else if (!strcmp(k, "cheia")) t = i18n("A sala já está cheia");
  else if (!strcmp(k, "fim")) t = i18n("Esta sala foi encerrada");
  else if (!strcmp(k, "sem_sala")) t = i18n("Sala não encontrada");
  else if (!strcmp(k, "codigo") || !strcmp(k, "not_found")) t = i18n("Código inválido ou expirado");
  else if (!strcmp(k, "caiu")) t = i18n("Você saiu da sala porque a conexão caiu");
  else if (!strcmp(k, "convite")) {
    t = i18n("Não foi possível enviar agora.");
  }
  else if (!strcmp(k, "qr")) {
    if (f10.mostrarConvite) {
      f10.convCelNome[0] = 0;
      f10.genGuard.qr_valid = 0;
      f10.forcarQr = 2;
      f10s_convite_foco_inicial(&f10, juntos_motor(), f10AgoraMs());
    }
    t = i18n("Não foi possível falar com a sala agora");
  }
  else if (!strcmp(k, "rede")) t = i18n("Não foi possível falar com a sala agora");
  if (t) {
    if (noPlayer()) player_toast_ex(t, 4500, "aj_users", PLR_TOM_FALHA);
    else ilha_avisar("juntos:erro", ILHA_ERRO, "aj_users", t, 4500u, 0);
  }
}

void juntosui_sala_abriu(void) {
  f10GarantirInit();
  if (!juntos_no_player()) return;
  /* A confirmação HTTP assíncrona não fecha a folha que o anfitrião já abriu. */
  if (f10.lobbyAberto && f10.mostrarConvite) return;
  f10.escolhendoFilme = 0;
  f10.plateia = layout_tv_ativo();
  f10_sala_abrir(&f10, f10AgoraMs());
  if (!f10.plateia) {      // Plateia: a folha do titulo, sem o bloco da sala
    stream_folha_sala_h = f10_streams_sala_bloco_h;
    stream_folha_sala_desenhar = f10_streams_sala_bloco_desenhar;
  }
}

void juntosui_sala_fechou(void) {
  f10GarantirInit();
  hostCongelarCena(NULL);
  ilha_cartao(ILHA_JUNTOS, NULL);
  ilha_avisar("juntos:active", 0, NULL, NULL, 0, 0);
  f10_sala_fechar(&f10);
  f10_player_fechar(&f10);
  f10.escolhendoFilme = 0;
  qrPendente = 0;
  foco = focoSala = 0;
  if (f10.plateia) plEncerrar();
  stream_folha_sala_h = NULL;
  stream_folha_sala_desenhar = NULL;
}

void juntosui_sala_descartada(void) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  f10.t39Ativo = 1;
  f10.t39DesdeMs = ag;
  f10_surf_open(&f10.surfT39, ag);
  (void)f10_surf_eval(&f10.surfT39, ag, f10s_reduzido(&f10));
}

void juntosui_fonte_diferente(int v, int pal) {
  const char *t = NULL;
  int eraSem;
  f10GarantirInit();
  eraSem = f10.t38SemFonteLocal || f10.t38NenhumaFonte;
  if (v == JSF_NENHUMA) {
    f10.t38SemFonteLocal = 1;
    f10.t38NenhumaFonte = !pal;
    t = pal ? i18n("Clipe de aviso detectado · trocando de fonte…")
            : i18n("Nenhuma fonte encontrada");
    if (!eraSem && f10.camada == F10_CAM_SALA && !f10.mostrarConvite && !f10.cinemaAtivo) {
      memset(&f10.focoSala, 0, sizeof f10.focoSala);
      f10.focoSala.valid = 1;
      f10.focoSala.kind = F10_FK_ACTION;
      f10.focoSala.action_id = F10_ACT_ESCOLHER_FONTE;
    }
    if (pal) {
      ilha_avisar("juntos:fonte", ILHA_LIMITE, "aj_layers", t, 5000u, 0);
      if (noPlayer()) player_toast_ex(t, 5000, "aj_layers", PLR_TOM_LIMITE);
      return;
    }
  } else if (v == JSF_DIFERENTE) {
    f10.t38SemFonteLocal = 0;
    f10.t38NenhumaFonte = 0;
    t = pal ? i18n("Sua fonte é uma versão PAL, mais rápida. Pode desalinhar.")
            : i18n("Sua fonte tem duração diferente. Pode desalinhar em cenas.");
  } else {
    f10.t38SemFonteLocal = 0;
    f10.t38NenhumaFonte = 0;
  }
  if (t && !f10.t38NenhumaFonte) avisoForaPlayer("juntos:fonte", ILHA_LIMITE, t, "aj_triangle-alert", NULL, 7000u);
}

void juntosui_perguntar_sair(void) {
  f10GarantirInit();
  if (!juntos_no_player()) return;
  if (f10.lobbyAberto || f10.countdown.active || f10.cinemaAtivo) {
    f10s_abrir_perguntar_sair(&f10, f10AgoraMs());
  } else {
    f10_player_perguntar_sair(&f10, juntos_motor(), f10AgoraMs());
  }
}

int juntosui_escolhendo_filme(void) { return f10Iniciado && juntos_no_player() && f10.escolhendoFilme; }

int juntosui_voltar_filme(void) {
  if (!f10Iniciado || !juntos_no_player() || !f10.escolhendoFilme) return 0;
  juntos_desistir_titulo();
  juntosui_sala_abriu();
  return 1;
}

// --- folha pre-sala e entrada por codigo -------------------------------------------------------
static void carregarAmigosFolha(void) {
#ifdef NV_SHOT_HOOKS
  if (socialvis_n_amigos() == 0 && shotAmigosLock) return;
#endif
  f10s_carregar_amigos(&f10);
}

static int folhaLinhas(void) { return f10.nAmigos + 3; }

static void abrirSalaDaFolha(void) {
  const CatItem *ci = cat_item(folhaIdx);
  const char *lista[FOLHA_AMIGOS];
  int i, n = 0;
  if (!ci) return;
  for (i = 0; i < f10.nAmigos && n < FOLHA_AMIGOS; i++) {
    if (f10.amigos[i].marcado) lista[n++] = f10.amigos[i].id;
  }
  juntos_preparar(ci->imdb, folhaT, folhaE, ci->titulo, ci->poster, lista, n, soEu);
  if (!juntos_ativo()) return;
  juntosui_sala_abriu();
}

void juntosui_abrir_codigo(void) {
  f10GarantirInit();
  if (!juntos_disponivel()) {
    ilha_avisar("juntos:erro", ILHA_INFO, "aj_users", i18n("Ligue a conta Nuvio e o Social para assistir junto"), 5000u, 0);
    return;
  }
  if (juntos_ativo()) return;
  origemCodigo = CODIGO_DIRETO;
  f10.camada = F10_CAM_CODIGO;
  f10.camadaVisual = F10_CAM_CODIGO;
  codPos = 0;
}

// Só a entrada direta da TV é uma página. A sala e a folha de convite
// conservam a janela da Ilha e o destino de Voltar de onde vieram.
int juntosui_codigo_tela(void) {
  return f10Iniciado && f10.camada == F10_CAM_CODIGO && origemCodigo == CODIGO_DIRETO &&
         !f10.lobbyAberto && !juntos_ativo() && !telefoneui_ativo() && !layout_desktop_ativo();
}

void juntosui_voltar_grupo(void) {
  if (!f10Iniciado || f10.camada != F10_CAM_NADA || !juntos_disponivel() || juntos_ativo()) return;
  f10.camada = f10.camadaVisual = F10_CAM_CODIGO;
  codPos = 7;  // Preserva também as letras e a origem da entrada.
}

void juntosui_abrir_folha(int idx, int t, int e) {
  f10GarantirInit();
  if (!juntos_disponivel()) {
    ilha_avisar("juntos:erro", ILHA_INFO, "aj_users", i18n("Ligue a conta Nuvio e o Social para assistir junto"), 5000u, 0);
    return;
  }
  if (juntos_trocando_titulo()) {
    const CatItem *ci = cat_item(idx);
    if (ci) juntos_confirmar_titulo(ci->imdb, t, e, ci->titulo, ci->poster);
    return;
  }
  if (juntos_ativo() && !juntos_no_player()) return;
  if (juntos_ativo()) {
    const CatItem *ci = cat_item(idx);
    if (f10.escolhendoFilme && ci) juntos_escolher_titulo(ci->imdb, t, e, ci->titulo, ci->poster);
    else juntosui_sala_abriu();
    return;
  }
  folhaIdx = idx;
  folhaT = t;
  folhaE = e;
  { const CatItem *ci = cat_item(idx); snprintf(folhaTitulo, sizeof folhaTitulo, "%s", ci ? ci->titulo : ""); }
  carregarAmigosFolha();
  abrirSalaDaFolha();
}

void juntosui_abrir_folha_amigos(int idxCat, int t, int e, const char (*amigos)[96], int nAmigosArg) {
  f10GarantirInit();
  if (!juntos_disponivel()) {
    ilha_avisar("juntos:erro", ILHA_INFO, "aj_users", i18n("Ligue a conta Nuvio e o Social para assistir junto"), 5000u, 0);
    return;
  }
  if (juntos_ativo() && !juntos_no_player()) return;
  if (juntos_ativo()) {
    const CatItem *ci = cat_item(idxCat);
    if (f10.escolhendoFilme) {
      if (ci) juntos_escolher_titulo(ci->imdb, t, e, ci->titulo, ci->poster);
      return;
    }
    if (amigos && nAmigosArg > 0) {
      const char *lista[FOLHA_AMIGOS];
      int k, i, n = 0;
      carregarAmigosFolha();
      for (k = 0; k < nAmigosArg && n < FOLHA_AMIGOS; k++) {
        if (!amigos[k][0]) continue;
        for (i = 0; i < f10.nAmigos; i++) {
          if (!strcmp(f10.amigos[i].id, amigos[k]) || !strcmp(f10.amigos[i].nome, amigos[k])) {
            lista[n++] = f10.amigos[i].id;
            break;
          }
        }
      }
      if (n > 0) juntos_convidar(lista, n);
    }
    juntosui_sala_abriu();
    return;
  }
  folhaIdx = idxCat;
  folhaT = t;
  folhaE = e;
  { const CatItem *ci = cat_item(idxCat); snprintf(folhaTitulo, sizeof folhaTitulo, "%s", ci ? ci->titulo : ""); }
  carregarAmigosFolha();
  if (amigos && nAmigosArg > 0) {
    int k, i;
    for (k = 0; k < nAmigosArg; k++) {
      if (!amigos[k][0]) continue;
      for (i = 0; i < f10.nAmigos; i++) {
        if (!strcmp(f10.amigos[i].id, amigos[k]) || !strcmp(f10.amigos[i].nome, amigos[k]))
          f10.amigos[i].marcado = 1;
      }
    }
  }
  f10.camada = F10_CAM_FOLHA;
  f10.camadaVisual = F10_CAM_FOLHA;
  foco = 0;
}

void juntosui_abrir_convidar_player(void) {
  uint64_t ag;
  f10GarantirInit();
  if (!juntos_no_player()) return;
  ag = f10AgoraMs();
  f10.conviteSobrePlayer = !f10.lobbyAberto;
  f10.camada = F10_CAM_SALA;
  f10.camadaVisual = F10_CAM_SALA;
  f10s_abrir_convite(&f10, juntos_motor(), ag);
}

// --- flags consumidas por app.c ----------------------------------------------------------------
int juntosui_pediu_reproduzir(void) {
  int p = f10.pediuReproduzir && (!juntos_ativo() || juntos_no_player());
  f10.pediuReproduzir = 0;
  return p;
}

int juntosui_pediu_escolher_filme(void) {
  int p = f10.pediuEscolherFilme && juntos_no_player();
  f10.pediuEscolherFilme = 0;
  return p;
}

int juntosui_pediu_fechar_player(void) {
  int p = f10.pediuFecharPlayer && (!juntos_ativo() || juntos_no_player());
  f10.pediuFecharPlayer = 0;
  return p;
}

int juntosui_pediu_fontes(void) {
  int p = f10.pediuFontes && juntos_no_player();
  f10.pediuFontes = 0;
  return p;
}

int juntosui_pediu_escolher_grupo(void) {
  int p = f10.pediuGrupo;
  f10.pediuGrupo = 0;
  return p;
}

int juntosui_aberta(void) {
  if (!f10Iniciado) return 0;
  return (!juntos_ativo() || juntos_no_player()) && (f10.camada != F10_CAM_NADA || f10.okPress.active);
}

int juntosui_cobre_tela(void) {
  if (!f10Iniciado) return 0;
  if (juntos_ativo() && !juntos_no_player()) return 0;
  if (f10.conviteSobrePlayer || f10.escolhendoFilme || f10.cinemaAtivo) return 0;
  if (f10.countdown.active) return 1;
  return f10.lobbyAberto && f10.surfSala.active && f10.surfSala.last.g >= 0.999;
}

int juntosui_cobre_ilha(void) {
  if (!f10Iniciado) return 0;
  if (f10.t39Ativo || f10.surfT39.active) return 1;
  if (juntosui_cobre_tela()) return 1;
  return 0;
}

// --- F11-31 (P12): resumo da sala na unica Ilha ixXfD do player --------------------------------
int juntosui_ilha_resumo(JuntosIlhaResumo *out) {
  const JsMotor *m = juntos_motor();
  int i, n;
  if (out) memset(out, 0, sizeof *out);
  if (!juntos_no_player() || !m || !m->temSala || m->sala.n <= 0) return 0;
  if (!out) return 1;
  out->ativo = 1;
  out->nMembros = m->sala.n;
  n = m->sala.n > 5 ? 5 : m->sala.n;
  out->nVisiveis = n;
  out->souAnfitriao = juntos_sou_anfitriao();
  snprintf(out->rotuloSala, sizeof out->rotuloSala, i18n("Sala · %d"), m->sala.n);
  for (i = 0; i < m->sala.n; i++) {
    if (m->sala.m[i].anf) {
      const char *url = NULL, *nome = NULL;
      f10s_rosto_membro(&f10, m, &m->sala.m[i], &url, &nome);
      snprintf(out->anfitriao, sizeof out->anfitriao, "%s",
               !strcmp(m->sala.m[i].id, m->eu) ? i18n("Você") : (nome && nome[0] ? nome : m->sala.m[i].nome));
      break;
    }
  }
  for (i = 0; i < n; i++) {
    const JsMembro *p = &m->sala.m[i];
    const char *url = NULL, *nome = NULL;
    f10s_rosto_membro(&f10, m, p, &url, &nome);
    if (!strcmp(p->id, m->eu)) obterInicialPerfil(out->iniciais[i], sizeof out->iniciais[i], NULL, NULL);
    else f10s_inicial(nome && nome[0] ? nome : p->nome, out->iniciais[i], sizeof out->iniciais[i]);
    snprintf(out->avatares[i], sizeof out->avatares[i], "%s", url ? url : "");
    snprintf(out->nomes[i], sizeof out->nomes[i], "%s", nome && nome[0] ? nome : p->nome);
    snprintf(out->ids[i], sizeof out->ids[i], "%s", p->id);
    out->online[i] = p->on ? 1 : 0;
    out->carregando[i] = (!strcmp(p->st, "carregando") || !strcmp(p->st, "procurando")) ? 1 : 0;
    out->cores[i] = f10_ui_cor_perfil(out->nomes[i], i);
  }
  return 1;
}

// --- despacho de entrada SDL -------------------------------------------------------------------
static int ehOk(SDL_Keycode k) {
  return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
}

int juntosui_evento_sdl(const SDL_Event *e) {
  const JsMotor *m;
  uint64_t agoraMs;
  f10GarantirInit();
  if (!e) return 0;

  // Perda de foco da janela cancela pressao de OK (M8) sem consumir o evento.
  if (e->type == SDL_WINDOWEVENT &&
      (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST ||
       e->window.event == SDL_WINDOWEVENT_HIDDEN ||
       e->window.event == SDL_WINDOWEVENT_MINIMIZED)) {
    f10_player_cancelar_pressao_foco(&f10);
    return 0;
  }

  if (juntos_ativo() && !juntos_no_player()) return 0;
  if (stream_folha_aberta() || travaAbertaSegura()) return 0;

  m = juntos_motor();
  agoraMs = f10AgoraMs();

  if (f10.plateia && plEntrada(e)) return 1;
  // 1. Camadas pre-sala e pedido F09 (FOLHA, CODIGO, PEDIDO)
  if (f10.camada == F10_CAM_FOLHA || f10.camada == F10_CAM_CODIGO || f10.camada == F10_CAM_PEDIDO) {
    SDL_Keycode k;
    if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
    if (e->type == SDL_KEYUP) return 1;
    k = e->key.keysym.sym;
    if (e->key.repeat && f10.camada != F10_CAM_CODIGO &&
        k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT) {
      return 1;
    }
    if (f10.camada == F10_CAM_FOLHA) {
      int n = folhaLinhas();
      if (nv_tecla_voltar(e)) { f10.camada = F10_CAM_NADA; f10.camadaVisual = F10_CAM_NADA; }
      else if (k == SDLK_UP && foco > 0) foco--;
      else if (k == SDLK_DOWN && foco < n - 1) foco++;
      else if (ehOk(k)) {
        if (foco < f10.nAmigos) f10.amigos[foco].marcado = !f10.amigos[foco].marcado;
        else if (foco == f10.nAmigos) soEu = !soEu;
        else if (foco == f10.nAmigos + 1) abrirSalaDaFolha();
        else { origemCodigo = CODIGO_FOLHA; f10.camada = F10_CAM_CODIGO; f10.camadaVisual = F10_CAM_CODIGO; codPos = 0; }
      }
      return 1;
    }
    if (f10.camada == F10_CAM_CODIGO) {
      if (e->key.repeat && ehOk(k)) return 1;
      if (nv_tecla_voltar(e)) {
        if (f10.lobbyAberto) juntosui_sala_abriu();
        else if (origemCodigo == CODIGO_FOLHA) { f10.camada = F10_CAM_FOLHA; f10.camadaVisual = F10_CAM_FOLHA; }
        else { f10.camada = F10_CAM_NADA; f10.camadaVisual = F10_CAM_NADA; }
      } else if (codPos == 6) {
        if (k == SDLK_LEFT || k == SDLK_UP) codPos = 5;
        else if ((k == SDLK_RIGHT || k == SDLK_DOWN) && !f10.lobbyAberto) codPos = 7;
        else if (ehOk(k)) { juntos_entrar_codigo(cod); f10.camada = F10_CAM_NADA; f10.camadaVisual = F10_CAM_NADA; }
      } else if (codPos == 7) {
        if (f10.lobbyAberto) codPos = 6;
        else if (k == SDLK_LEFT || k == SDLK_UP) codPos = 6;
        else if (ehOk(k)) { f10.pediuGrupo = 1; f10.camada = F10_CAM_NADA; f10.camadaVisual = F10_CAM_NADA; }
      } else {
        const char *p = strchr(COD_ALFA, cod[codPos]);
        int i = p ? (int)(p - COD_ALFA) : 0;
        if (k == SDLK_LEFT && codPos > 0) codPos--;
        else if (k == SDLK_RIGHT) { if (codPos < 5) codPos++; else codPos = 6; }
        else if (k == SDLK_UP) cod[codPos] = COD_ALFA[(i + 1) % 32];
        else if (k == SDLK_DOWN) cod[codPos] = COD_ALFA[(i + 31) % 32];
        else if (k >= SDLK_0 && k <= SDLK_9) { cod[codPos] = (char)('0' + (k - SDLK_0)); if (codPos < 5) codPos++; }
        else if (k >= SDLK_a && k <= SDLK_z) {
          char c = (char)('A' + (k - SDLK_a));
          if (strchr(COD_ALFA, c)) { cod[codPos] = c; if (codPos < 5) codPos++; }
        } else if (ehOk(k)) { juntos_entrar_codigo(cod); f10.camada = F10_CAM_NADA; f10.camadaVisual = F10_CAM_NADA; }
      }
      return 1;
    }
    // F10_CAM_PEDIDO (F09)
    if (nv_tecla_voltar(e)) responderPedido(0);
    else if (k == SDLK_LEFT) foco = 0;
    else if (k == SDLK_RIGHT) foco = 1;
    else if (ehOk(k)) responderPedido(foco == 0);
    return 1;
  }

  // 2. Trilha A: Sala (L-01..L-13), Ajustes, L-04 Trocar sala, Contagem (C-01..C-04), Convite sobre player
  if (!f10.escolhendoFilme &&
      (f10.camada == F10_CAM_SALA || f10.camada == F10_CAM_AJUSTES ||
       f10.camada == F10_CAM_SAIR_ENTRAR || f10.camada == F10_CAM_CONTAGEM ||
       (f10.camada == F10_CAM_SAIR && (f10.lobbyAberto || f10.countdown.active || f10.cinemaAtivo)))) {
    int r = f10_sala_evento(&f10, m, e, agoraMs);
    if (f10.pediuEscolherFilme) f10.escolhendoFilme = 1;
    if (f10.camada == F10_CAM_CODIGO) { origemCodigo = CODIGO_SALA; codPos = 0; }
    return r;
  }

  // 3. Trilha B: Player (P-01..P-23) — D-01 no Detalhe retorna 0 sem consumir setas nem OK!
  if (f10.escolhendoFilme) return 0;
  return f10_player_evento(&f10, m, e, agoraMs);
}

// --- atualizacao por quadro --------------------------------------------------------------------
static int camadaCorpo(F10Camada c) {
  /* Codex P1-4: F10_CAM_PEDIDO e composto diretamente em juntosui_desenhar acima de Sala/Player,
   * independente da supressao de plrilha/ilha. */
  return c == F10_CAM_FOLHA || c == F10_CAM_CODIGO;
}

static void desenharCorpo(GfxRect c, float a, void *u);

static void pedirCorpo(void) {
  if (juntosui_codigo_tela()) return;
  if (juntos_ativo() && !juntos_no_player()) return;
  if (!camadaCorpo(f10.camada)) return;
  if (f10.camada == F10_CAM_FOLHA) {
    float h = corpoAltura(fminf(948.0f, 48.0f + 40.0f + 72.0f + 48.0f + (float)folhaLinhas() * 76.0f + 52.0f));
    corpoBase = (GfxRect){ 560.0f, (1080.0f - h) * 0.5f, 800.0f, h };
  } else if (f10.camada == F10_CAM_CODIGO) {
    corpoBase = (GfxRect){ 610.0f, f10.lobbyAberto ? 290.0f : 269.0f, 700.0f, f10.lobbyAberto ? 470.0f : 512.0f };
  } else {
    corpoBase = (GfxRect){ 610.0f, 360.0f, 700.0f, 340.0f };
  }
  if (noPlayer()) {
    PlrIlhaPedido p = { 0 };
    p.w = corpoBase.w;
    p.h = corpoBase.h;
    p.corpo = desenharCorpo;
    p.u = (void *)(intptr_t)f10.camada;
    p.texto = i18n("Assistir Juntos");
    p.video = 1;
    plrilha_pedir(&p);
  } else {
    ilha_corpo(corpoBase.w, corpoBase.h + NV_ILHA_H_ABERTA, desenharCorpo, (void *)(intptr_t)f10.camada);
  }
}

void juntosui_atualizar(Uint32 agora) {
  Uint32 delta;
  float dt;
  uint64_t agoraMs;
  const JsMotor *sala;
  int salaAtiva, playerAtivo, emCinema = f10.cinemaAtivo;

  f10GarantirInit();
  delta = relogioIniciado ? (Uint32)(agora - ultimoQuadro) : 0u;
  dt = relogioIniciado ? fminf((float)delta / 1000.0f, 0.05f) : 0.0f;
  if (!relogioIniciado) {
    f10RelogioMs = nv_ticks64();
    relogioIniciado = 1;
  } else {
    f10RelogioMs += (uint64_t)delta;
  }
  ultimoQuadro = agora;
  agoraUlt = agora;
  f10.agoraTick32 = agora;
  agoraMs = f10RelogioMs;

  if (juntos_ativo() && !juntos_no_player()) {
    f10_sala_fechar(&f10);
    f10_player_fechar(&f10);
    f10.escolhendoFilme = 0;
    qrPendente = 0;
  }
  f10SincronizarMetaCtx();

  // F09: encerra pedido de entrada vencido apos 30 s.
  if (f10.camada == F10_CAM_PEDIDO && SDL_TICKS_PASSED(agora, pedidoAte)) {
    responderPedido(0);
  }

  if (!juntos_ativo() &&
      (f10.camada == F10_CAM_SALA || f10.camada == F10_CAM_REACOES || f10.camada == F10_CAM_SAIR ||
       f10.camada == F10_CAM_PEDIDO || f10.camada == F10_CAM_FONTES || f10.camada == F10_CAM_PAINEL ||
       f10.camada == F10_CAM_AJUSTES || f10.camada == F10_CAM_SAIR_ENTRAR ||
       f10.camada == F10_CAM_PAUSA_PEDIDA || f10.camada == F10_CAM_CONTAGEM)) {
    f10.camada = F10_CAM_NADA;
    f10.camadaVisual = F10_CAM_NADA;
    f10.lobbyAberto = 0;
  }

  if (!noPlayer() && (f10.camada == F10_CAM_REACOES || f10.camada == F10_CAM_PAINEL ||
                      f10.camada == F10_CAM_ESCREVER || f10.camada == F10_CAM_VOLTAR ||
                      f10.camada == F10_CAM_PAUSA_PEDIDA)) {
    f10.camada = F10_CAM_NADA;
    f10.camadaVisual = F10_CAM_NADA;
  }

  if (f10.camada == F10_CAM_PAINEL && central_aberta()) {
    (void)f10_surf_close(&f10.surfPainel, agoraMs, hostReduzido(NULL));
    f10.camada = F10_CAM_NADA;
  }

  sala = juntos_motor();
  if (qrPendente && sala && sala->conectado) {
    qrPendente = 0;
    juntos_pedir_celular();
  }

  // Atualiza Trilha A (Sala / Contagem / Cinema / D-01 T39 / Convite sobre player)
  salaAtiva = f10.lobbyAberto || f10.countdown.active || f10.cinemaAtivo || f10.conviteSobrePlayer ||
              f10.surfSala.active || f10.surfAjustes.active || f10.surfConvite.active ||
              f10.surfFontes.active || f10.t39Ativo || f10.surfT39.active;
  if (salaAtiva) {
    f10_sala_atualizar(&f10, sala, agoraMs, dt);
    if (f10.conviteSobrePlayer && !f10.mostrarConvite && !f10.surfConvite.active) {
      f10.conviteSobrePlayer = 0;
    }
  }

  // Atualiza Trilha B (Player P-01..P-23) quando fora do lobby/contagem/cinema
  playerAtivo = !f10.lobbyAberto && !f10.countdown.active && !f10.cinemaAtivo &&
                (noPlayer() || f10.surfPainel.active || f10.surfRegua.active ||
                 f10.surfPergunta.active || f10.surfIlha.active || f10.surfTrava.active ||
                 f10.camada == F10_CAM_TRAVA ||
                 juntos_trava_bloqueado(NULL, 0u, NULL, NULL, NULL, 0u));
  if (playerAtivo) {
    f10_player_atualizar(&f10, sala, agoraMs, dt);
  }

  if (juntos_no_player() && !f10.plateia) {
    stream_folha_sala_h = f10_streams_sala_bloco_h;
    stream_folha_sala_desenhar = f10_streams_sala_bloco_desenhar;
  }

  if (f10.camada == F10_CAM_FOLHA) {
    float alvoScroll = fmaxf(0.0f, 48.0f + 40.0f + 72.0f + 48.0f + (float)(foco + 1) * 76.0f + 24.0f - corpoAltura(948.0f));
    folhaScroll = anim_mola2(&folhaVel, folhaScroll, alvoScroll, dt, NV_MOLA2_SCROLL);
  } else {
    folhaScroll = folhaVel = 0.0f;
  }

  if (f10.plateia) plAtualizar(dt, emCinema);
  if (!f10.plateia || !plPedir()) pedirCorpo();

  if (!juntos_no_player() && juntos_ativo() && sala) {
    IlhaCartao c = { 0 };
    const JsMembro *host = NULL;
    int i;
    snprintf(c.chave, sizeof c.chave, "juntos:active:%s", juntos_id());
    // Na TV o cartao e do TITULO, com quem abriu a sala na linha (Y3eKNA).
    int tv = layout_tv_ativo() && juntos_titulo()[0];
    snprintf(c.titulo, sizeof c.titulo, "%s", tv ? juntos_titulo() : i18n("Assistir Juntos em andamento"));
    for (i = 0; i < sala->sala.n; i++) {
      if (sala->sala.m[i].anf) { host = &sala->sala.m[i]; break; }
    }
    snprintf(c.pessoa, sizeof c.pessoa, "%s · %s", host ? host->nome : "", tv ? i18n("Assistir Juntos") : juntos_titulo());
    snprintf(c.poster, sizeof c.poster, "%s", sala->sala.poster);
    { const CatItem *ci = f10s_item_sala(sala);      // a arte deitada, para o cartao
      if (ci && ci->backdrop[0]) snprintf(c.arte, sizeof c.arte, "%s", ci->backdrop); }
    c.progresso = -1;
    ilha_cartao(ILHA_JUNTOS, &c);
  } else {
    ilha_cartao(ILHA_JUNTOS, NULL);
  }
}

// --- ponteiro e desenho das folhas pre-sala (FOLHA / CODIGO / PEDIDO F09) ----------------------
static void pontSemAcao(int a, int b) { (void)a; (void)b; }
static void pontAlvo(GfxRect r, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  ponteiro_alvo(r.x + origemX, r.y + origemY, r.w, r.h, focar, ativar, a, b);
}
static void pontAlvoFaixa(GfxRect r, float y0, float y1, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  ponteiro_alvo_faixa(r.x + origemX, r.y + origemY, r.w, r.h, y0 + origemY, y1 + origemY, focar, ativar, a, b);
}
static void pontFocarGenerico(int a, int b) { (void)b; foco = a; }
static void pontFocarFolha(int a, int b) { (void)b; if (f10.camada == F10_CAM_FOLHA && a >= 0 && a < folhaLinhas()) foco = a; }
static void pontAtivarFolha(int a, int b) {
  (void)b;
  if (f10.camada != F10_CAM_FOLHA || a < 0 || a >= folhaLinhas()) return;
  foco = a;
  if (a < f10.nAmigos) f10.amigos[a].marcado = !f10.amigos[a].marcado;
  else if (a == f10.nAmigos) soEu = !soEu;
  else if (a == f10.nAmigos + 1) abrirSalaDaFolha();
  else { origemCodigo = CODIGO_FOLHA; f10.camada = F10_CAM_CODIGO; f10.camadaVisual = F10_CAM_CODIGO; codPos = 0; }
}
static void pontFecharFolha(int a, int b) { (void)a; (void)b; if (f10.camada == F10_CAM_FOLHA) { f10.camada = F10_CAM_NADA; f10.camadaVisual = F10_CAM_NADA; } }
static void pontVoltarCodigo(int a, int b) {
  (void)a; (void)b;
  if (f10.camada != F10_CAM_CODIGO) return;
  if (f10.lobbyAberto) juntosui_sala_abriu();
  else if (origemCodigo == CODIGO_FOLHA) { f10.camada = F10_CAM_FOLHA; f10.camadaVisual = F10_CAM_FOLHA; }
  else { f10.camada = F10_CAM_NADA; f10.camadaVisual = F10_CAM_NADA; }
}
static void pontFocarCodigo(int a, int b) {
  (void)b;
  if (f10.camada == F10_CAM_CODIGO && a >= 0 && a <= (f10.lobbyAberto ? 6 : 7)) codPos = a;
}
static void pontAtivarCodigo(int a, int b) {
  (void)b;
  if (f10.camada != F10_CAM_CODIGO || a < 0 || a >= 6) return;
  if (codPos == a) {
    const char *p = strchr(COD_ALFA, cod[codPos]);
    int i = p ? (int)(p - COD_ALFA) : 0;
    cod[codPos] = COD_ALFA[(i + 1) % 32];
  } else codPos = a;
}
static void pontEntrarCodigo(int a, int b) {
  (void)a; (void)b;
  if (f10.camada != F10_CAM_CODIGO) return;
  juntos_entrar_codigo(cod);
  f10.camada = F10_CAM_NADA;
  f10.camadaVisual = F10_CAM_NADA;
}
static void pontEscolherGrupo(int a, int b) {
  (void)a; (void)b;
  if (f10.camada != F10_CAM_CODIGO || f10.lobbyAberto) return;
  f10.pediuGrupo = 1;
  f10.camada = F10_CAM_NADA;
  f10.camadaVisual = F10_CAM_NADA;
}
static void pontAtivarPedido(int a, int b) {
  (void)b;
  if (f10.camada == F10_CAM_PEDIDO) responderPedido(a == 0);
}

static void desenharFolha(void) {
  float h = corpoAltura(fminf(948.0f, 48.0f + 40.0f + 72.0f + 48.0f + (float)folhaLinhas() * 76.0f + 52.0f));
  GfxRect r = { 560.0f, (1080.0f - h) * 0.5f, 800.0f, h };
  float y = r.y + 48.0f, clipY0, clipY1;
  int i;
  if (f10.camada == F10_CAM_FOLHA) {
    ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, pontFecharFolha, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  textoTok(TXT_CAPTION, i18n("Assistir Juntos"), r.x + 48.0f, y, NV_C_GLASS_FG_66, 1.0f, 0.0f);
  y += 40.0f;
  textoTok(TXT_ILHA_TITULO, folhaTitulo, r.x + 48.0f, y, NV_C_GLASS_FG, 1.0f, r.w - 96.0f);
  y += 72.0f;
  textoTok(TXT_ILHA_CORPO,
           f10.nAmigos ? i18n("Quem vai assistir com você")
                       : i18n("Nenhum amigo ainda. Quem tiver o código entra pedindo."),
           r.x + 48.0f, y, NV_C_GLASS_FG_88, 1.0f, r.w - 96.0f);
  y += 48.0f;
  clipY0 = y;
  clipY1 = r.y + r.h - 32.0f;
  {
    GfxRecorteAnt fora = gfx_recorte_dentro(r.x, y, r.w, r.y + r.h - 32.0f - y);
    y -= folhaScroll;
    for (i = 0; i < folhaLinhas(); i++) {
      GfxRect l = { r.x + 32.0f, y, r.w - 64.0f, 64.0f };
      static char dono;
      float f = foco_vivo(&dono, i, f10.camada == F10_CAM_FOLHA && foco == i);
      if (f10.camada == F10_CAM_FOLHA)
        pontAlvoFaixa(l, clipY0, clipY1, pontFocarFolha, pontAtivarFolha, i, 0);
      if (i < f10.nAmigos) {
        plrui_linha_foco(l, T21_R_ROW, f);
        rec_avatar((GfxRect){ l.x + 16.0f, l.y + 10.0f, 44.0f, 44.0f },
                   f10.amigos[i].av, f10.amigos[i].nome, f10.amigos[i].id, 1.0f);
        textoTok(TXT_ILHA_NOME, f10.amigos[i].nome, l.x + 76.0f, l.y + 16.0f, NV_C_GLASS_FG, 1.0f, l.w - 160.0f);
        gfx_icone((GfxRect){ l.x + l.w - 56.0f, l.y + 16.0f, 32.0f, 32.0f },
                  f10.amigos[i].marcado ? "aj_circle-check" : "aj_circle-dot",
                  GFX_TOK_RGB(NV_C_GLASS_FG), f10.amigos[i].marcado ? 1.0f : 0.35f);
      } else if (i == f10.nAmigos) {
        int c = botao_superficie(l, f, 1.0f);
        gfx_icone((GfxRect){ l.x + 18.0f, l.y + 16.0f, 32.0f, 32.0f }, "aj_users",
                  (float)c / 255.0f, (float)c / 255.0f, (float)c / 255.0f, 1.0f);
        textoTok(TXT_ILHA_NOME, soEu ? i18n("Só eu controlo") : i18n("Todos controlam"),
                 l.x + 76.0f, l.y + 16.0f, f > 0.5f ? NV_C_FOCUS_ROW_INK : NV_C_GLASS_FG, 1.0f, l.w - 100.0f);
      } else {
        botao_pilula(l, i == f10.nAmigos + 1 ? i18n("Abrir sala") : i18n("Entrar com código"),
                     i == f10.nAmigos + 1 ? "aj_play" : "aj_key-round", f, i == f10.nAmigos + 1, 1, 1.0f);
      }
      y += 76.0f;
      if (i == f10.nAmigos) y += 12.0f;
    }
    gfx_recorte_voltar(fora);
  }
}

// S-37 (CkF9e / srehA). Os alvos seguem as caixas medidas com o idioma
// ativo. A mesma seleção governa o controle, o ponteiro e a tinta do texto.
static int codigoComAlvos;   // 0 na saida: a pagina so se desfaz

static float focoCodigo(int pos) {
  static char dono;
  return foco_vivo(&dono, pos, codPos == pos);
}

static unsigned superficieCodigo(GfxRect r, float raio, int pos, unsigned repouso) {
  const float f = focoCodigo(pos);
  if (f < 1.f) corTok(r, raio, repouso, 1.f);
  if (f > 0.f) {
    float cr, cg, cb;
    ajustes_acento(&cr, &cg, &cb);
    gfx_cor(r, raio, cr, cg, cb, f);
  }
  return f10_meio(NV_C_GLASS_FG, (ajustes_tinta_sobre_acento() << 8) | 255u, f);
}

static void botaoCodigo(float x, float y, float w, int pos, const char *rotulo) {
  float f = focoCodigo(pos);
  float largura = fminf(w, anim_mistura(pessoas_botao_largura(rotulo, "aj_users", 0.f),
                                        pessoas_botao_largura(rotulo, "aj_users", 1.f), f));
  GfxRect botao = {x, y, largura, NV_PESSOAS_CONTROLE_H};
  if (codigoComAlvos) pontAlvo(botao, pontFocarCodigo, pos == 6 ? pontEntrarCodigo : pontEscolherGrupo, pos, 0);
  pessoas_botao(botao, rotulo, "aj_users", f, 1.f);
}

static void desenharCodigoTela(int comAlvos) {
  const float margem = MODAL21_FOLHA_MARGEM, bloco = NV_SP_BLOCKS;
  const float teclaW = 2 * NV_SP_COLUMNS, teclaH = 110.f; // tecla do código no Pencil
  const float cabecalho = 184.f / gfx_escala_txt(), legendaH = 19.f, linhaH = 29.f;
  const float largura = MODAL21_FOLHA_LISTA_W - margem * 2;
  const char *ajuda = i18n("Peça o código a quem abriu a sala.");
  float ajudaH = linhaH * (txt_largura(NV_PE_FONTE(BODY), ajuda) > largura ? 2 : 1);
  int vidro = ajustes_vidro();
  GfxRect painel = {2 * NV_SP_TV_SAFE / gfx_escala_txt(), cabecalho, MODAL21_FOLHA_LISTA_W,
                    2 * margem + legendaH + ajudaH + 3 * bloco + teclaH +
                    2 * NV_PESSOAS_CONTROLE_H + MODAL21_BOTAO_GAP};
  float x = painel.x + margem, y = painel.y + margem;
  origemX = origemY = 0;
  codigoComAlvos = comAlvos;
  if (comAlvos) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_VTELA_W, NV_VTELA_H, NULL, pontVoltarCodigo, 0, 0);
    pontAlvo(painel, NULL, pontSemAcao, 0, 0);
  }
  TxtLinha titulo = f10s_medir_tok(TXT_VOD_40B, i18n("Assistir Juntos"), NV_C_GLASS_FG, painel.w);
  txt_desenhar_alpha(titulo, painel.x, (cabecalho - MODAL21_BOTAO_GAP - titulo.h) * .5f, 1.f);
  corTok(painel, NV_R_ISLAND / painel.h, vidro ? NV_C_GLASS_INFO : NV_C_SOLID_INFO, 1.f);
  textoTok(NV_PE_FONTE(CAPTION), i18n("Código da sala"), x, y, NV_C_GLASS_FG_66, 1.f, largura);
  y += legendaH + bloco;
  txt_bloco_corta(NV_PE_FONTE(BODY), ajuda, GFX_TOK_BYTES(NV_C_GLASS_FG_66),
                  x, y, largura, linhaH, GFX_TOK_A(NV_C_GLASS_FG_66), 2);
  y += ajudaH + bloco;
  for (int i = 0; i < 6; i++) {
    float coluna = i * (teclaW + NV_SP_BUTTONS) + (i >= 3 ? NV_SP_FLOW00_COMPACT : 0);
    GfxRect tecla = {x + coluna, y, teclaW, teclaH};
    if (comAlvos) pontAlvo(tecla, pontFocarCodigo, pontAtivarCodigo, i, 0);
    unsigned tinta = superficieCodigo(tecla, NV_R_TILE / tecla.h, i, vidro ? NV_C_GLASS_KEY : NV_C_SOLID_KEY);
    char letra[2] = { cod[i], 0 };
    TxtLinha linha = f10s_medir_tok(NV_PE_FONTE(TITLE), letra, 0xffffffffu, tecla.w);
    f10s_linha_vivo(linha, tecla.x + (tecla.w - linha.w) * .5f, y + (tecla.h - linha.h) * .5f, tinta, 1.f);
  }
  y += teclaH + bloco;
  botaoCodigo(x, y, largura, 6, i18n("Entrar na sala"));
  botaoCodigo(x, y + NV_PESSOAS_CONTROLE_H + MODAL21_BOTAO_GAP, largura, 7, i18n("Escolher em grupo"));
}

static void desenharCodigo(void) {
  float ch = f10.lobbyAberto ? 470.0f : 512.0f;
  float cy = f10.lobbyAberto ? 290.0f : 269.0f;
  GfxRect r = { 610.0f, cy, 700.0f, ch };
  int i;
  if (f10.camada == F10_CAM_CODIGO) {
    ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, pontVoltarCodigo, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
  }
  textoTok(TXT_CAPTION, i18n("Código da sala"), r.x + 48.0f, r.y + 48.0f, NV_C_GLASS_FG_66, 1.0f, 0.0f);
  txt_bloco_corta(TXT_ILHA_CORPO, i18n("Peça o código a quem abriu a sala. CIMA e BAIXO trocam a letra."),
                  GFX_TOK_BYTES(NV_C_GLASS_FG_88), r.x + 48.0f, r.y + 92.0f, r.w - 96.0f, 34.0f, 1.0f, 2);
  for (i = 0; i < 6; i++) {
    GfxRect c = { r.x + 64.0f + (float)i * 98.0f + (i >= 3 ? 20.0f : 0.0f), r.y + 190.0f, 80.0f, 110.0f };
    char s[2] = { cod[i], 0 };
    float f = focoCodigo(i);
    int tinta;
    TxtLinha l;
    if (f10.camada == F10_CAM_CODIGO) pontAlvo(c, pontFocarCodigo, pontAtivarCodigo, i, 0);
    tinta = botao_superficie(c, f, 1.0f);
    l = txt_linha(TXT_ILHA_TITULO, s, tinta, tinta, tinta, 255);
    txt_desenhar_alpha(l, c.x + (c.w - (float)l.w) * 0.5f, c.y + (c.h - (float)l.h) * 0.5f, 1.0f);
  }
  {
    GfxRect btn = { r.x + 48.0f, r.y + 360.0f, r.w - 96.0f, BOTAO_H_SECUNDARIO };
    if (f10.camada == F10_CAM_CODIGO) pontAlvo(btn, pontFocarCodigo, pontEntrarCodigo, 6, 0);
    botao_pilula(btn, i18n("Entrar na sala"), "aj_users", focoCodigo(6), 1, 0, 1.0f);
  }
  if (!f10.lobbyAberto) {
    GfxRect btnGrp = { r.x + 48.0f, r.y + 430.0f, r.w - 96.0f, BOTAO_H_SECUNDARIO };
    if (f10.camada == F10_CAM_CODIGO) pontAlvo(btnGrp, pontFocarCodigo, pontEscolherGrupo, 7, 0);
    botao_pilula(btnGrp, i18n("Escolher em grupo"), "aj_users", focoCodigo(7), 0, 0, 1.0f);
  }
}

static void desenharPedido(void) {
  static char focoPedido;
  GfxRect r = { 610.0f, 360.0f, 700.0f, 340.0f };
  const char *b0 = i18n("Deixar entrar");
  const char *b1 = i18n("Recusar");
  float w0 = botao_largura(b0, NULL, 1), w1 = botao_largura(b1, NULL, 0);
  GfxRect rb0 = { r.x + 48.0f, r.y + r.h - 48.0f - BOTAO_H_SECUNDARIO, w0, BOTAO_H_SECUNDARIO };
  GfxRect rb1 = { r.x + 48.0f + w0 + BOTAO_GAP, r.y + r.h - 48.0f - BOTAO_H_SECUNDARIO, w1, BOTAO_H_SECUNDARIO };
  if (f10.camada == F10_CAM_PEDIDO) {
    ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, pontSemAcao, 0, 0);
    pontAlvo(r, NULL, pontSemAcao, 0, 0);
    pontAlvo(rb0, pontFocarGenerico, pontAtivarPedido, 0, 0);
    pontAlvo(rb1, pontFocarGenerico, pontAtivarPedido, 1, 0);
  }
  rec_avatar((GfxRect){ r.x + 48.0f, r.y + 44.0f, 64.0f, 64.0f }, pedidoAv, pedidoNome, pedidoNome, 1.0f);
  textoTok(TXT_ILHA_TITULO, i18n("Quer entrar na sala"), r.x + 132.0f, r.y + 52.0f, NV_C_GLASS_FG, 1.0f, r.w - 180.0f);
  txt_bloco_corta(TXT_ILHA_CORPO, pedidoNome, GFX_TOK_BYTES(NV_C_GLASS_FG_88),
                  r.x + 48.0f, r.y + 136.0f, r.w - 96.0f, 34.0f, 1.0f, 3);
  botao_pilula(rb0, b0, NULL, foco_vivo(&focoPedido, 0, foco == 0), 1, 0, 1.0f);
  botao_pilula(rb1, b1, NULL, foco_vivo(&focoPedido, 1, foco == 1), 0, 0, 1.0f);
}

#include "juntosplateia.inc"

static void desenharCorpo(GfxRect c, float a, void *u) {
  F10Camada visual;
  float opacidade;
  if (juntos_ativo() && !juntos_no_player()) return;
  visual = (F10Camada)(intptr_t)u;
  opacidade = gfx_opacidade_grupo;
  origemX = c.x - corpoBase.x;
  origemY = c.y + (noPlayer() ? 0.0f : NV_ILHA_H_ABERTA) - corpoBase.y;
  gfx_transformar(0.0f, 0.0f, 1.0f, origemX, origemY);
  gfx_opacidade_grupo *= a;
  corpoAlfaAtual = a;
  if (f10.camada == visual) ponteiro_camada();
  if (visual == F10_CAM_FOLHA) desenharFolha();
  else if (visual == F10_CAM_CODIGO) desenharCodigo();
  else if (visual == F10_CAM_PEDIDO) desenharPedido();
  else if (f10.plateia) plCorpo(visual, 1.0f);
  gfx_opacidade_grupo = opacidade;
  gfx_sem_transformar();
}

// A prancha no meio da tela virtual, mais (dx, dy): o canto da hora, a pagina do
// titulo e o pe tem ancora propria, e os literais seguem os de 1920x1080.
static void juntosOrigem(float dx, float dy) {
  origemX = f10.origemX = (NV_VTELA_W - 1920.0f) * 0.5f + dx;
  origemY = f10.origemY = (NV_VTELA_H - 1080.0f) * 0.5f + dy;
  gfx_transformar(960.0f, 540.0f, 1.0f, origemX, origemY);
}

// --- desenho principal unificado (Trilha A + Trilha B + D-01 T39) ------------------------------
static void desenharJuntos(Uint32 agora) {
  uint64_t agoraMs;
  const JsMotor *m;
  float esc;
  int salaVis, playerVis, pedidoVis;

  f10GarantirInit();
  f10SincronizarMetaCtx();
  if (agora) f10.agoraTick32 = agora;
  agoraMs = relogioIniciado ? f10RelogioMs : nv_ticks64();
  m = juntos_motor();

  if (juntos_ativo() && !juntos_no_player() && !f10.t39Ativo && !f10.surfT39.active) return;
  if (f10.camada == F10_CAM_PAINEL && central_aberta()) return;

  if (juntosui_codigo_tela()) return;

  pedidoVis = (f10.camada == F10_CAM_PEDIDO);
  int emSalaCheia = !f10.escolhendoFilme && (f10.lobbyAberto || f10.countdown.active || f10.cinemaAtivo);
  salaVis = !f10.escolhendoFilme &&
            (emSalaCheia || f10.conviteSobrePlayer ||
             f10.surfSala.active || f10.surfAjustes.active || f10.surfConvite.active);
  playerVis = !emSalaCheia && !f10.escolhendoFilme &&
              !(playerOpcoesAbertaSegura() && f10.camada == F10_CAM_NADA) &&
              (noPlayer() || f10.surfPainel.active || f10.surfRegua.active ||
               f10.surfPergunta.active || f10.surfIlha.active ||
               ((f10.surfTrava.active || f10.camada == F10_CAM_TRAVA) && !travaAbertaSegura()));

  if (!salaVis && !playerVis && !pedidoVis && !f10.t39Ativo && !f10.surfT39.active && f10.camada != F10_CAM_RESUMO) return;

  esc = gfx_escala_entrar();
  f10.margem = 1.0f / gfx_escala_txt() - 1.0f;
  f10.sobraX = NV_VTELA_W * (1.0f - gfx_escala_txt()) * 0.5f;
  f10.sobraY = NV_VTELA_H * (1.0f - gfx_escala_txt()) * 0.5f;
  f10.cantoX = f10.sobraX - 48.0f * f10.margem;
  f10.cantoY = REL_TOPO * f10.margem - f10.sobraY;
  juntosOrigem(0.0f, 0.0f);

  if (f10.camada == F10_CAM_RESUMO) plDesenharResumo();
  if (playerVis) {
    if (!plUsaIlha() && (f10.camada == F10_CAM_REACOES || f10.camada == F10_CAM_PAINEL ||
        f10.camada == F10_CAM_SAIR || f10.camada == F10_CAM_PAUSA_PEDIDA ||
        f10.camada == F10_CAM_TRAVA)) {
      ponteiro_camada();
      ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, pontSemAcao, 0, 0);
    }
    if (f10.plateia && !f10.conviteSobrePlayer && f10.camada != F10_CAM_TRAVA) {
      plDesenharCue();
      if (f10.camada != F10_CAM_PAINEL && f10.camada != F10_CAM_VOLTAR) plDesenharFalas();
    }
    f10_player_desenhar(&f10, m, agoraMs);
  }

  if (salaVis) {
    if (f10.camada == F10_CAM_SALA || f10.camada == F10_CAM_AJUSTES ||
        f10.camada == F10_CAM_SAIR_ENTRAR || f10.camada == F10_CAM_CONTAGEM ||
        (emSalaCheia && f10.camada == F10_CAM_SAIR)) {
      ponteiro_camada();
      ponteiro_alvo(0.0f, 0.0f, NV_VTELA_W, NV_VTELA_H, NULL, pontSemAcao, 0, 0);
    }
    f10_sala_desenhar(&f10, m, agoraMs);
  }

  // D-01 (T39): passivo sobre TELA_DETALHE, sem consumir setas nem OK.
  if (!emSalaCheia && (f10.t39Ativo || f10.surfT39.active)) {
    f10_sala_desenhar_t39(&f10, agoraMs);
  }

  // Codex P1-4: Pedido F09 (CAMADA_PEDIDO) sempre composto na camada frontal acima de Sala/Player,
  // independente da supressao de plrilha ou aviso N05.
  if (pedidoVis) {
    int vid = hostVidro(NULL);
    GfxRect tela = { -origemX, -origemY, NV_VTELA_W, NV_VTELA_H };
    GfxRect modalR = { 610.0f, 360.0f, 700.0f, 340.0f };
    corTok(tela, 0.0f, vid ? NV_C_VEU_PERGUNTA_VIDRO : NV_C_VEU_TELA_SOLIDO, 1.0f);
    f10s_desenhar_superficie(modalR, NV_R_ISLAND, vid, NV_C_SOLID_SHEET_BG, 1.0f, 1);
    ponteiro_camada();
    desenharPedido();
  }

  gfx_sem_transformar();
  gfx_escala_sair(esc);
  plTecladoFolhaDesenhar();
  if (plTecladoMeu && !teclado_folha()) teclado_desenhar(agora);
}

// --- NV_SHOT_HOOKS para suites de contratos e capturas headless 1920x1080 ----------------------
#ifdef NV_SHOT_HOOKS
void juntosui_shot_osd(int sim) { shotOsd = sim; }
float juntosui_shot_cinema(void) { return f10.cinemaAtivo ? 1.0f : -1.0f; }
const char *juntosui_shot_ilha(void) { return f10.ilhaTexto; }
void juntosui_shot_player(int sim) { shotPlayer = sim; }
float juntosui_shot_corpo_alfa(void) { return corpoAlfaAtual; }

void juntosui_shot_folha(int idx, const char *const *nomes, int n) {
  int i;
  f10GarantirInit();
  folhaIdx = idx;
  f10.nAmigos = 0;
  shotAmigosLock = 1;
  snprintf(folhaTitulo, sizeof folhaTitulo, "Ruptura");
  for (i = 0; i < n && i < FOLHA_AMIGOS; i++) {
    snprintf(f10.amigos[i].id, sizeof f10.amigos[0].id, "nuvio:%d", i);
    snprintf(f10.amigos[i].nome, sizeof f10.amigos[0].nome, "%s", nomes[i]);
    f10.amigos[i].av[0] = '\0';
    f10.amigos[i].marcado = (i == 0);
    f10.nAmigos++;
  }
  f10.camada = F10_CAM_FOLHA;
  f10.camadaVisual = F10_CAM_FOLHA;
  foco = 1;
}

void juntosui_shot_amigos(const char *const *nomes, int n) {
  F10Camada c = f10.camada;
  int f = foco;
  juntosui_shot_folha(folhaIdx, nomes, n);
  f10.camada = f10.camadaVisual = c;
  foco = f;
}
void juntosui_shot_amigo(int i, const char *id, const char *avatar) {
  if (i < 0 || i >= f10.nAmigos) return;
  snprintf(f10.amigos[i].id, sizeof f10.amigos[0].id, "%s", id ? id : "");
  snprintf(f10.amigos[i].av, sizeof f10.amigos[0].av, "%s", avatar ? avatar : "");
}

void juntosui_shot_bolhas(void) {
  uint64_t ag = f10AgoraMs();
  const JsMotor *m = juntos_motor();
  f10GarantirInit();
  f10p_chat_inserir(&f10, m, F10_MSG_REACTION, "nuvio:r", "jt_risada", NULL, ag, 60000u);
  f10p_chat_inserir(&f10, m, F10_MSG_PHRASE, "nuvio:f", NULL, i18n("Que cena!"), ag + 10u, 60000u);
  f10p_chat_inserir(&f10, m, F10_MSG_CHAT, "nuvio:r", NULL, "a pipoca acabou", ag + 20u, 60000u);
}

void juntosui_shot_camada(int c, int f) {
  f10GarantirInit();
  f10.camada = (F10Camada)c;
  f10.camadaVisual = (F10Camada)c;
  foco = f;
  corpoAlfaAtual = 0.0f;
  if (c == F10_CAM_AJUSTES) {
    juntosui_shot_ajustes(f >= 0 ? f : 0);
  } else if (c == F10_CAM_SAIR_ENTRAR) {
    juntosui_shot_pergunta_entrar(f >= 0 ? f : 0);
  } else if (c == F10_CAM_SALA && f < 0) {
    F10FocusItem items[F10S_MAX_ITEMS];
    int ns = 0, na = 0, tot;
    int32_t pref = F10_ACT_CONVIDAR;
    int target = (-f) - 1;
    tot = f10s_sala_build_items(&f10, juntos_motor(), items, &ns, &na, &pref);
    if (target >= 0 && target < tot) f10_focus_capture(&f10.focoSala, items, tot, target);
  }
}

float juntosui_shot_entrada(void) {
  if (f10.surfSala.active) return (float)f10.surfSala.last.g;
  if (f10.surfPainel.active) return (float)f10.surfPainel.last.g;
  return f10.camada != F10_CAM_NADA ? 1.0f : 0.0f;
}

float juntosui_shot_foco(int i) {
  if (i < 0) {
    int si = (-i) - 1;
    return (si >= 0 && si < F10_UI_SEATS_MAX) ? (float)f10.seatFocus[si] : 0.0f;
  }
  return juntosui_shot_foco_atual() == i ? 1.0f : 0.0f;
}

int juntosui_shot_foco_atual(void) { return f10.camada == F10_CAM_CODIGO ? codPos : foco; }
int juntosui_shot_camada_atual(void) { return (int)f10.camada; }
void juntosui_shot_arte(const char *caminho) { snprintf(shotArte, sizeof shotArte, "%s", caminho ? caminho : ""); }

void juntosui_shot_contagem(int n) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  if (n > 0) {
    f10s_iniciar_contagem(&f10, ag + (uint64_t)n * 1000u, ag);
    f10.countdown.last_digit = n;
    f10.cdEnterMs = ag > 400u ? ag - 400u : 0u;
  } else {
    f10_cd_reset(&f10.countdown);
    if (f10.camada == F10_CAM_CONTAGEM) {
      f10.camada = f10.lobbyAberto ? F10_CAM_SALA : F10_CAM_NADA;
      f10.camadaVisual = f10.camada;
    }
  }
}

uint64_t juntosui_shot_relogio(void) { return f10RelogioMs; }

void juntosui_shot_reset(void) {
  codPos = 0;
  origemCodigo = CODIGO_SALA;
  f10Iniciado = 0;
  f10GarantirInit();
  f10RelogioMs = nv_ticks64();
  ultimoQuadro = 0u;
  agoraUlt = 0u;
  relogioIniciado = 0;
  shotOsd = shotPlayer = 0;
  shotArte[0] = shotLogo[0] = shotMeta[0] = shotCinemaArte[0] = shotTmdb[0] = '\0';
  shotHora[0] = shotInicial[0] = shotCelNome[0] = '\0';
  memset(shotMembroDisp, 0, sizeof shotMembroDisp);
  shotT28 = shotT38 = 0;
  shotQrModo = -1;
  shotT39Ativo = 0;
  shotT39Prog = 0.0f;
  shotAmigosLock = 0;
  foco = focoSala = 0;
  f10.escolhendoFilme = 0;
  qrPendente = 0;
  pedidoId[0] = pedidoNome[0] = pedidoAv[0] = '\0';
  pedidoAte = 0u;
}

void juntosui_shot_hora(const char *hhmm) {
  snprintf(shotHora, sizeof shotHora, "%s", hhmm ? hhmm : "");
  snprintf(f10.shotHora, sizeof f10.shotHora, "%s", shotHora);
}
void juntosui_shot_perfil(const char *inicial) {
  snprintf(shotInicial, sizeof shotInicial, "%s", inicial ? inicial : "");
  snprintf(f10.shotInicial, sizeof f10.shotInicial, "%s", shotInicial);
}
void juntosui_shot_tmdb(const char *nota) { snprintf(shotTmdb, sizeof shotTmdb, "%s", nota ? nota : ""); }
void juntosui_shot_meta(const char *logoCaminho, const char *metaLinha) {
  snprintf(shotLogo, sizeof shotLogo, "%s", logoCaminho ? logoCaminho : "");
  snprintf(shotMeta, sizeof shotMeta, "%s", metaLinha ? metaLinha : "");
  snprintf(f10.shotMeta, sizeof f10.shotMeta, "%s", shotMeta);
}

void juntosui_shot_arte_fundo(int ligado) {
  f10GarantirInit();
  f10.arteFundoSolido = ligado ? 1 : 0;
  f10.artFade = f10_m14_at(ligado);
}

void juntosui_shot_t28(int modo) {
  f10GarantirInit();
  shotT28 = modo;
}

void juntosui_shot_t38(int modo) {
  f10GarantirInit();
  shotT38 = modo;
  f10.t38SemFonteLocal = modo >= 1;
  f10.t38NenhumaFonte = modo == 2;
}

void juntosui_shot_qr_estado(int modo, const char *nomeCelular) {
  f10GarantirInit();
  shotQrModo = modo;
  snprintf(shotCelNome, sizeof shotCelNome, "%s", nomeCelular ? nomeCelular : "");
  snprintf(f10.shotCelNome, sizeof f10.shotCelNome, "%s", shotCelNome);
  f10.forcarQr = (modo == 1) ? 2 : (modo == 0 ? 1 : 0);
}

void juntosui_shot_t39(int ativo, float progresso) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  shotT39Ativo = ativo;
  shotT39Prog = progresso;
  f10.t39Ativo = ativo ? 1 : 0;
  if (ativo) {
    f10.t39DesdeMs = ag > 400u ? ag - 400u : 0u;
    f10_surf_open(&f10.surfT39, f10.t39DesdeMs);
    (void)f10_surf_eval(&f10.surfT39, ag, hostReduzido(NULL));
  } else {
    f10_surf_reset(&f10.surfT39);
  }
}

void juntosui_shot_ajustes(int focoLinha) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  if (focoLinha < 0) {
    f10_surf_reset(&f10.surfAjustes);
    if (f10.camada == F10_CAM_AJUSTES) {
      f10.camada = F10_CAM_SALA;
      f10.camadaVisual = F10_CAM_SALA;
    }
    return;
  }
  f10s_abrir_ajustes(&f10, ag > 400u ? ag - 400u : 0u);
  (void)f10_surf_eval(&f10.surfAjustes, ag, hostReduzido(NULL));
  f10_open_guard_reset(&f10.navGuard);
  {
    F10FocusItem items[6];
    int n = f10s_ajustes_build_items(&f10, items);
    if (focoLinha >= 0 && focoLinha < n) f10_focus_capture(&f10.focoAjustes, items, n, focoLinha);
  }
}

void juntosui_shot_pergunta_entrar(int focoBtn) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  if (focoBtn < 0) {
    f10_surf_reset(&f10.surfPergunta);
    if (f10.camada == F10_CAM_SAIR_ENTRAR) {
      f10.camada = F10_CAM_AJUSTES;
      f10.camadaVisual = F10_CAM_AJUSTES;
    }
    return;
  }
  f10s_abrir_trocar_sala(&f10, ag > 400u ? ag - 400u : 0u);
  f10.focoPergunta = focoBtn;
  (void)f10_surf_eval(&f10.surfPergunta, ag, hostReduzido(NULL));
  f10_open_guard_reset(&f10.navGuard);
}

void juntosui_shot_cinema_frame(const char *caminho) {
  snprintf(shotCinemaArte, sizeof shotCinemaArte, "%s", caminho ? caminho : "");
}

void juntosui_shot_membro_disp(int idx, const char *disp) {
  if (idx >= 0 && idx < 5) snprintf(shotMembroDisp[idx], sizeof shotMembroDisp[0], "%s", disp ? disp : "");
}

int juntosui_shot_arte_fundo_atual(void) { return f10.arteFundoSolido; }
int juntosui_shot_t28b_ativo(void) { return shotT28 == 2 || juntos_conexao_caiu(); }
int juntosui_shot_conv_modo_atual(void) {
  f10GarantirInit();
  return f10s_conv_modo(&f10, f10AgoraMs());
}
int juntosui_shot_foco_conv_atual(void) {
  if (f10.plateia) return focoConv;
  F10FocusItem items[F10S_MAX_ITEMS];
  int32_t pref = F10_ACT_NONE;
  int n;
  f10GarantirInit();
  n = f10s_convite_build_items(&f10, juntos_motor(), f10AgoraMs(), items, &pref);
  return f10_focus_resolve(items, n, &f10.focoConvite, pref);
}
int juntosui_shot_ilha_aviso_tipo(void) {
  if (f10.ilhaAvisoAtual != F10_AVISO_NENHUM) return (int)f10.ilhaAvisoAtual;
  if (f10s_t28b()) return (int)F10_AVISO_CAIU;
  if (f10s_t28a()) return (int)F10_AVISO_RECONECTANDO;
  if (f10.t38NenhumaFonte || f10.t38SemFonteLocal) return (int)F10_AVISO_SEM_FONTE;
  return 0;
}

static void f10ShotModoPlayer(void) {
  f10.lobbyAberto = 0;
  f10.countdown.active = 0;
  f10.cinemaAtivo = 0;
  f10.mostrarConvite = 0;
  f10.conviteSobrePlayer = 0;
  f10_surf_reset(&f10.surfSala);
  f10_surf_reset(&f10.surfAjustes);
  f10_surf_reset(&f10.surfConvite);
  f10_surf_reset(&f10.surfFontes);
  f10.t39Ativo = 0;
  f10_surf_reset(&f10.surfT39);
}

void juntosui_shot_abrir_painel(int modoQueda) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  f10ShotModoPlayer();
  (void)f10_player_abrir_painel(&f10, ag > 400u ? ag - 400u : 0u, modoQueda);
  (void)f10_surf_eval(&f10.surfPainel, ag, hostReduzido(NULL));
  f10_open_guard_reset(&f10.navGuard);
}

void juntosui_shot_abrir_regua(int focoItem) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  f10ShotModoPlayer();
  (void)f10_player_abrir_regua(&f10, ag > 400u ? ag - 400u : 0u);
  f10.focoRegua = focoItem >= 0 ? focoItem : 0;
  (void)f10_surf_eval(&f10.surfRegua, ag, hostReduzido(NULL));
  f10_open_guard_reset(&f10.navGuard);
}

void juntosui_shot_pausa_pedida(const char *quemId, const char *quemNome) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  f10ShotModoPlayer();
  f10_player_perguntar_pausa(&f10, quemId, quemNome, "", ag > 400u ? ag - 400u : 0u);
  (void)f10_surf_eval(&f10.surfPergunta, ag, hostReduzido(NULL));
  f10_open_guard_reset(&f10.navGuard);
}

void juntosui_shot_anel_pressao(int ativo, Uint32 decorridoMs) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  f10ShotModoPlayer();
  f10.camada = F10_CAM_NADA;
  f10.camadaVisual = F10_CAM_NADA;
  if (ativo) {
    f10.okPress.active = 1;
    f10.okPress.down = ag >= (uint64_t)decorridoMs ? (ag - (uint64_t)decorridoMs) : 0u;
  } else {
    f10_press_cancel(&f10.okPress);
  }
}

void juntosui_shot_ilha_aviso(int tipo, const char *rostoNome, const char *texto, int prazoS) {
  uint64_t ag;
  const char *ic = "aj_users";
  f10GarantirInit();
  ag = f10AgoraMs();
  f10ShotModoPlayer();
  f10.camada = F10_CAM_NADA;
  f10.camadaVisual = F10_CAM_NADA;
  if (tipo == 0) {
    f10.ilhaAvisoAtual = F10_AVISO_NENHUM;
    f10_surf_reset(&f10.surfIlha);
    f10_island_reset(&f10.island);
    return;
  }
  if (tipo == (int)F10_AVISO_N05_ESPERA) {
    ic = "aj_clock";
    f10_n05_start(&f10.island, ag, prazoS > 0 ? prazoS : 18, "nuvio:1", rostoNome ? rostoNome : "Rafa");
  } else if (tipo == (int)F10_AVISO_N02_CONTROLE) {
    ic = "aj_crown";
    f10_n02_start(&f10.island, ag, prazoS > 0 ? prazoS : 15, rostoNome ? rostoNome : "Rafa", "nuvio:eu", 1);
  } else if (tipo == (int)F10_AVISO_N02_POSSE) {
    ic = "aj_crown";
    f10_n02_confirm_ownership(&f10.island, 1);
    f10_toast_start(&f10.island, ag, 4000u, "n02_posse");
  } else {
    f10_toast_start(&f10.island, ag, 4000u, "shot");
  }
  f10p_ilha_trocar(&f10, (F10IlhaAvisoTipo)tipo, ic, "", rostoNome ? rostoNome : "", texto ? texto : "",
                   ag > 400u ? ag - 400u : 0u);
  (void)f10_surf_eval(&f10.surfIlha, ag, hostReduzido(NULL));
}

void juntosui_shot_trava_abrir(void) {
  uint64_t ag;
  f10GarantirInit();
  ag = f10AgoraMs();
  f10ShotModoPlayer();
  f10.camada = F10_CAM_TRAVA;
  f10.camadaVisual = F10_CAM_TRAVA;
  f10.focoTrava = 0;
  f10_surf_open(&f10.surfTrava, ag > 400u ? ag - 400u : 0u);
  (void)f10_surf_eval(&f10.surfTrava, ag, hostReduzido(NULL));
  f10_open_guard_reset(&f10.navGuard);
}
#endif

// A entrada por codigo e uma pagina: ela se funde por cima da tela de onde veio e
// se desfaz do mesmo jeito, mais depressa, com o que veio depois ja por baixo.
void juntosui_desenhar(Uint32 agora) {
  static float vis;
  static unsigned quadro;
  const int aberta = juntosui_codigo_tela();
  desenharJuntos(agora);
  if (anim_dt_quadro <= 0.0f || anim_quadro_id - quadro > FOCO_VIVO_VAO) vis = 0.0f;
  if (quadro != anim_quadro_id || anim_dt_quadro <= 0.0f) {
    const float ms = anim_politica_reduzida ? (float)NV_MOTION_FADE_REDUCED_MS
                   : (float)NV_MOTION_SETTINGS_SCENE_MS * (aberta ? 1.0f : 0.7f);
    const float passo = fminf(anim_dt_quadro, 0.05f) * 1000.0f / ms;
    vis = anim_dt_quadro <= 0.0f ? (float)aberta : anim_clamp(vis + (aberta ? passo : -passo), 0.0f, 1.0f);
  }
  quadro = anim_quadro_id;
  if (vis <= 0.0f) return;
  {
    const float grupo = gfx_opacidade_grupo, a = anim_suave(vis);
    float esc;
    f07_social_fundo(a);
    esc = gfx_escala_entrar();
    gfx_opacidade_grupo *= a;
    desenharCodigoTela(aberta);
    gfx_opacidade_grupo = grupo;
    gfx_escala_sair(esc);
  }
}

// Quem esta segurando a sala agora (Opcoes do player: "Comecar sem ..."). NULL = ninguem.
const char *juntosui_segurando(void) {
  static char nome[64];
  uint64_t falta = 0;
  char id[JSP_ID];
  if (!juntos_no_player() || !juntos_n05_estado(nv_ticks64(), &falta, id, sizeof id, nome, sizeof nome)) return NULL;
  return nome[0] ? nome : "?";
}
