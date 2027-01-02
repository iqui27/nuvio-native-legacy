// Canais sobre o video. Ver canallista.h.
#include "canallista.h"
#include "ajustes.h"
#include "anim.h"
#include "avgesto.h"
#include "dados.h"
#include "esportes.h"
#include "focovivo.h"
#include "liveturbo.h"
#include "mediaurl.h"
#include "video.h"
#include "xtream.h"
#include "gfx.h"
#include "guia.h"
#include "guiav5ui.h"
#include "horafmt.h"
#include "idioma.h"
#include "layout.h"
#include "menu.h"
#include "nv_tokens.h"
#include "player.h"
#include "plrilha.h"
#include "plrui.h"
#include "perfis.h"
#include "ponteiro.h"
#include "relogiocap.h"
#include "tex_cache.h"
#include "text.h"
#define NV_ESCALA_TELA
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { M_NADA, M_LISTA, M_RECENTES, M_OPCOES, M_ATALHOS, M_PIN, M_JOGO, M_JUNTOS };
enum { PZ_NADA, PZ_ESPIAR, PZ_SAIR };
#define CL_FECHA_MS   1800u   // CH+/-: a lista sai sozinha
#define CL_VISTO_MS   10000u  // no ar por isto, entra nos recentes
#define CL_ATRASO_S   10      // atras do ao vivo por isto, a imagem nao acompanha
#define CL_REC_MAX    5
// Quanto a tela virtual (escala.h) passa da real: o que encosta na direita e
// embaixo anda isto. Zero em 100%.
#define CL_DX         (NV_VTELA_W - NV_LAYOUT_REAL_W)
#define CL_DY         (NV_VTELA_H - NV_LAYOUT_REAL_H)
#define CL_NLIN       (10 + (int)floorf(CL_DY / CL_LIN))      // linhas inteiras na folha
#define CL_LIN        78.0f
#define CL_CRESCE     54.0f
#define CL_Y0         123.0f
#define CL_FUNDO      (1032.0f + CL_DY)

static int modo, categorias, curta;        // `curta` = aberta pelo CH+/-
static float vis;                          // 0..1, a superficie entrando ou saindo
static int saiModo;                        // o que ainda se desenha enquanto apaga
static int *lista, nLista, capLista;
static int *cats, nCats, capCats, cat = -1; // indice em cats; -1 = Todos, -2 = Favoritos
static unsigned revisao;
static int foco;
static float rolo, roloV, roloCat, catT;
static int rep; static Uint32 ultTecla;
static int prazo; static Uint32 prazoEm;
static Uint32 imagens[3]; static int nImagens;
static int pausaPedida, falhou = -1;       // provedor pediu pausa; canal que nao abriu
static char espiado[80], espiadoBase[NV_ADDON_URL_MAX];                   // id que a lista pos no ar
static CanalListaPedido pedido;
static char basePedida[NV_ADDON_URL_MAX];
static char origemId[80], origemNome[140], origemBase[NV_ADDON_URL_MAX];
static AoVivoGesto okGesto;
static int rec[CL_REC_MAX], nRec, focoRec, focoOpc, recUltimo;
static char vistoId[80]; static Uint32 vistoDesde; static int vistoFeito;
static int atalhosLido, atalhosVisto, atalhosPedido;
static int setasLido, setasTrocam;
// Trocar de categoria: o que a lista mostrava (linhas e titulo) sai sob a nova.
#define CL_SAI_N 16
static int catSai[CL_SAI_N], catSaiN, catSaiFalhou = -1;
static float catSaiY, catSaiMs = 1000.0f;
static char catSaiTitulo[120];
static Uint32 catSaiUlt;
#define CL_FAIXA_MS 2500u
static Uint32 faixaDesde, faixaPronta; static float faixaA; static int faixaOn;
// PIN do perfil (O-25). A conferencia pode ir a rede: corre num fio, e a
// resposta de um pedido antigo e descartada pelo numero.
#define PIN_CONFIRMAR 13
static char pin[5]; static int pinFoco, pinHoras = 1, pinErro; static float pinA;
// Onde a folha e o PIN estavam quando comecaram a sair (folhaCurva).
static float saiDe = 1.0f, pinDe = 1.0f;
// O relogio ja estava na tela quando a folha abriu (botao dos controles): a
// capsula continua nela, sem piscar. cabHoraCheia: a hora do cabecalho nao apaga.
static int capsulaEstava, cabHoraCheia;
// A capsula de onde a folha nasceu: a largura dela e o "Termina as", que apaga
// no lugar; a folha volta para essa caixa quando os controles voltam.
static float capsulaW = REL_W;
static char capsulaFim[64];
// Reaberta no meio da saida: a saida e refeita ao contrario, da pose em que
// estava ate a pose em que a saida comecou, e a abertura segue dali
// (MOVIMENTO 6). Antes a folha voltava do zero, num salto.
static int voltando;
// Fechada no meio da abertura, a saida e curta mas nunca menor que ~140 ms: em
// 60 ms a caixa perdia um terco do tamanho num quadro (MOVIMENTO 7).
static float msSaida(float de) { return fmaxf(200.0f, 140.0f / fmaxf(de, 0.05f)); }
static SDL_atomic_t pinResposta;   // pedido * 4 + (0 errado, 1 certo, 2 sem conexao)
static int pinPedido, pinEspera;
typedef struct { int pedido, perfil; char pin[5]; } PinTarefa;
static const char *aviso, *avisoForte, *avisoIcone; static char avisoTxt[260]; static float avisoA;

int canallista_aberta(void) { return modo != M_NADA; }
// A opacidade parte de 1 (a hora esta cheia com a lista aberta), tambem quando
// a saida comeca no meio da abertura.
float canallista_lista_saida(void) {
  if (!((!modo && saiModo == M_LISTA) || (voltando && modo == M_LISTA))) return 0.0f;
  return saiDe > 0.01f ? anim_clamp(vis / saiDe, 0.0f, 1.0f) : 0.0f;
}
static int deCapsula(void) { return modo && capsulaEstava && !voltando; }
// Fechando com os controles voltando (a folha veio deles): ela recolhe ate a
// capsula, que segue dali, em vez de apagar e a ilha renascer do zero.
static int paraCapsula(void) { return !modo && player_controles_visiveis(); }
static GfxRect capsulaCaixa(void) {
  float w = capsulaEstava ? capsulaW : REL_W;
  return (GfxRect){ 1872.0f + CL_DX - w, REL_TOPO, w, REL_H };
}
// Folha da direita: da capsula (largura e topo dela) ate 640 x `alto`, presa no alto.
static GfxRect folhaDireita(float g, float alto) {
  GfxRect c = capsulaCaixa();
  float y0 = capsulaEstava || paraCapsula() ? c.y : 31.0f, w = anim_mistura(c.w, 640.0f, g);
  return (GfxRect){ 1872.0f + CL_DX - w, anim_mistura(y0, 31.0f, g), w, anim_mistura(REL_H, alto, g) };
}

static const char *idNoAr(void) { return guia_canal_grupo_id(player_id_canal()); }
static void prazoEmMs(int p, Uint32 ms) { prazo = p; prazoEm = SDL_GetTicks() + ms; }
static void avisar(const char *icone, const char *forte) { aviso = avisoTxt; avisoIcone = icone; avisoForte = forte; }
static void modoIr(int m) {
  if (m == M_NADA && modo) { saiModo = modo; if (!voltando) saiDe = vis; voltando = 0; }
  if (m && !modo) {
    voltando = m == saiModo && vis > 0.004f && saiDe > 0.01f;
    if (!voltando) {
      GfxRect cr;
      vis = 0.0f; capsulaEstava = plrilha_relogio_no_ar(); capsulaW = REL_W; capsulaFim[0] = 0;
      if (capsulaEstava && plrilha_rect(&cr) && cr.h < 80.0f && cr.w > REL_W + 1.0f) {
        capsulaW = fminf(cr.w, 640.0f);
        plrilha_fim_capsula(capsulaFim, sizeof capsulaFim);
      }
    }
    saiModo = 0; pinA = 0.0f;
  }
  modo = m;
  memset(&okGesto, 0, sizeof okGesto);
}
void canallista_fechar(void) { prazo = PZ_NADA; aviso = NULL; rep = 0; modoIr(M_NADA); }

// --- dados --------------------------------------------------------------------------
static int cabem(int **v, int *cap, int n) {
  int *p;
  if (*cap >= n) return 1;
  p = realloc(*v, (size_t)n * sizeof **v);
  if (!p) return 0;
  *v = p; *cap = n;
  return 1;
}
static int catId(int i) { return i == 0 ? GUIA_LISTA_TODOS : i == 1 ? GUIA_LISTA_FAVORITOS : cats[i - 2]; }
static int nCatsTela(void) { return nCats + 2; }
static const char *catNome(int i) {
  return i == 0 ? i18n("Todos") : i == 1 ? i18n("Favoritos") : guia_lista_categoria_nome(cats[i - 2]);
}
static const char *baseNoAr(void) { return guia_canal_origem_no_ar(player_id_canal()); }
static int mesmoCanal(const char *id, const char *base, const char *alvo, const char *origem) {
  return !strcmp(id, alvo) && (!origem || !*origem || (base && !strcmp(base, origem)));
}
static int saiuDaOrigem(void) {
  return !mesmoCanal(espiado, espiadoBase, guia_canal_grupo_id(origemId), origemBase);
}
static int acharNaLista(const char *id, const char *base) {
  GuiaListaCanal c;
  int i;
  for (i = 0; i < nLista; i++) if (guia_lista_canal(lista[i], &c) && mesmoCanal(c.id, c.base, id, base)) return i;
  return -1;
}
// A linha em foco fica na quarta posicao, ate a lista acabar.
static float roloAlvo(void) {
  return fmaxf(0.0f, fminf((float)foco - 3.0f, (float)(nLista - CL_NLIN))) * CL_LIN;
}
static void montar(void) {
  int t = guia_lista_total();
  nLista = cabem(&lista, &capLista, t) ? guia_lista_canais(catId(cat), lista, t) : 0;
}
// A lista do guia foi republicada: os indices mudaram, o canal em foco nao.
static int revisar(void) {
  unsigned r = guia_lista_revisao();
  static char focado[80], focadoBase[NV_ADDON_URL_MAX];
  GuiaListaCanal c;
  int i;
  if (!r) return 0;
  if (r != revisao) {
    revisao = r;
    if (!cabem(&cats, &capCats, 4096)) return 0;
    nCats = guia_lista_categorias(cats, capCats);
    if (cat < 0 || cat >= nCatsTela()) cat = 0;
    montar();
    i = focado[0] ? acharNaLista(focado, focadoBase) : -1;
    if (i >= 0) foco = i;
    falhou = -1;
    catSaiN = 0; catSaiTitulo[0] = 0;   // os indices guardados sao da lista antiga
    if (modo == M_RECENTES || modo == M_OPCOES) canallista_fechar();
  }
  if (foco >= nLista) foco = nLista ? nLista - 1 : 0;
  focado[0] = 0;
  if (nLista && guia_lista_canal(lista[foco], &c)) {
    snprintf(focado, sizeof focado, "%s", c.id);
    snprintf(focadoBase, sizeof focadoBase, "%s", c.base);
  }
  return 1;
}

