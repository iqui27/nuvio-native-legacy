#ifdef NV_TV_ATK
#include "leitor_tv.h"
#include "layout.h"
#include <atk/atk.h>
#include <atk-bridge.h>
#include <math.h>
#include <string.h>

enum { MAX_BOTOES = 64 }; // Busca: ate 48 caracteres e 5 acoes
typedef struct {
  int linha, coluna, foco;
  const char *nome;
  GfxRect rect;
} Botao;

typedef struct {
  AtkObject base;
  int indice, n;
  AtkObject **filhos;
  SDL_Rect limites;
  int foco;
} NoTv;
typedef AtkObjectClass NoTvClass;

static void componente(AtkComponentIface *iface);
static void acoes(AtkActionIface *iface);
G_DEFINE_TYPE_WITH_CODE(NoTv, no_tv, ATK_TYPE_OBJECT,
    G_IMPLEMENT_INTERFACE(ATK_TYPE_COMPONENT, componente)
    G_IMPLEMENT_INTERFACE(ATK_TYPE_ACTION, acoes))

int leitor_ativo;
static SDL_Window *janela;
static AtkObject *raiz, *painel, *botoes[MAX_BOTOES];
static Botao *quadro;
static const char *titulo, *texto;
static int total, despachando;
static LeitorAcao executar;

static int quantidade(AtkObject *obj) { return ((NoTv *)obj)->n; }
static int indice(AtkObject *obj) { return ((NoTv *)obj)->indice; }
static AtkObject *filho(AtkObject *obj, int i) {
  NoTv *no = (NoTv *)obj;
  return i >= 0 && i < no->n ? g_object_ref(no->filhos[i]) : NULL;
}

static AtkStateSet *estados(AtkObject *obj) {
  AtkStateSet *set = atk_state_set_new();
  if (obj != raiz && !atk_object_get_parent(obj)) {
    atk_state_set_add_state(set, ATK_STATE_DEFUNCT);
    return set;
  }
  atk_state_set_add_state(set, ATK_STATE_ENABLED);
  atk_state_set_add_state(set, ATK_STATE_SENSITIVE);
  atk_state_set_add_state(set, ATK_STATE_VISIBLE);
  atk_state_set_add_state(set, ATK_STATE_SHOWING);
  if (obj == painel) atk_state_set_add_state(set, ATK_STATE_ACTIVE);
  if (atk_object_get_role(obj) == ATK_ROLE_PUSH_BUTTON)
    atk_state_set_add_state(set, ATK_STATE_FOCUSABLE);
  if (((NoTv *)obj)->foco) atk_state_set_add_state(set, ATK_STATE_FOCUSED);
  return set;
}

static void no_tv_class_init(NoTvClass *classe) {
  classe->get_n_children = quantidade;
  classe->ref_child = filho;
  classe->get_index_in_parent = indice;
  classe->ref_state_set = estados;
}
static void no_tv_init(NoTv *no) { no->indice = -1; }

static void limites(AtkComponent *obj, int *x, int *y, int *w, int *h, AtkCoordType tipo) {
  SDL_Rect r = ((NoTv *)obj)->limites;
  int dx = 0, dy = 0;
  if (tipo == ATK_XY_SCREEN) SDL_GetWindowPosition(janela, &dx, &dy);
  *x = r.x + dx;
  *y = r.y + dy;
  *w = r.w;
  *h = r.h;
}

// So aceita o objeto ainda publicado, durante o bombeamento do quadro atual.
// Uma acao pode trocar o alfabeto inteiro. Revalidar no proximo desenho.
static gboolean agir(AtkObject *obj, int ativar) {
  int i = indice(obj);
  if (!despachando || !executar || i < 0 || i >= total || botoes[i] != obj ||
      SDL_GetKeyboardFocus() != janela) return FALSE;
  despachando = 0;
  return executar(quadro[i].linha, quadro[i].coluna, ativar);
}

static gboolean focar(AtkComponent *obj) { return agir(ATK_OBJECT(obj), 0); }
static gboolean ativar(AtkAction *obj, int i) { return i == 0 && agir(ATK_OBJECT(obj), 1); }
static int numAcoes(AtkAction *obj) { return atk_object_get_role(ATK_OBJECT(obj)) == ATK_ROLE_PUSH_BUTTON; }
static const char *nomeAcao(AtkAction *obj, int i) { return i == 0 && numAcoes(obj) ? "click" : NULL; }

static void componente(AtkComponentIface *iface) {
  iface->get_extents = limites;
  iface->grab_focus = focar;
}
static void acoes(AtkActionIface *iface) {
  iface->get_n_actions = numAcoes;
  iface->get_name = nomeAcao;
  iface->do_action = ativar;
}

