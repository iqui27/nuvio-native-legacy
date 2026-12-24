#define NV_TXT_TELA
#include "rewatchui.h"
#include "tela21.h"
#include "botoes.h"
#include "teclavoltar.h"
#include "movimento.h"
#include "rewatch.h"
#include "ctxmenu.h"
#include "descoberta.h"
#include "progresso.h"
#include "trakt.h"
#include "syncprog.h"
#include "sessao.h"
#include "perfis.h"
#include "sync.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "ilha.h"
#include "ajustes.h"
#include "dethero.h"
#include "plracao.h"
#include "plrcurva.h"
#include "okgesto.h"
#include "detrotulo.h"
#include "nv_tokens.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static CatItem rwItem;
static int rwAberta, rwFoco, rwArmado, rwOrigem, rwAlvoT, rwAlvoE, rwPedido, rwFim, rwConflito;
static char rwTocarId[64];
static CtxLinha rwLinhas[3];
static int rwN;
static float rwEntrada, rwEntradaV, rwForma, rwFormaV, rwAnimFoco[3];
static Uint32 rwQuadro;
static PlrBorda rwBorda;       // a seta alem do ultimo botao
#define RW_LARGURA 1040.0f
#define RW_ALTURA(topo) ((topo) + 252 + rwN * (BOTAO_H_PRIMARIO + T21_CTRL_GAP))