static void guardarOrigem(void) {
  snprintf(origemId, sizeof origemId, "%s", player_id_canal());
  snprintf(origemNome, sizeof origemNome, "%s", player_titulo_canal());
  snprintf(origemBase, sizeof origemBase, "%s", baseNoAr());
}
static void pedir(int tipo, int comOk) {
  pedido.tipo = tipo; pedido.comOk = comOk;
  snprintf(basePedida, sizeof basePedida, "%s", guia_canal_origem());
  snprintf(pedido.origemId, sizeof pedido.origemId, "%s", origemId);
  snprintf(pedido.origemNome, sizeof pedido.origemNome, "%s", origemNome);
  snprintf(pedido.origemBase, sizeof pedido.origemBase, "%s", origemBase);
}
int canallista_pediu(CanalListaPedido *p) {
  if (!pedido.tipo) return 0;
  *p = pedido; pedido.tipo = CL_P_NADA;
  // O app pode esperar o fim da consulta anterior para consumir este pedido.
  // Se outra linha mudou a origem, reconfirme o canal exato antes da troca.
  if (strcmp(basePedida, guia_canal_origem())) {
    if (!guia_item_do_canal(pedido.item.imdb, pedido.item.titulo, basePedida, &p->item) ||
        strcmp(pedido.item.imdb, p->item.imdb) || strcmp(basePedida, guia_canal_origem())) return 0;
  }
  return 1;
}

// --- abrir ----------------------------------------------------------------------------
static int preparar(void) {
  int i;
  if (!player_id_canal()[0] || !revisar()) return 0;
  cat = cat < 0 ? 0 : cat;
  montar();
  i = acharNaLista(idNoAr(), baseNoAr());
  if (i < 0 && cat) { cat = 0; montar(); i = acharNaLista(idNoAr(), baseNoAr()); }
  if (!nLista) return 0;
  foco = i < 0 ? 0 : i;
  rolo = roloAlvo(); roloV = 0.0f;
  categorias = 0; catT = 0.0f; rep = 0; prazo = PZ_NADA; aviso = NULL; avisoA = 0.0f;
  falhou = -1; pausaPedida = 0; ultTecla = 0;
  catSaiN = 0; catSaiTitulo[0] = 0; catSaiMs = 1000.0f; catSaiUlt = 0;
  guardarOrigem();
  snprintf(espiado, sizeof espiado, "%s", idNoAr());
  snprintf(espiadoBase, sizeof espiadoBase, "%s", origemBase);
  return i >= 0 ? 2 : 1;
}
int canallista_abrir(void) {
  if (!preparar()) return 0;
  curta = 0;
  modoIr(M_LISTA);
  return 1;
}
int canallista_abrir_em(const char *id) {
  int i;
  if (!canallista_abrir()) return 0;
  i = acharNaLista(guia_canal_grupo_id(id), guia_canal_origem_no_ar(id));
  if (i >= 0 && i != foco) {
    foco = i;
    rolo = roloAlvo(); roloV = 0.0f;
    prazoEmMs(PZ_ESPIAR, 600u);
  }
  return 1;
}
int canallista_recentes(void) {
  int t[CL_REC_MAX + 6], n, i, k;
  GuiaListaCanal c;
  if (!player_id_canal()[0] || !revisar()) return 0;
  guardarOrigem();
  n = guia_canais_recentes(t, CL_REC_MAX + 6);
  nRec = 0; recUltimo = -1; focoRec = 0;
  // Fixos primeiro; o canal no ar so aparece se estiver fixo.
  for (k = 0; k < 2; k++)
    for (i = 0; i < n && nRec < CL_REC_MAX; i++) {
      int fixo, noAr;
      if (!guia_lista_canal(t[i], &c)) continue;
      fixo = guia_recente_fixo(c.id); noAr = mesmoCanal(c.id, c.base, idNoAr(), baseNoAr());
      if (fixo != (k == 0) || (noAr && !fixo)) continue;
      rec[nRec++] = t[i];
    }
  // O ultimo canal: o mais novo do historico que nao e o do ar.
  for (i = 0; i < n && recUltimo < 0; i++)
    if (guia_lista_canal(t[i], &c) && !mesmoCanal(c.id, c.base, idNoAr(), baseNoAr()))
      for (k = 0; k < nRec; k++) if (rec[k] == t[i]) { recUltimo = k; break; }
  if (recUltimo > 0) focoRec = recUltimo;
  modoIr(M_RECENTES);
  return 1;
}

// --- escolher ------------------------------------------------------------------------
static void desistir(void) {
  if (saiuDaOrigem() && guia_item_do_canal(origemId, origemNome, origemBase, &pedido.item))
    pedir(CL_P_VOLTAR, 0);
  canallista_fechar();
}
static void pinAbrir(void);
static void ficar(int comOk) {
  GuiaListaCanal c;
  if (!nLista || !guia_lista_canal(lista[foco], &c)) return;
  if (c.bloqueado) { if (comOk) pinAbrir(); else desistir(); return; }
  if (guia_lista_item(lista[foco], &pedido.item)) pedir(CL_P_FICAR, comOk);
  canallista_fechar();
}
static int imagensRecentes(Uint32 agora) {
  int i, n = 0;
  for (i = 0; i < nImagens; i++) if (agora - imagens[i] < 10000u) n++;
  return n;
}
static void espiar(Uint32 agora) {
  GuiaListaCanal c;
  rep = 0;
  if (modo != M_LISTA || !nLista || !guia_lista_canal(lista[foco], &c) || c.bloqueado) return;
  if (player_canal_atraso_s() >= CL_ATRASO_S && !curta) {
    char d[24];
    int s = player_canal_atraso_s();
    if (s >= 60) snprintf(d, sizeof d, "%d min %d s", s / 60, s % 60); else snprintf(d, sizeof d, "%d s", s);
    snprintf(avisoTxt, sizeof avisoTxt, i18n("Você está %s atrás. OK troca e encerra o atraso"), d);
    avisar("aj_history", NULL);
    return;
  }
  if (pausaPedida) {
    if (curta) { prazoEmMs(PZ_SAIR, CL_FECHA_MS); return; }
    snprintf(avisoTxt, sizeof avisoTxt, "%s", i18n("O provedor pediu uma pausa."));
    avisar("aj_pause", i18n("OK abre o canal"));
    return;
  }
  if (!mesmoCanal(c.id, c.base, espiado, espiadoBase) && guia_lista_item(lista[foco], &pedido.item)) {
    snprintf(espiado, sizeof espiado, "%s", c.id);
    snprintf(espiadoBase, sizeof espiadoBase, "%s", c.base);
    memmove(&imagens[1], &imagens[0], sizeof imagens - sizeof imagens[0]);
    imagens[0] = agora; if (nImagens < 3) nImagens++;
    falhou = -1;
    pedir(CL_P_ESPIAR, 0);
  }
  if (curta) { prazoEmMs(PZ_SAIR, CL_FECHA_MS); return; }
  if (!mesmoCanal(c.id, c.base, guia_canal_grupo_id(origemId), origemBase)) {
    snprintf(avisoTxt, sizeof avisoTxt, "%s", i18n("Voltar devolve"));
    avisar("aj_rotate-ccw", origemNome);
  } else aviso = NULL;
}
static void andar(int dir) {
  Uint32 agora = SDL_GetTicks();
  GuiaListaCanal c;
  int isolado = curta && (!ultTecla || agora - ultTecla >= AV_ZAP_SOZINHO_MS), i;
  if (!nLista) return;
  rep = ultTecla && agora - ultTecla < 170u ? rep + 1 : 0;
  ultTecla = agora | 1u;
  foco = canallista_andar(nLista, foco, dir, rep);
  if (curta)   // CH+/- pula o canal bloqueado
    for (i = 0; i < nLista && guia_lista_canal(lista[foco], &c) && c.bloqueado; i++)
      foco = canallista_andar(nLista, foco, dir, 0);
  aviso = NULL;
  prazoEmMs(PZ_ESPIAR, canallista_espera(isolado, imagensRecentes(agora)));
}
int canallista_zap(int dir) {
  if (modo != M_LISTA) {
    if (modo) canallista_fechar();
    // Na ponta, o zap antigo: e ele que sabe da Minha noite.
    if (guia_zap_da_volta(player_id_canal(), dir) || preparar() != 2) return 0;
    curta = 1;
    modoIr(M_LISTA);
  } else if (categorias) return 1;
  andar(dir);
  return 1;
}
static void favoritar(void) {
  GuiaListaCanal c;
  if (!nLista || !guia_lista_canal(lista[foco], &c)) return;
  guia_alternar_favorito(c.id);
  if (cat == 1) {
    montar();
    if (foco >= nLista) foco = nLista ? nLista - 1 : 0;
    if (!nLista) { categorias = 1; aviso = NULL; }
  }
}

// --- PIN --------------------------------------------------------------------------------
static int pinFio(void *u) {
  PinTarefa *t = u;
  int r = perfis_verificar_pin(t->perfil, t->pin);
  SDL_AtomicSet(&pinResposta, t->pedido * 4 + (r == 1 ? 1 : r < 0 ? 2 : 0));
  memset(t, 0, sizeof *t);
  free(t);
  return 0;
}
static void pinLimpar(void) { memset(pin, 0, sizeof pin); pinEspera = 0; }
static void pinAbrir(void) {
  pinLimpar(); pinErro = 0; pinFoco = 4; pinA = 0.0f;
  prazo = PZ_NADA; curta = 0; aviso = NULL;
  modo = M_PIN;
}
static void pinConferir(void) {
  PinTarefa *t;
  SDL_Thread *f;
  if (strlen(pin) != 4 || pinEspera || !(t = calloc(1, sizeof *t))) return;
  pinPedido = (pinPedido + 1) & 0xffff;
  t->pedido = pinPedido; t->perfil = perfis_ativo();
  memcpy(t->pin, pin, sizeof t->pin);
  if (!(f = SDL_CreateThread(pinFio, "pin-canal", t))) { free(t); pinErro = 2; return; }
  SDL_DetachThread(f);
  pinEspera = 1; pinErro = 0;
}
static void pinDigito(int d) {
  size_t n = strlen(pin);
  if (pinEspera) return;
  if (d < 0) { if (n) pin[n - 1] = 0; }
  else if (n < 4) { pin[n] = (char)('0' + d); pinErro = 0; if (n == 3) pinConferir(); }
}
// Focos: 0..11 o teclado (1-9, Limpar, 0, Apagar), 12 a duracao, 13 e 14 as acoes.
static void pinAtivar(int i) {
  if (i < 9) pinDigito(i + 1);
  else if (i == 9) { if (!pinEspera) pinLimpar(); }
  else if (i == 10) pinDigito(0);
  else if (i == 11) pinDigito(-1);
  else if (i == 12) pinHoras = pinHoras == 1 ? 2 : pinHoras == 2 ? 4 : 1;
  else if (i == PIN_CONFIRMAR) pinConferir();
  else { pinLimpar(); modo = M_LISTA; }
}
static void pinMover(SDL_Keycode k) {
  int f = pinFoco;
  if (k == SDLK_LEFT) { if (f < 12 ? f % 3 : f == 14) f--; }
  else if (k == SDLK_RIGHT) { if (f < 12 ? f % 3 < 2 : f == 13) f++; }
  else if (k == SDLK_UP) f = f < 3 ? f : f < 12 ? f - 3 : f == 12 ? 10 : 12;
  else f = f < 9 ? f + 3 : f < 12 ? 12 : f == 12 ? 13 : f;
  pinFoco = f;
}
static void pinPasso(void) {
  int r = SDL_AtomicGet(&pinResposta);
  GuiaListaCanal c;
  if (!pinEspera || r / 4 != pinPedido) return;
  r %= 4;
  pinLimpar();
  if (r != 1) { pinErro = r == 2 ? 2 : 1; return; }
  if (nLista && guia_lista_canal(lista[foco], &c)) {
    g5ui_liberar_canal(c.id, c.base, pinHoras * 3600);
    modo = M_LISTA;
    ficar(1);
  }
}