static AtkObject *novo(AtkRole papel, const char *nome, AtkObject **filhos) {
  AtkObject *obj = g_object_new(no_tv_get_type(), NULL);
  atk_object_initialize(obj, NULL);
  atk_object_set_role(obj, papel);
  atk_object_set_name(obj, nome);
  ((NoTv *)obj)->filhos = filhos;
  return obj;
}

static void anexar(AtkObject *pai, AtkObject *obj) {
  int i = ((NoTv *)pai)->n++;
  ((NoTv *)obj)->indice = i;
  atk_object_set_parent(obj, pai);
  g_signal_emit_by_name(pai, "children-changed::add", i, obj, NULL);
}

static void remover(AtkObject *pai, AtkObject **obj) {
  int i = --((NoTv *)pai)->n;
  g_signal_emit_by_name(pai, "children-changed::remove", i, *obj, NULL);
  atk_object_set_parent(*obj, NULL);
  ((NoTv *)*obj)->indice = -1;
  atk_object_notify_state_change(*obj, ATK_STATE_DEFUNCT, TRUE);
  g_clear_object(obj);
}

static AtkObject *aplicativo(void) { return raiz; }
static const char *kit(void) { return "SDL"; }
static const char *versao(void) { return SDL_GetRevision(); }

void leitor_iniciar(SDL_Window *win) {
  if (g_strcmp0(g_getenv("NUVIO_LEITOR"), "1") || !layout_tv_ativo()) return;
  janela = win;
  raiz = novo(ATK_ROLE_APPLICATION, "Nuvio", &painel);
  // SDL nao fornece AtkUtil. A ponte consulta estes callbacks ate o fim do processo.
  AtkUtilClass *util = g_type_class_ref(ATK_TYPE_UTIL);
  util->get_root = aplicativo;
  util->get_toolkit_name = kit;
  util->get_toolkit_version = versao;
  if (atk_bridge_adaptor_init(NULL, NULL) != 0) {
    g_clear_object(&raiz);
    return;
  }
  quadro = g_new0(Botao, MAX_BOTOES);
  leitor_ativo = 1;
}

void leitor_descartar(void) {
  executar = NULL;
  total = 0;
}

void leitor_painel(const char *nome, const char *valor, LeitorAcao acao) {
  leitor_descartar();
  titulo = nome;
  texto = valor;
  executar = acao;
}

void leitor_botao(int i, int linha, int coluna, const char *nome, int foco, GfxRect r, float s) {
  if (i < 0 || i >= MAX_BOTOES) return;
  quadro[i] = (Botao){ linha, coluna, foco, nome, { r.x*s, r.y*s, r.w*s, r.h*s } };
  total = MAX(total, i + 1);
}

static void sincronizar(void) {
  if (painel) {
    int mudou = quantidade(painel) != total || strcmp(atk_object_get_name(painel), titulo);
    for (int i = 0; !mudou && i < total; i++)
      mudou = strcmp(atk_object_get_name(botoes[i]), quadro[i].nome);
    if (mudou) {
      while (quantidade(painel)) remover(painel, &botoes[quantidade(painel)-1]);
      remover(raiz, &painel);
    }
  }
  if (!total) return;
  int w, h;
  SDL_GetWindowSize(janela, &w, &h);
  if (!painel) {
    painel = novo(ATK_ROLE_FRAME, titulo, botoes);
    anexar(raiz, painel);
    atk_object_notify_state_change(painel, ATK_STATE_ACTIVE, TRUE);
  }
  ((NoTv *)painel)->limites = (SDL_Rect){0, 0, w, h};
  if (g_strcmp0(atk_object_get_description(painel), texto))
    atk_object_set_description(painel, texto);
  for (int i = 0; i < total; i++) {
    Botao b = quadro[i];
    if (!botoes[i]) {
      botoes[i] = novo(ATK_ROLE_PUSH_BUTTON, b.nome, NULL);
      anexar(painel, botoes[i]);
    }
    NoTv *no = (NoTv *)botoes[i];
    GfxRect r = b.rect;
    no->limites = (SDL_Rect){ lroundf(r.x*w/NV_TELA_W), lroundf(r.y*h/NV_TELA_H),
                              lroundf(r.w*w/NV_TELA_W), lroundf(r.h*h/NV_TELA_H) };
    if (no->foco != b.foco) {
      no->foco = b.foco;
      atk_object_notify_state_change(botoes[i], ATK_STATE_FOCUSED, b.foco);
    }
  }
}

void leitor_publicar(int frente) {
  if (!frente || SDL_GetKeyboardFocus() != janela) leitor_descartar();
  sincronizar();
  despachando = 1;
  for (int i = 0; i < 16 && despachando; i++)
    if (!g_main_context_iteration(NULL, FALSE)) break;
  despachando = 0;
}

void leitor_encerrar(void) {
  leitor_descartar();
  sincronizar();
  g_clear_object(&raiz);
  g_clear_pointer(&quadro, g_free);
  leitor_ativo = 0;
}
#endif