void rewatchui_abrir(const CatItem *ci, int de, int t, int e) {
  if (!ci || strcmp(ci->tipo,"series") || !ci->imdb[0]) return;
  rwItem = *ci; rwOrigem = de; rwAlvoT = t; rwAlvoE = e;
  rwFim = rewatch_ativa(rwItem.imdb);
  rwConflito = !rwFim && rwItem.progresso > 0 && rwItem.progresso < 90;
  rwAberta = 1; rwFoco = rwArmado = 0;
  // Reopening while the exit still plays keeps its progress: it reverses.
  if (rwEntrada < .005f) {
    rwEntrada = rwEntradaV = rwForma = rwFormaV = 0; rwQuadro = SDL_GetTicks();
    memset(rwAnimFoco, 0, sizeof rwAnimFoco);
  }
  rwN = 0;
  if (rwFim) rwLinhas[rwN++] = (CtxLinha){"Encerrar reassistida", "aj_x"};
  else {
    rwLinhas[rwN++] = (CtxLinha){rwConflito ? "Manter e reassistir junto" : "Começar a reassistir", "aj_play"};
    if (rwConflito) rwLinhas[rwN++] = (CtxLinha){"Trocar retomada por reassistida", "aj_layers"};
  }
  rwLinhas[rwN++] = (CtxLinha){"Cancelar", "aj_x"};
}
int rewatchui_aberta(void) { return rwAberta; }
typedef struct {
  char id[64], chave[64], conta[96];
  int perfil;
  unsigned long long credencial;
} RwRemover;
static int rwRemoverAtual(const RwRemover *r) {
  return r->perfil == perfis_ativo() && !strcmp(r->conta,sessao_usuario()) &&
         r->credencial == trakt_credencial_geracao();
}
static void *rwRemover(void *u) {
  RwRemover *r = u;
  if (rwRemoverAtual(r)) trakt_playback_remover(r->id);
  if (rwRemoverAtual(r)) syncprog_remover(r->chave);
  free(r);
  return NULL;
}
static void rwEscolher(void) {
  if (rwFoco == rwN-1) { rwAberta=0; return; }
  if (rwFim) rewatch_encerrar(rwItem.imdb);
  else {
    if (rwConflito && rwFoco == 1) {
      RwRemover *r = calloc(1,sizeof *r);
      pthread_t th;
      if (!r) return;
      snprintf(r->conta,sizeof r->conta,"%s",sessao_usuario());
      r->perfil = perfis_ativo();
      r->credencial = trakt_credencial_geracao();
      prog_chave(r->id,sizeof r->id,rwItem.imdb,rwItem.temporada,rwItem.episodio);
      prog_chave(r->chave,sizeof r->chave,rwItem.imdb,rwItem.temporada,rwItem.episodio);
      // Sem fio nao apagamos o ponto local nem iniciamos a troca.
      if (pthread_create(&th,NULL,rwRemover,r)) { free(r); return; }
      pthread_detach(th);
      desc_tirar_continuar(rwItem.imdb,rwItem.temporada,rwItem.episodio);
    }
    rewatch_iniciar(rwItem.imdb,rwOrigem);
    if (rwAlvoT > 0 && rwAlvoE > 0) rewatch_parcial(rwItem.imdb,rwAlvoT,rwAlvoE,1);
    snprintf(rwTocarId,sizeof rwTocarId,"%s",rwItem.imdb);
    rwPedido=1;
  }
  sync_sujar_progresso();
  desc_refazer_continuar();
  rwAberta=0;
}
void rewatchui_evento(const SDL_Event *ev) {
  SDL_Keycode k=ev->key.keysym.sym;
  if (!rwAberta) return;
  if (ev->type==SDL_KEYUP && (k==SDLK_RETURN || k==SDLK_KP_ENTER)) {
    if (rwArmado) { rwArmado=0; rwEscolher(); }
    return;
  }
  if (ev->type!=SDL_KEYDOWN) return;
  if (k==SDLK_RETURN || k==SDLK_KP_ENTER) { if (!ev->key.repeat) rwArmado=1; }
  else if (k==SDLK_UP && rwFoco>0) rwFoco--;
  else if (k==SDLK_DOWN && rwFoco+1<rwN) rwFoco++;
  else if (k==SDLK_UP || k==SDLK_DOWN) plrBordaBater(&rwBorda,0,k==SDLK_DOWN ? 1 : -1);
  else if (nv_tecla_voltar(ev)) rwAberta=rwArmado=0;
}
static void rwFocar(int a,int b) { (void)b; if (a>=0 && a<rwN) rwFoco=a; }
static void rwFora(int a,int b) { (void)a; (void)b; rwAberta=0; }
// Body of the sheet. In the clock island `u` is set: the header strip belongs
// to the clock and `r` follows the island shape; the pointer targets use it.
static void rwCorpo(GfxRect r, float a, void *u) {
  float dy = u ? NV_ILHA_H : 0;
  if (a < .01f) return;
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= a;
  plrui_kicker(i18n("Reassistir do início"), r.x + 48, r.y + dy + 36, 243, 242, 239, .55f);
  txt_desenhar(txt_linha(TXT_ILHA_TITULO, rwFim ? "Encerrar reassistida" : "Reassistir do início",
                         243, 242, 239, 255), r.x + 48, r.y + dy + 76);
  txt_bloco(TXT_ILHA_CORPO, rwFim ? "Os plays enviados ficam no histórico." :
             "Cada episódio revisto gera um novo play. O histórico fica.",
             243, 242, 239, r.x + 48, r.y + dy + 140, r.w - 96, 32, .65f, 2);
  if (rwAberta && a > .5f) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, rwFora, 0, 0);
    ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  }
  for (int i = 0; i < rwN; i++) {
    GfxRect button = {r.x + 48, r.y + dy + 232 + i * (BOTAO_H_PRIMARIO + T21_CTRL_GAP),
                      r.w - 96, BOTAO_H_PRIMARIO};
    // Botao da largura da folha: nao cresce, afunda com o OK e cede na ponta.
    int sel = rwAberta && rwFoco == i;
    GfxTransforma pose = plrItemIni(button, foco_vivo_toque(rwAnimFoco, i, sel), &rwBorda, sel);
    botao_pilula(button, rwLinhas[i].rot, rwLinhas[i].icone, rwAnimFoco[i], 1, 1, 1);
    gfx_transforma_por(pose);
    if (rwAberta && a > .5f) ponteiro_alvo(button.x, button.y, button.w, button.h, rwFocar, NULL, i, 0);
  }
  gfx_opacidade_grupo = opacity;
}
void rewatchui_desenhar(void) {
  Uint32 now = SDL_GetTicks();
  float dt = fminf((now - rwQuadro) / 1000.0f, .05f);
  rwQuadro = now;
  if (!rwAberta && rwEntrada < .005f) return;
  rwEntrada = plrChegaSai(&rwEntradaV, rwEntrada, rwAberta, dt);
  rwForma = rwAberta ? mov_mola_assenta(&rwFormaV, rwForma, 1, dt, MOV_FOLHA)
                     : mov_mola_assenta(&rwFormaV, rwForma, 0, dt, MOV_SAIR);
  for (int i = 0; i < rwN; i++)
    rwAnimFoco[i] = anim_mola(rwAnimFoco[i], rwAberta && rwFoco == i, dt, NV_MOLA_FOCO);
  float ix, iy, iw, ih;
  if (ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih)) {
    // The shared island owns shape, shadow and exit; it replays the last body.
    if (rwAberta) ilha_corpo(RW_LARGURA, RW_ALTURA(NV_ILHA_H), rwCorpo, rwLinhas);
    return;
  }
  TXT_INI();
  float x, w; t21_inicio(&x, &w);
  float width = fminf(w, RW_LARGURA), height = RW_ALTURA(0);
  GfxRect r = {x + (w - width) / 2, (NV_TELA_H - height) / 2, width, height};
  gfx_cor((GfxRect){0, 0, NV_TELA_W, NV_TELA_H}, 0, 0, 0, 0, T21_VEIL * rwEntrada);
  float opacity = gfx_opacidade_grupo;
  gfx_opacidade_grupo *= rwEntrada;
  gfx_transformar(r.x + r.w / 2, r.y + r.h / 2,
                   anim_mistura(T21_SHEET_SCALE, 1, rwForma), 0, 0);
  t21_ilha(r, T21_R_MODAL, 1);
  gfx_opacidade_grupo = opacity;
  rwCorpo(r, rwEntrada, NULL);
  gfx_sem_transformar();
  TXT_FIM();
}
int rewatchui_tocar(char *id,size_t tam,int *t,int *e) {
  if (!rwPedido) return 0;
  rwPedido=0;
  snprintf(id,tam,"%s",rwTocarId);
  *t=rwAlvoT; *e=rwAlvoE;
  return 1;
}