// --- teclas -----------------------------------------------------------------------------
static int ehOk(SDL_Keycode k) { return k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE; }
static int ehVoltar(SDL_Keycode k) { return k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE; }

static void numeroPontos(char *b, size_t n, int v);
static void tituloCat(char *s, size_t cap) {
  char n[24];
  numeroPontos(n, sizeof n, nLista);
  if (cat == 0) snprintf(s, cap, "%s, %s", i18n("Todos"), n); else snprintf(s, cap, "%s", catNome(cat));
}
// Guarda o que esta a vista antes de a lista mudar (MOVIMENTO 5): as linhas e o
// titulo antigos saem em 80 ms e os novos entram em 160. Trocas em sequencia
// rapida mostram a lista nova sem esperar.
static void catSaiGuardar(int naoAbriu) {
  Uint32 agora = SDL_GetTicks();
  int rapido = catSaiUlt && agora - catSaiUlt <= 220u, k = (int)(rolo / CL_LIN);
  catSaiUlt = agora ? agora : 1u;
  if (rapido) { catSaiN = 0; catSaiTitulo[0] = 0; catSaiMs = fmaxf(catSaiMs, 80.0f); return; }
  catSaiMs = 0.0f;
  catSaiY = CL_Y0 + CL_LIN * (float)k - rolo;
  catSaiFalhou = naoAbriu;
  for (catSaiN = 0; catSaiN < CL_SAI_N && k + catSaiN < nLista && catSaiY + CL_LIN * (float)catSaiN < CL_FUNDO; catSaiN++)
    catSai[catSaiN] = lista[k + catSaiN];
  tituloCat(catSaiTitulo, sizeof catSaiTitulo);
}
// A linha que continua no mesmo lugar nao pisca na troca.
static int catSaiFica(int g, float y) {
  int j = (int)lroundf((y - catSaiY) / CL_LIN);
  return j >= 0 && j < catSaiN && catSai[j] == g && fabsf(catSaiY + CL_LIN * (float)j - y) < 0.5f;
}
static void catTrocar(int nova) {
  int i, g = falhou >= 0 && falhou < nLista ? lista[falhou] : -1;
  if (nova < 0 || nova >= nCatsTela() || nova == cat) return;
  catSaiGuardar(g);
  cat = nova; montar();
  for (falhou = -1, i = 0; g >= 0 && i < nLista; i++) if (lista[i] == g) falhou = i;   // o aviso continua no mesmo canal
  i = acharNaLista(espiado, espiadoBase);
  foco = i < 0 ? 0 : i;
  rolo = roloAlvo(); roloV = 0.0f;
}
static void catEntrar(void) {
  if (!nLista) return;
  categorias = 0;
  prazoEmMs(PZ_ESPIAR, 600u);
}
static void listaTecla(SDL_Keycode k) {
  if (categorias) {
    if (k == SDLK_UP) catTrocar(cat - 1);
    else if (k == SDLK_DOWN) catTrocar(cat + 1);
    else if (k == SDLK_RIGHT || ehOk(k)) catEntrar();
    else if (ehVoltar(k)) { if (nLista) categorias = 0; else desistir(); }
    return;
  }
  if (k == SDLK_UP) andar(-1);
  else if (k == SDLK_DOWN) andar(1);
  else if (k == SDLK_LEFT) { prazo = PZ_NADA; curta = 0; categorias = 1; aviso = NULL; rep = 0; }
  else if (k == SDLK_RIGHT || ehVoltar(k)) desistir();
}
static void recEscolher(void) {
  if (!nRec) { canallista_abrir(); return; }
  if (guia_lista_item(rec[focoRec], &pedido.item)) pedir(CL_P_FICAR, 1);
  canallista_fechar();
}
static void opcEscolher(void) {
  GuiaListaCanal c;
  if (!guia_lista_canal(rec[focoRec], &c)) { canallista_fechar(); return; }
  if (focoOpc) guia_recente_tirar(c.id);
  else if (!guia_recente_fixar(c.id, !guia_recente_fixo(c.id))) return;
  { char id[80]; int i;
    snprintf(id, sizeof id, "%s", c.id);
    canallista_recentes();
    for (i = 0; i < nRec; i++) if (guia_lista_canal(rec[i], &c) && !strcmp(c.id, id)) focoRec = i; }
}
static void jgOk(void), jtOk(void);
static void okToque(void) {
  if (modo == M_LISTA) { if (categorias) catEntrar(); else ficar(1); }
  else if (modo == M_RECENTES) recEscolher();
  else if (modo == M_OPCOES) opcEscolher();
  else if (modo == M_PIN) pinAtivar(pinFoco);
  else if (modo == M_JOGO) jgOk();
  else if (modo == M_JUNTOS) jtOk();
}
static void okSegurado(void) {
  if (modo == M_LISTA && !categorias) favoritar();
  else if (modo == M_RECENTES && nRec) { focoOpc = 0; modo = M_OPCOES; }
}
#define COR(t) GFX_TOK_RGB(t), GFX_TOK_A(t)
static float tinta(void);
static float viraTinta(float f);
static float tomFoco(float f);
static float tx(TxtEstilo e, const char *s, unsigned tok, float x, float y, float max, float a);
static float txFoco(TxtEstilo e, const char *s, float f, float forca, float x, float y, float max, float a);
static void folha(GfxRect r, float a);
static void fundoLinha(GfxRect r, float raio, float repouso, float f, float a);
static float folhaEntra(float a);
static float folhaCurva(float a);
static int folhaEscalar(GfxRect r);
static void cabecalhoDir(const char *titulo, float a, float k);
#include "canaljogo.inc"
int canallista_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int sc;
  if (!modo && e->type == SDL_KEYDOWN && !e->key.repeat && ehOk(e->key.keysym.sym) && player_canal_limpo() && jgGolOk()) return 1;
  if (!modo || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return 0;
  k = e->key.keysym.sym; sc = (int)e->key.keysym.scancode;
  if (modo == M_ATALHOS) {
    // Qualquer tecla fecha e ja age; Voltar so fecha.
    if (e->type == SDL_KEYUP || e->key.repeat) return 1;
    canallista_fechar();
    return ehVoltar(k) || atalhosPedido;
  }
  if (e->type == SDL_KEYUP) {
    if (ehOk(k) && aovivo_gesto_soltar(&okGesto, AV_T_OK) == AV_G_TOQUE) okToque();
    return 1;
  }
  if (sc == NV_SCANCODE_CH_UP || k == SDLK_PAGEUP) { canallista_zap(1); return 1; }
  if (sc == NV_SCANCODE_CH_DOWN || k == SDLK_PAGEDOWN) { canallista_zap(-1); return 1; }
  if (ehOk(k)) {
    // A repeticao de um OK apertado antes da lista nao escolhe nada.
    if (!e->key.repeat || okGesto.tecla) aovivo_gesto_baixar(&okGesto, AV_T_OK, SDL_GetTicks());
    return 1;
  }
  if (modo == M_PIN) {
    int d = k >= SDLK_0 && k <= SDLK_9 ? (int)(k - SDLK_0) : k == SDLK_KP_0 ? 0 : k >= SDLK_KP_1 && k <= SDLK_KP_9 ? (int)(k - SDLK_KP_1) + 1 : -1;
    if (d >= 0) pinDigito(d);
    else if (k == SDLK_BACKSPACE && pin[0]) pinDigito(-1);
    else if (ehVoltar(k)) pinAtivar(14);
    else if (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT) pinMover(k);
    return 1;
  }
  if (modo == M_JOGO || modo == M_JUNTOS) { if (jgTecla(k, e->key.repeat)) return 1; }
  else if (modo == M_LISTA) {
    if (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT || ehVoltar(k)) { listaTecla(k); return 1; }
  } else if (modo == M_RECENTES) {
    if (k == SDLK_UP) { if (focoRec > 0) focoRec--; return 1; }
    if (k == SDLK_DOWN) { if (focoRec + 1 < nRec) focoRec++; return 1; }
    if (k == SDLK_LEFT || k == SDLK_RIGHT || ehVoltar(k)) { if (!e->key.repeat) canallista_fechar(); return 1; }
  } else {
    if (k == SDLK_UP) { focoOpc = 0; return 1; }
    if (k == SDLK_DOWN) { focoOpc = 1; return 1; }
    if (ehVoltar(k) || k == SDLK_LEFT) { modo = M_RECENTES; return 1; }
    if (k == SDLK_RIGHT) return 1;
  }
  // Numero, Guia, cores: valem no canal que esta na tela, com a lista fora.
  if (modo == M_LISTA && saiuDaOrigem()) {
    int i = acharNaLista(espiado, espiadoBase);
    if (i >= 0) { foco = i; ficar(0); return 0; }
  }
  canallista_fechar();
  return 0;
}