// ---- confirmacao "Play from the beginning?" (vcR3S) -----------------------
#define RWC_X     560.0f
#define RWC_Y     330.0f
#define RWC_W     800.0f
#define RWC_LEAD  1.4f
#define RWC_BOTAO_H 64.0f
#define RWC_TEXTO_LINHAS 3
// rwcArmado: a tecla fisica (okgesto_id) do OK descido aqui; rwcItem o botao
// focado nesse KEYDOWN.
static int rwcAberta, rwcFoco, rwcArmado, rwcItem, rwcPedido, rwcT, rwcE, rwcMin;
static PlrFileira rwcFileira;
static char rwcKicker[96], rwcRestante[32], rwcAlvo[64];

void rewatchui_confirmar_abrir(const char *alvo, const char *kicker, int restMin, int t, int e) {
  snprintf(rwcAlvo, sizeof rwcAlvo, "%s", alvo ? alvo : "");
  snprintf(rwcKicker, sizeof rwcKicker, "%s", kicker ? kicker : "");
  // Menos de uma hora: as frases com %dmin (en "22m"); uma hora ou mais: a
  // duracao curta de sempre ("1h05") nas frases com %s.
  rwcMin = restMin > 0 ? restMin : 0;
  rwcRestante[0] = 0;
  if (rwcMin >= 60) desc_duracao_min_curta(rwcMin, rwcRestante, sizeof rwcRestante);
  rwcT = t; rwcE = e;
  rwcAberta = 1; rwcFoco = RWC_BOTAO_RECOMECAR; rwcArmado = 0; rwcPedido = RWC_NADA;
}
int rewatchui_confirmar_aberta(void) { return rwcAberta; }
void rewatchui_confirmar_fechar(void) { rwcAberta = rwcArmado = 0; }
void rewatchui_confirmar_soltar_ok(void) { rwcArmado = 0; }
int rewatchui_confirmar_foco(void) { return rwcFoco; }
int rewatchui_confirmar_pedido(void) { int p = rwcPedido; rwcPedido = RWC_NADA; return p; }
int rewatchui_confirmar_alvo(char *alvo, size_t n, int *t, int *e) {
  if (alvo && n) snprintf(alvo, n, "%s", rwcAlvo);
  if (t) *t = rwcT;
  if (e) *e = rwcE;
  return rwcAlvo[0] != 0;
}
static void rwcEscolher(int botao) {
  rwcPedido = botao == RWC_BOTAO_RECOMECAR ? RWC_RECOMECAR : RWC_RETOMAR;
  rewatchui_confirmar_fechar();
}
void rewatchui_confirmar_evento(const SDL_Event *ev) {
  SDL_Keycode k;
  if (!rwcAberta || (ev->type != SDL_KEYDOWN && ev->type != SDL_KEYUP)) return;
  k = ev->key.keysym.sym;
  if (ev->type == SDL_KEYUP) {
    // So o OK descido aqui conta: o KEYUP do OK que abriu a modal nao escolhe.
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && rwcArmado && okgesto_id(ev) == rwcArmado)
      rwcEscolher(rwcItem);
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (!ev->key.repeat && !rwcArmado) { rwcArmado = okgesto_id(ev); rwcItem = rwcFoco; }
  } else if (rwcArmado && (k == SDLK_LEFT || k == SDLK_RIGHT)) return;   // o OK descido segura o botao
  else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    int d = k == SDLK_RIGHT ? 1 : -1, era = rwcFoco;
    rwcFoco = det_mover(rwcFoco, RWC_BOTOES, d);
    if (rwcFoco == era) plrFileiraBorda(&rwcFileira, d);
  }
  else if (nv_tecla_voltar(ev)) rewatchui_confirmar_fechar();
}
static void rwcFocar(int a, int b) { (void)b; if (rwcAberta) rwcFoco = a; }
static void rwcTocar(int a, int b) { (void)b; if (rwcAberta) rwcEscolher(a); }
static void rwcFora(int a, int b) { (void)a; (void)b; rewatchui_confirmar_fechar(); }

// As frases da confirmacao (texto e o botao Resume) para o alvo aberto.
static void rwcTextos(char *texto, size_t nt, char *retomar, size_t nr) {
  // Serie (tem EPISODIO: T0 e a temporada de especiais, ainda serie) ou filme
  // (sem episodio), com ou sem o tempo que falta: cada caso tem a sua frase.
  if (rwcE > 0) {
    if (rwcMin > 0 && rwcMin < 60)
      snprintf(texto, nt,
               i18n("Faltam %dmin. Recomeçar mantém T%d:E%d em Continuar assistindo até você passar do ponto antigo."),
               rwcMin, rwcT, rwcE);
    else if (rwcRestante[0])
      snprintf(texto, nt,
               i18n("Faltam %s. Recomeçar mantém T%d:E%d em Continuar assistindo até você passar do ponto antigo."),
               rwcRestante, rwcT, rwcE);
    else
      snprintf(texto, nt,
               i18n("Recomeçar mantém T%d:E%d em Continuar assistindo até você passar do ponto antigo."), rwcT, rwcE);
  } else if (rwcMin > 0 && rwcMin < 60)
    snprintf(texto, nt,
             i18n("Faltam %dmin. Recomeçar mantém este filme em Continuar assistindo até você passar do ponto antigo."),
             rwcMin);
  else if (rwcRestante[0])
    snprintf(texto, nt,
             i18n("Faltam %s. Recomeçar mantém este filme em Continuar assistindo até você passar do ponto antigo."),
             rwcRestante);
  else
    snprintf(texto, nt, "%s",
             i18n("Recomeçar mantém este filme em Continuar assistindo até você passar do ponto antigo."));
  if (rwcMin > 0 && rwcMin < 60) snprintf(retomar, nr, i18n("Retomar · faltam %dmin"), rwcMin);
  else if (rwcRestante[0]) snprintf(retomar, nr, i18n("Retomar · faltam %s"), rwcRestante);
  else snprintf(retomar, nr, "%s", i18n("Retomar"));
}
int rewatchui_confirmar_texto(char *texto, size_t nt, char *retomar, size_t nr) {
  if (!rwcAberta) return 0;
  rwcTextos(texto, nt, retomar, nr);
  return 1;
}