// --- por quadro ------------------------------------------------------------------------
static void atalhosTalvez(void) {
  if (!atalhosLido) {
    char *t = dados_ler("canal-atalhos.txt");
    atalhosLido = 1; atalhosVisto = t && t[0] == '1'; free(t);
  }
  if (atalhosVisto || modo || !player_canal_limpo()) return;
  atalhosVisto = 1;
  dados_gravar("canal-atalhos.txt", "1");
  atalhosPedido = 0;
  modoIr(M_ATALHOS);
}
void canallista_atalhos_ver(void) { atalhosPedido = 1; modoIr(M_ATALHOS); }
int canallista_atalhos_aberto(void) { return modo == M_ATALHOS || (!modo && saiModo == M_ATALHOS && vis > 0.0f); }
int canallista_setas_canal(void) {
  if (!setasLido) {
    char *t = dados_ler("canal-setas.txt");
    setasLido = 1; setasTrocam = t && t[0] == '1'; free(t);
  }
  return setasTrocam;
}
void canallista_setas_definir(int trocam) {
  setasLido = 1; setasTrocam = !!trocam;
  dados_gravar("canal-setas.txt", trocam ? "1" : "0");
}
void canallista_faixa(void) { faixaOn = 1; faixaDesde = SDL_GetTicks(); faixaPronta = 0; player_canal_abriu(); }
int canallista_faixa_no_ar(void) { return faixaOn && !modo; }
// Fica ate a imagem chegar, e no minimo CL_FAIXA_MS. Qualquer tela por cima a leva.
static void faixaPasso(float dt, Uint32 agora) {
  if (faixaOn) {
    int abrindo = player_carregando();
    if (!abrindo && !faixaPronta) faixaPronta = agora | 1u;
    if (abrindo) faixaPronta = 0;
    if (player_canal_recusa() || (faixaPronta && agora - faixaDesde >= CL_FAIXA_MS && agora - faixaPronta >= 1200u) ||
        (faixaPronta && !player_canal_limpo())) faixaOn = 0;
  }
  // Saindo do zero, o nome espera 48 ms: quem pediu o canal (o numero) ainda
  // esta saindo, e dois textos nao dividem o lugar (MOVIMENTO 5). Vindo do guia
  // rapido ou da lista de canais, que ocupam o mesmo canto de baixo, ele espera
  // o texto deles quase sumir; a superficie ainda apaga por baixo, sem tela
  // piscando vazia.
  int ocupado = (!modo && saiModo == M_LISTA && vis > 0.35f) || guia_overlay_texto_saindo();
  int entra = canallista_faixa_no_ar() && (faixaA > 0.0f || ((Sint32)(agora - faixaDesde) >= 48 && !ocupado));
  faixaA = ajustes_animacoes_reduzidas() ? (canallista_faixa_no_ar() ? 1.0f : 0.0f)
         : anim_rampa(faixaA, entra ? 1.0f : 0.0f, dt, faixaOn ? 180.0f : 260.0f);
}
// RECENTES: entra quem ficou 10 s no ar. Quem so passou no CH+/- nao suja a lista.
static void vistoPasso(Uint32 agora) {
  const char *id = idNoAr();
  if (modo == M_LISTA || modo == M_PIN) return;
  if (strcmp(id, vistoId)) {
    if (vistoFeito && vistoId[0]) {   // a hora que vale e a de quando saiu
      char velho[80];
      snprintf(velho, sizeof velho, "%s", vistoId);
      if (!strcmp(guia_canal_grupo_id(velho), velho)) guia_registrar_visto(velho);
    }
    snprintf(vistoId, sizeof vistoId, "%s", id);
    vistoDesde = agora; vistoFeito = 0;
    return;
  }
  if (!vistoFeito && id[0] && !player_mini_no_guia_ativo() && !player_carregando() && agora - vistoDesde >= CL_VISTO_MS) {
    vistoFeito = 1;
    guia_registrar_visto(id);
    if (!modo) atalhosTalvez();
  }
}
void canallista_passo(float dt, Uint32 agora) {
  int red = ajustes_animacoes_reduzidas();
  if (modo == M_ATALHOS || saiModo == M_ATALHOS) {   // vale tambem sobre o Guia
    vis = red ? (modo ? 1.0f : 0.0f) : anim_rampa(vis, modo ? 1.0f : 0.0f, dt, modo ? 280.0f : msSaida(saiDe));
    if (voltando && vis >= saiDe) voltando = 0;
    if (!modo && vis <= 0.0f) saiModo = 0;
    return;
  }
  if (!player_aberto() || !player_id_canal()[0] || player_mini_ativo()) {
    faixaOn = 0; faixaA = 0.0f;
    if (modo) canallista_fechar();
    vis = 0.0f; saiModo = 0; voltando = 0; vistoId[0] = 0; vistoFeito = 0;
    return;
  }
  vistoPasso(agora);
  jgPasso(agora); jgGolPasso(dt, agora);
  faixaPasso(dt, agora);
  // Entra em 280 ms e sai em 200 (T22).
  vis = red ? (modo ? 1.0f : 0.0f) : anim_rampa(vis, modo ? 1.0f : 0.0f, dt, modo ? 280.0f : msSaida(saiDe));
  if (voltando && vis >= saiDe) voltando = 0;
  jgPassoFolha(dt);
  if (modo != M_PIN && pinA > 0.0f) pinA = red ? 0.0f : anim_rampa(pinA, 0.0f, dt, msSaida(pinDe));
  if (!modo) { if (vis <= 0.0f) saiModo = 0; return; }
  if (!revisar()) { canallista_fechar(); return; }
  if (okGesto.tecla && !okGesto.feito && aovivo_gesto_passo(&okGesto, agora) == AV_G_SEGURO) okSegurado();
  if (modo == M_PIN) {
    pinA = red ? 1.0f : anim_rampa(pinA, 1.0f, dt, 280.0f);
    pinDe = pinA;   // de onde a folha do PIN sai, qualquer que seja o caminho
    pinPasso();
    return;
  }
  if (modo == M_JOGO || modo == M_JUNTOS) { jgPassoAberta(agora); return; }
  if (modo != M_LISTA) return;
  catT = red ? (float)categorias : anim_mola(catT, (float)categorias, dt, NV_MOLA_FOCO);
  if (catSaiMs < 1000.0f) catSaiMs += dt * 1000.0f;
  { float alvo = roloAlvo();
    float ac = fmaxf(0.0f, fminf((float)cat - 6.0f, (float)(nCatsTela() - 13 - (int)floorf(CL_DY / 66.0f)))) * 66.0f;
    if (red || fabsf(alvo - rolo) > 8.0f * CL_LIN) { rolo = alvo; roloV = 0.0f; }
    else rolo = anim_mola2(&roloV, rolo, alvo, dt, NV_MOLA2_SCROLL);
    roloCat = red ? ac : anim_mola(roloCat, ac, dt, 16.0f); }
  avisoA = red ? (aviso ? 1.0f : 0.0f) : anim_rampa(avisoA, aviso ? 1.0f : 0.0f, dt, 180.0f);
  // O canal espiado nao abriu.
  if (nLista && saiuDaOrigem() && mesmoCanal(espiado, espiadoBase, idNoAr(), baseNoAr())) {
    int r = player_canal_recusa();
    if (r == 2 && !pausaPedida) {
      pausaPedida = 1;
      printf("[livetv] provedor pediu pausa: a lista para de espiar\n"); fflush(stdout);
      if (!curta) { snprintf(avisoTxt, sizeof avisoTxt, "%s", i18n("O provedor pediu uma pausa.")); avisar("aj_pause", i18n("OK abre o canal")); }
    }
    if (r) falhou = acharNaLista(espiado, espiadoBase);
  }
  if (prazo && (Sint32)(agora - prazoEm) >= 0) {
    int p = prazo;
    prazo = PZ_NADA;
    if (p == PZ_ESPIAR) espiar(agora); else ficar(0);
  }
}