void rewatchui_confirmar_desenhar(float a) {
  const float pad = (float)NV_SP_COLUMNS, gap = (float)NV_SP_ITEMS, in = RWC_W - 2.0f * pad;
  char texto[384], retomar[96];
  const char *rot[RWC_BOTOES], *ico[RWC_BOTOES] = { "aj_rotate-ccw", "aj_play" };
  float hTexto, x, y;
  GfxRect p;
  int i;
  if (!rwcAberta || a <= 0.002f) return;
  rwcTextos(texto, sizeof texto, retomar, sizeof retomar);
  rot[RWC_BOTAO_RECOMECAR] = i18n("Recomeçar");
  rot[RWC_BOTAO_RETOMAR] = retomar;
  hTexto = dethero_paragrafo(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT, NV_C_GLASS_FG_88, 0, 0, in,
                             RWC_LEAD, texto, RWC_TEXTO_LINHAS, 0.0f);
  p.x = RWC_X; p.y = RWC_Y; p.w = RWC_W;
  p.h = 2.0f * pad + dethero_kicker(0, 0, rwcKicker, 0.0f) + gap +
        dethero_linha(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT, NV_C_GLASS_FG, 0, 0, in,
                      i18n("Assistir do começo?"), 0.0f) + gap + hTexto + gap + RWC_BOTAO_H;
  // Numa camada ampliada (escala de texto) a tela encolhe: centrado na
  // largura (560 em 1920) e sem passar da margem de baixo.
  p.x = (NV_TELA_W - p.w) * 0.5f;
  if (p.y + p.h > NV_TELA_H - (float)NV_SP_COLUMNS) p.y = NV_TELA_H - (float)NV_SP_COLUMNS - p.h;
  if (p.y < (float)NV_SP_COLUMNS) p.y = (float)NV_SP_COLUMNS;
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, rwcFora, 0, 0);
  ponteiro_alvo(p.x, p.y, p.w, p.h, NULL, NULL, 0, 0);
  dethero_veu_modal(a);
  dethero_painel(p, a);
  x = p.x + pad; y = p.y + pad;
  y += dethero_kicker(x, y, rwcKicker, a) + gap;
  y += dethero_linha(NV_TXT_TITLE_SIZE, NV_TXT_TITLE_WEIGHT, NV_C_GLASS_FG, x, y, in,
                     i18n("Assistir do começo?"), a) + gap;
  dethero_paragrafo(NV_TXT_BODY_L_SIZE, NV_TXT_BODY_L_WEIGHT, NV_C_GLASS_FG_88, x, y, in, RWC_LEAD,
                    texto, RWC_TEXTO_LINHAS, a);
  y += hTexto + gap;
  const MovFoco *mv = plrFileira(&rwcFileira, rwcFoco);
  for (i = 0; i < RWC_BOTOES; i++) {
    GfxRect r = { x, y, dethero_pilula((GfxRect){ 0 }, ico[i], rot[i], 0.0f, 0.0f), RWC_BOTAO_H };
    GfxTransforma pose = movfoco_ini(r, movfoco_pose(mv, i, MOVF_BOTAO));
    dethero_pilula(r, ico[i], rot[i], foco_vivo(&rwcFileira, i, i == rwcFoco), a);
    movfoco_fim(pose);
    ponteiro_alvo(r.x, r.y, r.w, r.h, rwcFocar, rwcTocar, i, 0);
    x += r.w + gap;
  }
}