// --- desenho ----------------------------------------------------------------------------
// O foco e o papel claro com tinta escura das pranchas, ou o acento da pessoa
// (a regra da fileira do OSD, focoBotaoAv).
static float tinta(void) { return ajustes_foco_acento() ? (float)plrui_tinta() / 255.0f : 0.045f; }
static float tx(TxtEstilo e, const char *s, unsigned tok, float x, float y, float max, float a) {
  TxtLinha l = txt_linha_corta_bruta(e, s, GFX_TOK_BYTES(tok), 255, max);
  txt_desenhar_alpha(l, x, y, a * GFX_TOK_A(tok));
  return (float)l.w;
}
// A tinta vira escura com a placa ja meio acesa, em um ou dois quadros.
static float viraTinta(float f) { return anim_clamp((f - 0.42f) * 8.0f, 0.0f, 1.0f); }
static float tomFoco(float f) { return anim_mistura(0.95f, tinta(), viraTinta(f)); }
// Texto numa linha que passa do repouso ao foco sem rasterizar uma cor por quadro.
static float txFoco(TxtEstilo e, const char *s, float f, float forca, float x, float y, float max, float a) {
  TxtLinha l = txt_linha_corta_bruta(e, s, 255, 255, 255, 255, max);
  float t = tomFoco(f);
  txt_desenhar_tom(l, x, y, t, t, t, a * anim_mistura(forca, fmaxf(forca, 0.82f), viraTinta(f)));
  return (float)l.w;
}
static void folha(GfxRect r, float a) {
  const float p[2] = { 0.0f, 1.0f };
  const unsigned k = (unsigned)((ajustes_vidro() ? 0.97f : 1.0f) * a * 255.0f + 0.5f);
  const unsigned c[2] = { (NV_C_HOME21_C_1B2029 & ~255u) | k, (NV_C_GLASS_TINTA & ~255u) | k };
  // A sombra so entra quando a folha ja e quase opaca: por baixo de uma folha
  // translucida ela aparecia como mancha no meio da caixa.
  gfx_rect((GfxRect){ r.x - 30.0f, r.y - 10.0f, r.w + 60.0f, r.h + 60.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0,
           0.4f * anim_clamp((a - 0.85f) / 0.15f, 0.0f, 1.0f));
  gfx_degrade(r, 36.0f, 0, 2, p, c);
}
static void fundoLinha(GfxRect r, float raio, float repouso, float f, float a) {
  if (repouso > 0.0f && f < 0.995f) gfx_cor(r, raio / r.h, 1, 1, 1, repouso * a * (1.0f - f));
  if (f <= 0.005f) return;
  if (ajustes_foco_acento()) { plrui_linha_foco(r, raio, a * f); return; }
  gfx_rect((GfxRect){ r.x - 20.0f, r.y - 6.0f, r.w + 40.0f, r.h + 36.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.4f * a * f);
  gfx_cor(r, raio / r.h, GFX_TOK_RGB(NV_C_HOME21_C_F4F5F7FF), a * f);
}
static void placa(const GuiaListaCanal *c, float x, float y, float f, float a) {
  GfxRect r = { x, y, 52.0f, 52.0f };
  if (c->logo[0] && tex_obter_larg(c->logo, 52.0f)) { guia_logo_placa(c->logo, c->nome, r, 15.0f, 0.0f, f, a); return; }
  gfx_cor(r, 15.0f / 52.0f, COR(NV_C_HOME21_C_131417) * a);
  // Sem marca: as tres primeiras letras do nome.
  { char s[16];
    size_t n = 0;
    int k = 0;
    TxtLinha l;
    while (c->nome[n] && c->nome[n] != ' ' && n + 5 < sizeof s) {
      if (((unsigned char)c->nome[n] & 0xC0) != 0x80 && k++ == 3) break;
      s[n] = c->nome[n]; n++;
    }
    s[n] = 0;
    l = txt_linha(txt_papel_vod(17, 600), s, 255, 255, 255, 255);
    txt_desenhar_alpha(l, x + (52.0f - (float)l.w) * 0.5f, y + (52.0f - (float)l.h) * 0.5f, a * 0.88f); }
}
static void hhmm(char *b, size_t n, time_t t) {
  struct tm lt;
  localtime_r(&t, &lt);
  hora_tela(b, n, &lt);
}
static void numeroPontos(char *b, size_t n, int v) {
  if (v >= 1000) snprintf(b, n, "%d.%03d", v / 1000, v % 1000); else snprintf(b, n, "%d", v);
}
static void focarLinha(int i, int b) { (void)b; if (modo == M_LISTA && i < nLista && i != foco) { foco = i; categorias = 0; prazoEmMs(PZ_ESPIAR, 600u); } }
static void ativarLinha(int i, int b) { (void)b; if (modo == M_LISTA && i < nLista) { foco = i; ficar(1); } }
static void focarCat(int i, int b) { (void)b; if (categorias) catTrocar(i); }
static void ativarCat(int i, int b) { (void)b; catTrocar(i); catEntrar(); }
static void focarRec(int i, int b) { (void)b; if (modo == M_RECENTES && i < nRec) focoRec = i; }
static void ativarRec(int i, int b) { focarRec(i, b); recEscolher(); }

static void linhaCanal(int g, int naoAbriu, float x, float y, float w, float h, float f, time_t t, float a) {
  GuiaListaCanal c;
  EpgProg p;
  char s[200], n[16];
  float xt = x + 86.0f, wt = w - 86.0f - 18.0f, wn, wNum = 0.0f;
  int tem;
  if (!guia_lista_canal(g, &c)) return;
  fundoLinha((GfxRect){ x, y, w, h }, 18.0f, 0.0f, f, a);
  placa(&c, x + 16.0f, y + 10.0f, f, a);
  if (c.numero > 0) {
    snprintf(n, sizeof n, "%d", c.numero);
    wNum = (float)txt_largura(txt_papel_vod(19, 600), n);
    txFoco(txt_papel_vod(19, 600), n, f, 0.66f, x + w - 18.0f - wNum, y + 12.0f, 200.0f, a);
    wNum += 14.0f;
  }
  { int noAr = mesmoCanal(c.id, c.base, guia_canal_grupo_id(origemId), origemBase);
    const char *sel = i18n("Assistindo");
    float ws = noAr ? (float)txt_largura(txt_papel_vod(16, 600), sel) + 18.0f + 12.0f : 0.0f;
    if (c.favorito) ws += 28.0f;
    wn = txFoco(txt_papel_vod(22, f > 0.5f ? 700 : 600), c.nome, f, 0.98f, xt, y + 10.0f, wt - wNum - ws, a);
    // O peso muda com o foco; a estrela e o selo nao andam com ele.
    { float w7 = (float)txt_largura(txt_papel_vod(22, 700), c.nome);
      if (w7 <= wt - wNum - ws) wn = w7; }
    if (c.favorito) {
      float k = tomFoco(f);
      gfx_icone((GfxRect){ xt + wn + 8.0f, y + 14.0f, 18.0f, 18.0f }, "pl_star-f", k, k, k, a * 0.88f);
      wn += 28.0f;
    }
    if (noAr) {
      GfxRect r = { xt + wn + 12.0f, y + 11.0f, ws - 12.0f - (c.favorito ? 28.0f : 0.0f), 25.0f };
      float k = 1.0f - viraTinta(f);
      gfx_cor(r, 7.0f / 25.0f, k, k, k, 0.14f * a);
      txFoco(txt_papel_vod(16, 600), sel, f, 0.98f, r.x + 9.0f, r.y + 3.0f, 200.0f, a);
    } }
  tem = !c.bloqueado && guia_programa_agora(c.id, t, &p) && p.titulo;
  snprintf(s, sizeof s, "%s", c.bloqueado ? i18n("Bloqueado. OK pede o PIN") : naoAbriu ? i18n("Não abriu agora")
                              : tem ? p.titulo : i18n("Sem programação"));
  txFoco(txt_papel_vod(19, 500), s, f, tem ? 0.88f : 0.6f, xt, y + 37.0f, wt, a);
  if (h > 110.0f) {   // os detalhes so entram quando ja cabem na linha
    float b = a * anim_clamp((h - 110.0f) / 16.0f, 0.0f, 1.0f), k = tomFoco(f);
    EpgProg q;
    if (tem && p.fim > p.ini) {
      float fr = anim_clamp((float)(t - p.ini) / (float)(p.fim - p.ini), 0.0f, 1.0f);
      gfx_cor((GfxRect){ xt, y + 72.0f, wt, 4.0f }, 0.5f, k, k, k, 0.14f * b);
      gfx_cor((GfxRect){ xt, y + 72.0f, wt * fr, 4.0f }, 0.5f, k, k, k, b);
      snprintf(s, sizeof s, i18n("faltam %d min"), (int)((p.fim - t + 59) / 60));
      wn = (float)txt_largura(txt_papel_vod(18, 500), s);
      txFoco(txt_papel_vod(18, 500), s, f, 0.82f, xt + wt - wn, y + 85.0f, wt, b);
      if (guia_programa_proximo(c.id, t, 0, &q) && q.titulo) {
        char hh[16];
        hhmm(hh, sizeof hh, q.ini);
        snprintf(s, sizeof s, "%s \xc2\xb7 %s", hh, q.titulo);
        txFoco(txt_papel_vod(18, 500), s, f, 0.82f, xt, y + 85.0f, wt - wn - 24.0f, b);
      }
    }
  }
}
// So cresce a linha em foco que tem andamento para mostrar.
static float cresce(int i, time_t t) {
  GuiaListaCanal c;
  EpgProg p;
  return i >= 0 && i < nLista && guia_lista_canal(lista[i], &c) && !c.bloqueado && guia_programa_agora(c.id, t, &p) &&
         p.fim > p.ini ? CL_CRESCE : 0.0f;
}
static void listaDesenhar(float a) {
  static char donoFoco, donoAlto, donoCat;
  float e = folhaCurva(a), dx = -32.0f * (1.0f - e), w = anim_mistura(660.0f, 940.0f, catT);
  float x = 48.0f + dx, xl = x + anim_mistura(20.0f, 296.0f, catT), wl = anim_mistura(620.0f, 624.0f, catT);
  time_t t = time(NULL);
  int i, pri = (int)(rolo / CL_LIN) - 1;
  float ff = 1.0f - catT, extra = 0.0f, xh;
  // Troca de categoria: o antigo apaga em 80 ms, o novo acende em 160.
  int red = ajustes_animacoes_reduzidas();
  float cai = red ? 0.0f : anim_clamp(1.0f - catSaiMs / 80.0f, 0.0f, 1.0f);
  float cen = red || !catSaiUlt ? 1.0f : anim_suave((catSaiMs - 40.0f) / 110.0f);
  char s[120], n[24];
  folha((GfxRect){ x, 31.0f, w, CL_FUNDO - 31.0f }, e);
  gfx_recorte(x, 31.0f, w, CL_FUNDO - 31.0f);
  xh = x + 28.0f;
  xh += tx(txt_papel_vod(28, 700), i18n("Canais"), NV_C_TEXT_PRIMARY, xh, 56.0f, 300.0f, e) + 14.0f;
  tituloCat(s, sizeof s);
  { int mesmo = !strcmp(s, catSaiTitulo);
    tx(txt_papel_vod(20, 500), s, NV_C_GLASS_FG_88, xh, 62.0f, 300.0f, e * (mesmo ? 1.0f : cen));
    if (cai > 0.0f && !mesmo && catSaiTitulo[0]) tx(txt_papel_vod(20, 500), catSaiTitulo, NV_C_GLASS_FG_88, xh, 62.0f, 300.0f, e * cai); }
  if (ff > 0.01f) {
    const char *c = i18n("Categorias");
    float wc = (float)txt_largura(txt_papel_vod(19, 500), c), xc = x + 632.0f - wc;
    tx(txt_papel_vod(19, 500), c, NV_C_GLASS_FG_88, xc, 62.0f, 300.0f, e * ff);
    gfx_icone((GfxRect){ xc - 28.0f, 63.0f, 20.0f, 20.0f }, "aj_chevron-left", COR(NV_C_GLASS_FG_88) * e * ff);
  }
  gfx_sem_recorte();
  gfx_recorte(x, CL_Y0 - 10.0f, w, CL_FUNDO - CL_Y0 + 10.0f);
  if (catT > 0.35f) {
    // A coluna so aparece onde a lista ja saiu, e depois do primeiro terco do caminho.
    float ct = (catT - 0.35f) / 0.65f;
    GfxRecorteAnt col = gfx_recorte_dentro(x, CL_Y0 - 10.0f, xl - x - 4.0f, CL_FUNDO - CL_Y0 + 10.0f);
    for (i = 0; i < nCatsTela(); i++) {
      float y = CL_Y0 + 66.0f * (float)i - roloCat, b = e * ct * anim_clamp((CL_FUNDO - 20.0f - y) / 70.0f, 0.0f, 1.0f);
      GfxRect r = { x + 20.0f, y, 256.0f, 60.0f };
      if (y < CL_Y0 - 70.0f || y > CL_FUNDO) continue;
      if (y < CL_Y0) b *= anim_clamp(1.0f - (CL_Y0 - y) / 45.0f, 0.0f, 1.0f);   // a que sai apaga enquanto sobe
      float fc = foco_vivo(&donoCat, i, i == cat);
      fundoLinha(r, 16.0f, 0.0f, fc, b);
      const char *nm = catNome(i);
      int corpo = txt_largura(txt_papel_vod(22, 700), nm) > 228 ? 19 : 22;   // nome comprido: um corpo abaixo antes de cortar
      txFoco(txt_papel_vod(corpo, i == cat ? 700 : 600), nm, fc, anim_mistura(0.88f, 1.0f, fc), r.x + 18.0f, y + (corpo == 22 ? 16.0f : 18.0f), 234.0f, b);
      ponteiro_alvo(r.x, r.y, r.w, r.h, focarCat, ativarCat, i, 0);
    }
    gfx_recorte_voltar(col);
  }
  // As linhas da categoria antiga saem por baixo das novas; a que fica no lugar nao pisca.
  for (i = 0; cai > 0.0f && i < catSaiN; i++) {
    float y = catSaiY + CL_LIN * (float)i, b = e * cai * anim_clamp((CL_FUNDO - y) / 90.0f, 0.0f, 1.0f);
    int k = (int)lroundf((y - CL_Y0 + rolo) / CL_LIN);
    if (k >= 0 && k < nLista && lista[k] == catSai[i] && fabsf(CL_Y0 + CL_LIN * (float)k - rolo - y) < 0.5f) continue;
    if (y < CL_Y0) b *= anim_clamp(1.0f - (CL_Y0 - y) / 54.0f, 0.0f, 1.0f);
    linhaCanal(catSai[i], catSai[i] == catSaiFalhou, xl, y, wl, 72.0f, 0.0f, t, b);
  }
  if (pri < 0) pri = 0;
  // A linha em foco cresce no lugar (foco_mola) e acende sem salto (foco_vivo);
  // conta desde um pouco acima da tela para as de baixo nao pularem.
  { float mw = FOCO_MOLA_W + 12.0f * fmaxf(0.0f, fabsf(roloAlvo() - rolo) / CL_LIN - 1.0f);
    for (i = pri > 4 ? pri - 4 : 0; i < nLista; i++) {
      int sel = i == foco && !categorias;
      float ab = foco_mola(&donoAlto, lista[i], sel, mw), g = ab > 0.0f ? ab * cresce(i, t) : 0.0f;
      float y = CL_Y0 + CL_LIN * (float)i - rolo + extra, h = 72.0f + g, b = e;
      extra += g;
      if (i < pri) continue;
      if (y > CL_FUNDO) break;
      b *= anim_clamp((CL_FUNDO - y) / 90.0f, 0.0f, 1.0f);
      // A que sai por cima apaga enquanto sobe, em vez de ser fatiada sob o titulo.
      if (y < CL_Y0) b *= anim_clamp(1.0f - (CL_Y0 - y) / 54.0f, 0.0f, 1.0f);
      if (cen < 1.0f && !catSaiFica(lista[i], y)) b *= cen;
      linhaCanal(lista[i], i == falhou, xl, y, wl, h, foco_vivo(&donoFoco, lista[i], sel), t, b);
      ponteiro_alvo(xl, y, wl, h, focarLinha, ativarLinha, i, 0);
    } }
  if (!nLista) {
    float b = e * cen;
    gfx_icone((GfxRect){ xl + 16.0f, 147.0f, 36.0f, 36.0f }, "aj_star", COR(NV_C_GLASS_FG_66) * b);
    tx(txt_papel_vod(28, 700), i18n("Nenhum favorito ainda"), NV_C_TEXT_PRIMARY, xl + 16.0f, 195.0f, 592.0f, b);
    txt_bloco(txt_papel_vod(21, 500), i18n("Segure OK num canal para marcar. Ele aparece aqui e na faixa do Guia."),
              GFX_TOK_BYTES(NV_C_GLASS_FG_88), xl + 16.0f, 241.0f, 592.0f, 29.0f, b * 0.88f, 3);
  }
  gfx_sem_recorte();
  if (avisoA > 0.01f && avisoIcone) {
    float b = e * avisoA, xa = x + w + 48.0f, wt = (float)txt_largura(txt_papel_vod(21, 500), avisoTxt);
    float wf = avisoForte ? (float)txt_largura(txt_papel_vod(21, 700), avisoForte) + 12.0f : 0.0f;
    GfxRect r = { xa, 960.0f + CL_DY, 26.0f + 34.0f + wt + wf + 26.0f, 60.0f };
    gfx_cor(r, 0.5f, GFX_TOK_RGB(NV_C_GLASS_TINTA), 0.9f * b);
    gfx_icone((GfxRect){ xa + 26.0f, 979.0f + CL_DY, 22.0f, 22.0f }, avisoIcone, COR(NV_C_GLASS_FG) * b);
    tx(txt_papel_vod(21, 500), avisoTxt, NV_C_GLASS_FG, xa + 60.0f, 978.0f + CL_DY, 1000.0f, b);
    if (avisoForte) tx(txt_papel_vod(21, 700), avisoForte, NV_C_GLASS_FG, xa + 72.0f + wt, 978.0f + CL_DY, 600.0f, b);
  }
  if (rep > 5 && nLista) {
    GuiaListaCanal c;
    if (guia_lista_canal(lista[foco], &c)) {
      snprintf(n, sizeof n, "%d", c.numero > 0 ? c.numero : foco + 1);
      tx(TXT_VOD_200B, n, NV_C_TEXT_PRIMARY, x + w + 48.0f, 400.0f, 1000.0f, e);
    }
  }
}

static void quando(char *b, size_t n, time_t t) {
  long d = (long)(time(NULL) - t);
  if (d < 60) snprintf(b, n, "%s", i18n("agora"));
  else if (d < 3600) snprintf(b, n, i18n("há %d min"), (int)(d / 60));
  else if (d < 86400) snprintf(b, n, i18n("há %d h"), (int)(d / 3600));
  else if (d < 172800) snprintf(b, n, "%s", i18n("ontem"));
  else snprintf(b, n, i18n("há %d dias"), (int)(d / 86400));
}
// Folhas que crescem da capsula do relogio: o conteudo acende quando a caixa ja
// passou de ~80% do tamanho, sem texto cortado na borda (MOVIMENTO.md, regra 6).
// Fechando, sai primeiro e a caixa encolhe vazia.
// Na ida, anim_saida. Na volta a mesma curva ficaria parada nos primeiros
// quadros, e a tecla precisa responder ja (MOVIMENTO 7): o texto comeca a sair
// no primeiro quadro, a caixa encolhe depois, e o que so apaga sai depressa.
static int folhaSaindo;
static float folhaDe = 1.0f;   // a abertura no instante em que a saida comecou
// Quanto falta da saida, de 1 (comecando) a 0. Fechada no meio da abertura, ela
// parte da pose em que estava, sem salto (MOVIMENTO 6).
static float folhaResta(float a) { return folhaDe > 0.01f ? anim_clamp(a / folhaDe, 0.0f, 1.0f) : 0.0f; }
static float folhaCurva(float a) {
  if (!folhaSaindo) return anim_saida(a);
  float k = folhaResta(a);
  return anim_saida(folhaDe) * k * k;
}
static float folhaEntra(float a) {
  // Saindo, o conteudo encolhe com a folha (folhaEscalar) e apaga em ~80 ms,
  // antes de a caixa ficar pequena: nada de texto miudo e ilegivel viajando.
  if (folhaSaindo) {
    float k = folhaResta(a);
    return anim_clamp((folhaDe - 0.4f) / 0.4f, 0.0f, 1.0f) * anim_clamp((k * k - 0.4f) / 0.5f, 0.0f, 1.0f);
  }
  return anim_clamp((a - 0.4f) / 0.4f, 0.0f, 1.0f);
}
// O conteudo cresce e encolhe junto com a folha, preso no alto e a direita,
// como nas folhas do guia: desenhado no lugar final, o comeco das linhas saia
// cortado pela esquerda. A hora nao escala: e a capsula.
static int folhaEscalar(GfxRect r) {
  if (r.w >= 639.0f || gfx_transformado()) return 0;
  gfx_transformar(r.x + r.w, r.y, r.w / 640.0f, 0.0f, 0.0f);
  return 1;
}
static float folhaHora(float a) {
  char h[16];
  GfxTransforma t = gfx_transforma_ler();
  float x;
  plrilha_hora_atual(h, sizeof h);
  gfx_sem_transformar();
  x = rel_desenhar(1872.0f + CL_DX - REL_PAD, REL_YC, h, a);
  // Nascendo da capsula, o "Termina as" dela apaga em ~80 ms; voltando para
  // ela, acende no fim do recolhimento (a ilha ja entra com ele).
  if (deCapsula() && vis < 0.3f) plrilha_fim_desenhar(capsulaFim, x, REL_YC, 1.0f - vis / 0.3f);
  else if (capsulaEstava && paraCapsula() && vis < 0.4f) plrilha_fim_desenhar(capsulaFim, x, REL_YC, 1.0f - vis / 0.4f);
  gfx_transforma_por(t);
  return x;
}
static void cabecalhoDir(const char *titulo, float a, float k) {
  float x = folhaHora(cabHoraCheia ? 1.0f : a), dx = CL_DX;
  tx(txt_papel_vod(28, 700), titulo, NV_C_TEXT_PRIMARY, 1260.0f + dx, 46.0f, x - 1280.0f - dx, a * k);   // a hora fica: e a capsula
  gfx_cor((GfxRect){ 1232.0f + dx, 95.0f, 640.0f, 1.0f }, 0.0f, 1, 1, 1, 0.08f * a * k);
}
// `t3`: segunda linha do apoio, quando ele nao cabe em uma (a linha cresce 22).
static void linhaDir(float y, float f, const GuiaListaCanal *c, const char *icone, const char *t1, const char *t2, const char *t3, int pino, float a) {
  float k1 = tomFoco(f), h = t3 ? 106.0f : 84.0f, meio = y + (h - 52.0f) * 0.5f;
  GfxRect r = { 1260.0f + CL_DX, y, 584.0f, h };
  fundoLinha(r, 18.0f, 0.06f, f, a);
  if (c) placa(c, 1274.0f + CL_DX, meio, f, a);
  else {
    float v = viraTinta(f), cx = anim_mistura(1.0f, tinta(), v);
    gfx_cor((GfxRect){ 1274.0f + CL_DX, meio, 52.0f, 52.0f }, 14.0f / 52.0f, cx, cx, cx, anim_mistura(0.08f, 1.0f, v) * a);
    { float ic = anim_mistura(1.0f, 1.0f - tinta(), v); gfx_icone((GfxRect){ 1288.0f + CL_DX, meio + 14.0f, 24.0f, 24.0f }, icone, ic, ic, ic, a); }
  }
  txFoco(txt_papel_vod(24, f > 0.5f ? 700 : 600), t1, f, 0.98f, 1346.0f + CL_DX, y + 15.0f, pino ? 430.0f : 480.0f, a);
  txFoco(txt_papel_vod(18, 500), t2, f, 0.88f, 1346.0f + CL_DX, y + 47.0f, pino ? 430.0f : 480.0f, a);
  if (t3) txFoco(txt_papel_vod(18, 500), t3, f, 0.88f, 1346.0f + CL_DX, y + 70.0f, pino ? 430.0f : 480.0f, a);
  if (pino) gfx_icone((GfxRect){ 1796.0f + CL_DX, meio + 14.0f, 24.0f, 24.0f }, "aj_pin", k1, k1, k1, a);
}
// Recentes e as opcoes de um deles: a folha que cresce da capsula do relogio.
static char opcNome[160];   // o canal das opcoes (os ponteiros da lista so valem ate ela mudar)
static int opcFixo;
static const char *opcApoio(int k) {
  return k ? i18n("Volta quando você assistir de novo")
           : i18n(opcFixo ? "Volta para a ordem dos recentes" : "Fica sempre no começo dos recentes. Até três canais");
}
// Onde quebrar o apoio que nao cabe numa linha (outros idiomas): no ultimo
// espaco que cabe ou, sem espaco (japones, chines), no ultimo caractere.
static size_t opcQuebra(const char *s) {
  TxtEstilo e = txt_papel_vod(18, 500);
  TxtFamilia fam = txt_fonte_interface();
  char l[256];
  size_t n = strlen(s), espaco = 0, letra = 0;
  if (txt_largura_familia(e, s, fam) <= 480) return 0;
  for (size_t i = 1; i < n && i < sizeof l; i++) {
    if (((unsigned char)s[i] & 0xC0) == 0x80) continue;
    memcpy(l, s, i); l[i] = 0;
    if (txt_largura_familia(e, l, fam) > 480) break;
    if (s[i] == ' ') espaco = i; else letra = i;
  }
  return espaco * 2 > letra ? espaco : letra;
}
static void opcoesCorpo(float e) {
  static char donoOpc;   // o foco acende no lugar (foco_vivo)
  float y = 115.0f;
  for (int k = 0; k < 2; k++) {
    const char *s = opcApoio(k), *s2 = NULL;
    char um[256];
    size_t q = opcQuebra(s);
    if (q && q < sizeof um) { memcpy(um, s, q); um[q] = 0; s2 = s + q + (s[q] == ' '); s = um; }
    linhaDir(y, foco_vivo(&donoOpc, k, focoOpc == k), NULL, k ? "aj_minus" : opcFixo ? "aj_pin-off" : "aj_pin",
             k ? i18n("Tirar da lista") : i18n(opcFixo ? "Tirar do topo" : "Fixar no topo"), s, s2, 0, e);
    y += s2 ? 114.0f : 92.0f;
  }
}
static void recentesCorpo(float e, int alvo) {
  static char donoRec;
  GuiaListaCanal c;
  int i;
  for (i = 0; i < nRec; i++) {
    EpgProg p;
    char q[48], s[200];
    int tem;
    if (!guia_lista_canal(rec[i], &c)) continue;
    tem = guia_programa_agora(c.id, time(NULL), &p) && p.titulo;
    if (i == recUltimo) snprintf(q, sizeof q, "%s", i18n("último canal"));
    else if (mesmoCanal(c.id, c.base, idNoAr(), baseNoAr())) snprintf(q, sizeof q, "%s", i18n("Assistindo"));
    else quando(q, sizeof q, guia_recente_quando(c.id));
    if (tem) snprintf(s, sizeof s, "%s \xc2\xb7 %s", c.nome, q); else snprintf(s, sizeof s, "%s", q);
    linhaDir(115.0f + 92.0f * (float)i, foco_vivo(&donoRec, i, i == focoRec), &c, NULL, tem ? p.titulo : c.nome, s, NULL, guia_recente_fixo(c.id), e);
    if (alvo) ponteiro_alvo(1260.0f + CL_DX, 115.0f + 92.0f * (float)i, 584.0f, 84.0f, focarRec, ativarRec, i, 0);
  }
  if (nRec) tx(txt_papel_vod(18, 500), i18n("Segure OK para fixar ou tirar um canal"), NV_C_GLASS_FG_88, 1260.0f + CL_DX, 123.0f + 92.0f * (float)nRec, 584.0f, e);
  else {
    tx(txt_papel_vod(28, 700), i18n("Nenhum canal recente"), NV_C_TEXT_PRIMARY, 1264.0f + CL_DX, 123.0f, 576.0f, e);
    tx(txt_papel_vod(21, 500), i18n("O que você assistir por mais de 10 s fica aqui."), NV_C_GLASS_FG_88, 1264.0f + CL_DX, 170.0f, 576.0f, e);
    plrui_botao(1264.0f + CL_DX, 218.0f, i18n("Ver canais"), "aj_list", 1.0f, e);
    if (alvo) ponteiro_alvo(1264.0f + CL_DX, 218.0f, 200.0f, 56.0f, NULL, ativarRec, 0, 0);
  }
}
// De Recentes para as opcoes (e de volta) a folha e a mesma: a altura anda ate
// o tamanho novo, e o texto antigo sai em 80 ms antes de o novo entrar
// (MOVIMENTO 5 e 6). Antes ela trocava num corte.
static void direitaDesenhar(int m, float a) {
  static int modoAqui, modoAntes;
  static float altura, troca = 1000.0f;
  static unsigned visto;
  float e = anim_saida(a), g = folhaCurva(a), h, hc;
  GuiaListaCanal c;
  if (m == M_OPCOES && guia_lista_canal(rec[focoRec], &c)) {
    snprintf(opcNome, sizeof opcNome, "%s", c.nome);
    opcFixo = guia_recente_fixo(c.id);
  }
  h = m == M_OPCOES ? 288.0f + (opcQuebra(opcApoio(0)) ? 22.0f : 0.0f) + (opcQuebra(opcApoio(1)) ? 22.0f : 0.0f)
      : nRec ? 92.0f * (float)nRec + 138.0f : 279.0f;
  if (anim_quadro_id - visto > 2u || a < 0.05f || ajustes_animacoes_reduzidas()) {
    modoAqui = m; altura = h; troca = 1000.0f;
  } else if (anim_quadro_id != visto) {
    if (m != modoAqui) { modoAntes = modoAqui; modoAqui = m; troca = 0.0f; }
    // Crescendo, a caixa sai na hora; encolhendo, o texto antigo apaga antes de
    // a borda chegar nele (como o painel do jogo). Antes a dica era cortada no
    // primeiro quadro.
    if (h >= altura || troca >= 60.0f) altura += (h - altura) * anim_fracao_quadro(h > altura ? 0.25f : 0.18f);
    troca += anim_dt_quadro * 1000.0f;
  }
  visto = anim_quadro_id;
  int capsula = deCapsula() || paraCapsula();
  float sai = anim_clamp(1.0f - troca / 80.0f, 0.0f, 1.0f), entra = anim_suave((troca - 40.0f) / 110.0f);
  int escala;
  { GfxRect r = folhaDireita(g, altura);
    hc = r.h;
    gfx_veu_css((GfxRect){ 960.0f + CL_DX, 0, 960.0f, NV_VTELA_H }, 3, 0.0f, 1.0f, 0.66f * e);
    folha(r, capsula ? 1.0f : 1.0f - (1.0f - e) * (1.0f - e));
    gfx_recorte(r.x, r.y, r.w, r.h);
    escala = folhaEscalar(r); }
  float og = gfx_opacidade_grupo, k = folhaEntra(a);
  { float dx = CL_DX, x = folhaHora(capsula ? 1.0f : e);
    if (sai > 0.0f) tx(txt_papel_vod(28, 700), modoAntes == M_OPCOES ? opcNome : i18n("Recentes"), NV_C_TEXT_PRIMARY, 1260.0f + dx, 46.0f, x - 1280.0f - dx, e * k * sai);
    tx(txt_papel_vod(28, 700), m == M_OPCOES ? opcNome : i18n("Recentes"), NV_C_TEXT_PRIMARY, 1260.0f + dx, 46.0f, x - 1280.0f - dx, e * k * entra);
    gfx_cor((GfxRect){ 1232.0f + dx, 95.0f, 640.0f, 1.0f }, 0.0f, 1, 1, 1, 0.08f * e * k); }
  if (sai > 0.0f) {
    gfx_opacidade_grupo = og * k * sai;
    if (modoAntes == M_OPCOES) opcoesCorpo(e); else recentesCorpo(e, 0);
  }
  gfx_opacidade_grupo = og * k * entra;
  if (m == M_OPCOES) opcoesCorpo(e); else recentesCorpo(e, 1);
  if (escala) gfx_sem_transformar();
  gfx_sem_recorte();
  gfx_opacidade_grupo = og;
}
static char donoPin;   // teclas, duracao e acoes do PIN acendem no lugar
static void pinTecla(int i, GfxRect r, const char *icone, const char *s, int corpo, float a) {
  float f = foco_vivo(&donoPin, i, pinFoco == i), t = tomFoco(f), raio = i < 12 ? 12.0f : 28.0f;
  TxtLinha l = txt_linha(txt_papel_vod(corpo, f > 0.5f ? 700 : 500), s, 255, 255, 255, 255);
  float x = r.x + (r.w - (float)l.w - (icone ? 27.0f : 0.0f)) * 0.5f;
  fundoLinha(r, raio, 0.07f, f, a);
  if (icone) { gfx_icone((GfxRect){ x, r.y + (r.h - 19.0f) * 0.5f, 19.0f, 19.0f }, icone, t, t, t, a); x += 27.0f; }
  txt_desenhar_tom(l, x, r.y + (r.h - (float)l.h) * 0.5f, t, t, t, a);
}
static void pinFocar(int i, int b) { (void)b; if (modo == M_PIN) pinFoco = i; }
static void pinClicar(int i, int b) { pinFocar(i, b); if (modo == M_PIN) pinAtivar(i); }
static int pinSemAlvo;   // folha do PIN saindo
static void pinAlvo(int i, GfxRect r) { if (!pinSemAlvo) ponteiro_alvo(r.x, r.y, r.w, r.h, pinFocar, pinClicar, i, 0); }
// O-25: a folha nasce da capsula do relogio, com a lista atras.
static void pinDesenhar(float a) {
  float e = anim_saida(a);
  GuiaListaCanal c;
  char s[180];
  int i, n = (int)strlen(pin);
  GfxRect r;
  if (!nLista || !guia_lista_canal(lista[foco], &c)) return;
  // O PIN nasce da capsula em repouso (da lista ela esta so com a hora).
  { float g = folhaCurva(a), w = anim_mistura(REL_W, 640.0f, g);
    r = (GfxRect){ 1872.0f + CL_DX - w, anim_mistura(REL_TOPO, 31.0f, g), w, anim_mistura(REL_H, 716.0f, g) }; }
  // Nascendo da lista ou voltando para ela, a capsula continua: a superficie e a
  // hora ficam cheias, e so a folha inteira fechando e que apaga.
  folha(r, modo || paraCapsula() ? 1.0f : 1.0f - (1.0f - e) * (1.0f - e));
  gfx_recorte(r.x, r.y, r.w, r.h);
  int escala = folhaEscalar(r);
  float og = gfx_opacidade_grupo, ke = folhaEntra(a);
  cabHoraCheia = modo || paraCapsula();
  cabecalhoDir(i18n("PIN do perfil"), e, ke);
  cabHoraCheia = 0;
  gfx_opacidade_grupo = og * ke;
  snprintf(s, sizeof s, i18n("Liberar %s"), c.nome);
  tx(txt_papel_vod(28, 700), s, NV_C_TEXT_PRIMARY, 1260.0f + CL_DX, 120.0f, 584.0f, e);
  tx(txt_papel_vod(21, 400), pinErro == 1 ? i18n("PIN incorreto") : pinErro ? i18n("Não foi possível verificar o PIN")
     : pinEspera ? i18n("Verificando…") : i18n("Use o mesmo PIN do perfil."),
     pinErro ? NV_C_PRESSURE_CRIT : NV_C_GLASS_FG_88, 1260.0f, 161.0f, 584.0f, e);
  for (i = 0; i < 4; i++) {
    GfxRect q = { 1368.0f + CL_DX + 96.0f * (float)i, 205.0f, 80.0f, 72.0f };
    gfx_cor(q, 16.0f / 72.0f, 1, 1, 1, 0.07f * e);
    if (i == n) gfx_anel(q, 16.0f / 72.0f, 2.0f, 1, 1, 1, e);
    if (i < n) gfx_cor((GfxRect){ q.x + 33.0f, q.y + 29.0f, 14.0f, 14.0f }, 0.5f, 1, 1, 1, e);
  }
  for (i = 0; i < 12; i++) {
    GfxRect q = { 1260.0f + CL_DX + 198.0f * (float)(i % 3), 297.0f + 68.0f * (float)(i / 3), 188.0f, 58.0f };
    if (i < 9) snprintf(s, sizeof s, "%d", i + 1);
    else snprintf(s, sizeof s, "%s", i == 9 ? i18n("Limpar") : i == 10 ? "0" : i18n("Apagar"));
    pinTecla(i, q, NULL, s, i < 9 || i == 10 ? 26 : 20, e);
    pinAlvo(i, q);
  }
  { GfxRect q = { 1260.0f + CL_DX, 579.0f, 584.0f, 64.0f };
    float f = foco_vivo(&donoPin, 12, pinFoco == 12), t = tomFoco(f);
    fundoLinha(q, 16.0f, 0.0f, f, e);
    gfx_cor((GfxRect){ 1272.0f + CL_DX, 589.0f, 44.0f, 44.0f }, 13.0f / 44.0f, t, t, t, 0.1f * e);
    gfx_icone((GfxRect){ 1283.0f + CL_DX, 600.0f, 23.0f, 23.0f }, "aj_clock-3", t, t, t, e);
    txFoco(txt_papel_vod(22, f > 0.5f ? 700 : 500), i18n("Manter liberado"), f, 0.98f, 1332.0f + CL_DX, 597.0f, 340.0f, e);
    if (pinHoras == 1) snprintf(s, sizeof s, "%s", i18n("1 hora")); else snprintf(s, sizeof s, i18n("%d horas"), pinHoras);
    txFoco(txt_papel_vod(18, 500), s, f, 0.88f, 1788.0f + CL_DX - (float)txt_largura(txt_papel_vod(18, 500), s), 600.0f, 200.0f, e);
    gfx_icone((GfxRect){ 1804.0f + CL_DX, 601.0f, 20.0f, 20.0f }, "aj_chevron-right", t, t, t, 0.66f * e);
    pinAlvo(12, q); }
  { const char *ok = i18n("Confirmar"), *nao = i18n("Cancelar");
    float w1 = (float)txt_largura(txt_papel_vod(22, 700), ok) + 59.0f, w2 = (float)txt_largura(txt_papel_vod(22, 700), nao) + 59.0f;
    GfxRect q1 = { 1260.0f + CL_DX, 663.0f, w1, 56.0f }, q2 = { 1272.0f + CL_DX + w1, 663.0f, w2, 56.0f };
    pinTecla(PIN_CONFIRMAR, q1, "aj_check", ok, 22, e); pinAlvo(PIN_CONFIRMAR, q1);
    pinTecla(14, q2, "aj_x", nao, 22, e); pinAlvo(14, q2); }
  if (escala) gfx_sem_transformar();
  gfx_sem_recorte();
  gfx_opacidade_grupo = og;
}
// O-19: numero, nome e programa no canto de baixo.
static void faixaDesenhar(float a) {
  GuiaListaCanal c;
  EpgProg p;
  char s[240];
  float e = anim_saida(a), x = 224.0f, y = 12.0f * (1.0f - e) + CL_DY;
  time_t t = time(NULL);
  int i;
  static int idx = -1; static char idxId[80], idxBase[NV_ADDON_URL_MAX]; static unsigned rev;
  if (strcmp(idxId, idNoAr()) || strcmp(idxBase, baseNoAr()) || rev != guia_lista_revisao()) {
    rev = guia_lista_revisao(); idx = -1;
    snprintf(idxId, sizeof idxId, "%s", idNoAr());
    snprintf(idxBase, sizeof idxBase, "%s", baseNoAr());
    for (i = 0; i < guia_lista_total(); i++) if (guia_lista_canal(i, &c) && mesmoCanal(c.id, c.base, idxId, idxBase)) { idx = i; break; }
  }
  if (idx < 0 || !guia_lista_canal(idx, &c)) return;
  gfx_veu_css((GfxRect){ 0, 700.0f + CL_DY, NV_VTELA_W, 380.0f }, 0, 0.0f, 1.0f, 0.7f * e);
  guia_logo_placa(c.logo, c.nome, (GfxRect){ 96.0f, 892.0f + y, 104.0f, 104.0f }, 28.0f, 0.0f, 0.0f, e);
  if (c.numero > 0) {
    snprintf(s, sizeof s, "%d", c.numero);
    x += tx(TXT_PAPEL_T44, s, NV_C_GLASS_FG_88, x, 900.0f + y, 300.0f, e) + 14.0f;
  }
  tx(TXT_VOD_44B, c.nome, NV_C_TEXT_PRIMARY, x, 900.0f + y, 1728.0f + CL_DX - x, e);
  if (player_carregando() && SDL_GetTicks() - faixaDesde > 3000u) snprintf(s, sizeof s, "%s", i18n("Sintonizando…"));
  else if (guia_programa_agora(c.id, t, &p) && p.titulo) {
    int k = snprintf(s, sizeof s, "%s \xc2\xb7 ", p.titulo);
    if (k > 0 && k < (int)sizeof s) snprintf(s + k, sizeof s - (size_t)k, i18n("faltam %d min"), (int)((p.fim - t + 59) / 60));
  } else snprintf(s, sizeof s, "%s", i18n("Sem programação"));
  tx(TXT_VOD_24M, s, NV_C_GLASS_FG_88, 224.0f, 958.0f + y, 1500.0f + CL_DX, e);
}
static void meio(const char *s, TxtEstilo e, unsigned tok, float x, float y, int alinha, float a) {
  TxtLinha l = txt_linha(e, s, GFX_TOK_BYTES(tok), 255);
  txt_desenhar_alpha(l, x - (alinha == 0 ? (float)l.w * 0.5f : alinha < 0 ? (float)l.w : 0.0f), y, a * GFX_TOK_A(tok));
}
// O-17: uma vez por aparelho, no primeiro canal que ficou no ar.
static void atalhosDesenhar(float a) {
  static const struct { const char *n, *d, *ic; float x, y, ix, iy; int al; } P[4] = {
    { "Controles", "pausar, áudio, legendas", "aj_chevron-up", 960, 258, 940, 392, 0 },
    { "Guia", "o que passa agora e depois", "aj_chevron-down", 960, 702, 940, 608, 0 },
    { "Canais", "a imagem acompanha a lista", "aj_chevron-left", 760, 482, 832, 500, -1 },
    { "Recentes", "os canais que você viu", "aj_chevron-right", 1160, 482, 1048, 500, 1 } };
  float e = folhaCurva(a), mx = CL_DX * 0.5f, my = CL_DY * 0.5f;
  int i, troca = canallista_setas_canal();
  gfx_cor((GfxRect){ 0, 0, NV_VTELA_W, NV_VTELA_H }, 0.0f, 0, 0, 0, 0.78f * e);
  gfx_cor((GfxRect){ 810.0f + mx, 370.0f + my, 300.0f, 300.0f }, 0.5f, COR(NV_C_HOME21_C_292E38) * e);
  gfx_cor((GfxRect){ 902.0f + mx, 462.0f + my, 116.0f, 116.0f }, 0.5f, GFX_TOK_RGB(NV_C_GLASS_TINTA), e);
  { TxtLinha ok = txt_linha_bruta(txt_papel_vod(28, 700), "OK", GFX_TOK_BYTES(NV_C_TEXT_PRIMARY), 255);   // tecla: sem traducao
    txt_desenhar_alpha(ok, 960.0f + mx - (float)ok.w * 0.5f, 503.0f + my, e * GFX_TOK_A(NV_C_TEXT_PRIMARY)); }
  for (i = 0; i < 4; i++) {
    gfx_icone((GfxRect){ P[i].ix + mx, P[i].iy + my, 40.0f, 40.0f }, P[i].ic, 1, 1, 1, e);
    const char *nm = !troca || i > 1 ? P[i].n : i ? "Próximo canal" : "Canal anterior";
    const char *ds = !troca || i > 1 ? P[i].d : "na ordem da lista";
    meio(i18n(nm), txt_papel_vod(36, 700), NV_C_TEXT_PRIMARY, P[i].x + mx, P[i].y + my, P[i].al, e);
    meio(i18n(ds), txt_papel_vod(22, 500), NV_C_GLASS_FG_88, P[i].x + mx, P[i].y + 48.0f + my, P[i].al, e);
  }
  meio(i18n(troca ? "Segure OK para voltar ao último canal. Voltar abre o Guia."
                  : "Segure OK para voltar ao último canal. Segure para cima ou para baixo para mudar de canal."),
       txt_papel_vod(22, 500), NV_C_GLASS_FG, 960.0f + mx, 850.0f + my, 0, e);
}
void canallista_desenhar(Uint32 agora) {
  int m = modo ? modo : saiModo;
  (void)agora;
  if (faixaA > 0.004f && guia_lista_revisao()) { ESCALA_INI(); faixaDesenhar(faixaA); ESCALA_FIM(); }
  if (jgGol.a > 0.004f && !modo) { ESCALA_INI(); plrilha_suprimir_quadro(); folhaSaindo = jgGol.saindo; folhaDe = jgGol.de; jgGolDesenhar(); ESCALA_FIM(); }
  if (!m || vis <= 0.004f || (m != M_ATALHOS && !guia_lista_revisao())) return;
  ESCALA_INI();
  if (modo) ponteiro_camada();
  folhaSaindo = !modo || voltando;
  folhaDe = saiDe;
  if (m == M_LISTA || m == M_PIN) listaDesenhar(vis);
  if (m == M_PIN) ponteiro_camada();
  // Saindo para a lista, o PIN encolhe de volta para a capsula (sem ponteiro).
  if (m == M_PIN || (m == M_LISTA && pinA > 0.004f)) {
    plrilha_suprimir_quadro(); pinSemAlvo = m != M_PIN;
    // De volta a lista, a capsula do relogio renasce no lugar, sem segunda entrada.
    if (modo) plrilha_nascer_com_hora((GfxRect){ 1872.0f + CL_DX - REL_W, REL_TOPO, REL_W, REL_H });
    folhaSaindo = !modo || m != M_PIN; folhaDe = modo ? pinDe : fminf(pinDe, saiDe);
    pinDesenhar(fminf(pinA, vis));
  }
  if (m == M_LISTA || m == M_PIN) { ESCALA_FIM(); return; }
  if (m != M_ATALHOS && paraCapsula()) plrilha_nascer_com_hora(capsulaCaixa());
  if (m == M_ATALHOS) { plrilha_suprimir_quadro(); atalhosDesenhar(vis); }
  else if (m == M_JOGO || m == M_JUNTOS) { plrilha_suprimir_quadro(); jogoOuJuntosDesenhar(vis); }
  else { plrilha_suprimir_quadro(); direitaDesenhar(m, vis); }
  ESCALA_FIM();
}
