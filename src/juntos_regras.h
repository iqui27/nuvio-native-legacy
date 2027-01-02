/* Fluxo 10 (Assistir Juntos): regras puras de foco, input, infantil, N05/N02,
 * geracao QR/sessao, contagem C-01..C-04 e sucessor confirmado.
 * C99 puro, sem SDL e sem estado global: compartilhado por Trilha A e Trilha B.
 */
#ifndef NV_JUNTOS_REGRAS_H
#define NV_JUNTOS_REGRAS_H

#include "juntos_mov.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define F10_ID_MAX   96
#define F10_NAME_MAX 64
#define F10_QR_TTL_MS 600000u
#define F10_TOAST_DEFAULT_MS 4000u

/* ---- IDs estaveis de acoes (nunca depender de indice posicional) --------- */
typedef enum {
  F10_ACT_NONE = 0,
  /* Sala / Lobby (L-01..L-13) */
  F10_ACT_CONVIDAR,
  F10_ACT_COMECAR,
  F10_ACT_AJUSTES,
  F10_ACT_ENCERRAR_SALA,
  F10_ACT_SAIR_SALA,
  F10_ACT_ESCOLHER_TITULO,
  F10_ACT_ESCOLHER_FONTE,
  F10_ACT_ESPERA_CHEGADA,
  F10_ACT_CONTROLE,
  F10_ACT_ENTRAR_CODIGO,
  F10_ACT_ARTE_FUNDO,
  F10_ACT_TENTAR_NOVO,
  F10_ACT_GERAR_OUTRO_QR,
  F10_ACT_ENVIAR_CELULAR,
  F10_ACT_USAR_QR,
  /* Perguntas (L-04, P-05..P-07) */
  F10_ACT_FICAR,
  F10_ACT_SAIR_CONFIRMAR,
  F10_ACT_SAIR_E_ENTRAR,
  F10_ACT_CONTINUAR,
  F10_ACT_PAUSAR,
  /* Cinema (C-04) */
  F10_ACT_ASSISTIR,
  /* Painel & Opcoes (P-03, P-11, P-13, P-18..P-20) */
  F10_ACT_PASSAR_CONTROLE,
  F10_ACT_REMOVER_MEMBRO,
  F10_ACT_CHAMAR_ALGUEM,
  F10_ACT_COMECAR_SEM,
  F10_ACT_REAGIR,
  F10_ACT_PEDIR_PAUSA,
  /* Trava T41 (P-23) */
  F10_ACT_PEDIR_LICENCA,
  F10_ACT_USAR_PIN,
  F10_ACT_VOLTAR
} F10ActId;

typedef enum {
  F10_FK_ACTION = 0,
  F10_FK_MEMBER,
  F10_FK_FRIEND,
  F10_FK_STREAM
} F10FocusKind;

typedef struct {
  F10FocusKind kind;
  int32_t action_id;
  char member_id[F10_ID_MAX];
  int enabled;
  int destructive;
} F10FocusItem;

typedef struct {
  int valid;
  F10FocusKind kind;
  int32_t action_id;
  char member_id[F10_ID_MAX];
  int last_index;
} F10FocusAnchor;

static inline void f10_focus_copy_str(char *dst, size_t cap, const char *src) {
  if (!dst || cap == 0u) return;
  if (!src) { dst[0] = '\0'; return; }
  snprintf(dst, cap, "%s", src);
}

static inline void f10_focus_capture(F10FocusAnchor *a, const F10FocusItem *items,
                                     int count, int idx) {
  if (!a) return;
  if (!items || idx < 0 || idx >= count) {
    memset(a, 0, sizeof *a);
    return;
  }
  a->valid = 1;
  a->kind = items[idx].kind;
  a->action_id = items[idx].action_id;
  f10_focus_copy_str(a->member_id, sizeof a->member_id, items[idx].member_id);
  a->last_index = idx;
}

static inline int f10_focus_item_matches(const F10FocusItem *it, const F10FocusAnchor *a) {
  if (!it || !a || !a->valid || it->kind != a->kind) return 0;
  if (a->kind == F10_FK_MEMBER || a->kind == F10_FK_FRIEND) {
    return a->member_id[0] != '\0' && strcmp(it->member_id, a->member_id) == 0 &&
           it->action_id == a->action_id;
  }
  return it->action_id == a->action_id;
}

/* Resolve foco estavel por ID/membro.
 * Regras (implementacao-c.md / M3):
 *  1) Se o mesmo ID/membro continuar habilitado, mantem nele.
 *  2) Se um membro focado saiu, prefere vizinho a esquerda (M3) ou proximo
 *     item habilitado NAO destrutivo — nunca reutiliza o indice de uma acao
 *     destrutiva!
 *  3) Se preferred_safe_action estiver habilitada, cai nela (ex.: Convidar).
 *  4) Caso contrario, primeiro item habilitado nao destrutivo.
 */
static inline int f10_focus_resolve(const F10FocusItem *items, int count,
                                    const F10FocusAnchor *wanted,
                                    int32_t preferred_safe_action) {
  int i;
  if (!items || count <= 0) return -1;

  /* 1. Exact ID/member match if still enabled. */
  if (wanted && wanted->valid) {
    for (i = 0; i < count; i++) {
      if (items[i].enabled && f10_focus_item_matches(&items[i], wanted)) {
        return i;
      }
    }
    /* 2a. Member left (M3): try neighbor to the left (safe & enabled). */
    if (wanted->kind == F10_FK_MEMBER && wanted->last_index > 0) {
      int start = wanted->last_index - 1;
      if (start >= count) start = count - 1;
      for (i = start; i >= 0; i--) {
        if (items[i].enabled && !items[i].destructive && items[i].kind == F10_FK_MEMBER) {
          return i;
        }
      }
    }
    /* 2b. Scan forward from last_index ONLY for enabled non-destructive items. */
    {
      int start = wanted->last_index < 0 ? 0 : wanted->last_index;
      for (i = start; i < count; i++) {
        if (items[i].enabled && !items[i].destructive) return i;
      }
      /* 2c. Scan backward from last_index - 1 for enabled non-destructive items. */
      start = wanted->last_index - 1;
      if (start >= count) start = count - 1;
      for (i = start; i >= 0; i--) {
        if (items[i].enabled && !items[i].destructive) return i;
      }
    }
  }

  /* 3. Explicit safe fallback action (e.g. F10_ACT_CONVIDAR, F10_ACT_FICAR). */
  if (preferred_safe_action != F10_ACT_NONE) {
    for (i = 0; i < count; i++) {
      if (items[i].enabled && !items[i].destructive &&
          items[i].action_id == preferred_safe_action) {
        return i;
      }
    }
  }

  /* 4. First enabled non-destructive item. */
  for (i = 0; i < count; i++) {
    if (items[i].enabled && !items[i].destructive) return i;
  }
  /* 5. Last resort: any enabled item (only if list has no safe items). */
  for (i = 0; i < count; i++) {
    if (items[i].enabled) return i;
  }
  return -1;
}

/* ---- Guarda de abertura (1 camada ativa, <=1 direcao, descarta OK, Back reverte) */
typedef enum {
  F10_DIR_NONE = 0,
  F10_DIR_LEFT,
  F10_DIR_RIGHT,
  F10_DIR_UP,
  F10_DIR_DOWN
} F10Dir;

typedef enum {
  F10_IN_NONE = 0,
  F10_IN_DIR,
  F10_IN_OK,
  F10_IN_BACK
} F10InputKind;

typedef enum {
  F10_GR_IGNORE = 0,
  F10_GR_DELIVER_NOW,
  F10_GR_QUEUED_DIR,
  F10_GR_DISCARDED_OK,
  F10_GR_REVERT_CLOSE
} F10GuardResult;

typedef struct {
  int opening;
  int closing;
  F10Dir queued_dir;
} F10OpenGuard;

static inline void f10_open_guard_reset(F10OpenGuard *g) {
  if (!g) return;
  *g = (F10OpenGuard){ 0, 0, F10_DIR_NONE };
}

static inline void f10_open_guard_begin_open(F10OpenGuard *g) {
  if (!g) return;
  g->opening = 1;
  g->closing = 0;
  g->queued_dir = F10_DIR_NONE;
}

static inline void f10_open_guard_begin_close(F10OpenGuard *g) {
  if (!g) return;
  g->opening = 0;
  g->closing = 1;
  g->queued_dir = F10_DIR_NONE;
}

static inline F10GuardResult f10_open_guard_input(F10OpenGuard *g, const F10Frame *fr,
                                                  F10InputKind kind, F10Dir dir) {
  if (!g || !fr) return F10_GR_IGNORE;
  if (g->closing) {
    if (fr->input) {
      g->closing = 0;
      return F10_GR_DELIVER_NOW;
    }
    return F10_GR_IGNORE;
  }
  if (g->opening) {
    if (fr->input) {
      g->opening = 0;
      return F10_GR_DELIVER_NOW;
    }
    if (kind == F10_IN_BACK) {
      g->opening = 0;
      g->closing = 1;
      g->queued_dir = F10_DIR_NONE;
      return F10_GR_REVERT_CLOSE;
    }
    if (kind == F10_IN_OK) {
      return F10_GR_DISCARDED_OK;
    }
    if (kind == F10_IN_DIR && dir != F10_DIR_NONE) {
      if (g->queued_dir == F10_DIR_NONE) {
        g->queued_dir = dir;
        return F10_GR_QUEUED_DIR;
      }
      return F10_GR_IGNORE;
    }
    return F10_GR_IGNORE;
  }
  return F10_GR_DELIVER_NOW;
}

/* Quando fr->input chega a 1 (q7 normal / q4 reduzido), entrega a direcao enfileirada. */
static inline F10Dir f10_open_guard_flush(F10OpenGuard *g, const F10Frame *fr) {
  F10Dir d;
  if (!g || !fr) return F10_DIR_NONE;
  if (g->closing && fr->input) {
    g->closing = 0;
    return F10_DIR_NONE;
  }
  if (!g->opening || !fr->input) return F10_DIR_NONE;
  g->opening = 0;
  d = g->queued_dir;
  g->queued_dir = F10_DIR_NONE;
  return d;
}

/* ---- Restricao de perfil infantil (P-20 / P-21) no despacho de evento ---- */
typedef enum {
  F10_MSG_REACTION = 0,
  F10_MSG_PHRASE,
  F10_MSG_CHAT
} F10MsgKind;

static inline int f10_kids_allow_send(int infantil, F10MsgKind kind) {
  if (!infantil) return 1;
  return kind == F10_MSG_REACTION;
}

static inline int f10_kids_allow_display(int infantil, F10MsgKind kind) {
  if (!infantil) return 1;
  return kind == F10_MSG_REACTION;
}

static inline int f10_tray_item_count(int infantil) {
  return infantil ? 5 : 8;
}

/* ---- Separacao estrita: N05 (espera viva) x N02 (transferencia) x toast -- */
typedef struct {
  /* N05: espera por quem caiu/carrega (sobrevive ao aviso comum de 4000 ms!) */
  int n05_active;
  uint64_t n05_deadline_ms;
  char n05_member_id[F10_ID_MAX];
  char n05_member_name[F10_NAME_MAX];

  /* N02: anfitriao saiu -> contagem de controle; P-15 so apos posse confirmada */
  int n02_active;
  uint64_t n02_deadline_ms;
  char n02_prev_host[F10_NAME_MAX];
  char n02_next_host_id[F10_ID_MAX];
  int n02_to_me;
  int n02_posse_confirmada;

  /* Aviso comum (4000 ms) — nunca expira N05 nem N02 */
  int toast_active;
  uint64_t toast_until_ms;
  char toast_key[32];
} F10IslandState;

static inline void f10_island_reset(F10IslandState *st) {
  if (!st) return;
  memset(st, 0, sizeof *st);
}

static inline void f10_n05_start(F10IslandState *st, uint64_t now_ms, int prazo_s,
                                 const char *member_id, const char *member_name) {
  if (!st || prazo_s <= 0) return;
  st->n05_active = 1;
  st->n05_deadline_ms = now_ms + (uint64_t)prazo_s * 1000u;
  f10_focus_copy_str(st->n05_member_id, sizeof st->n05_member_id, member_id);
  f10_focus_copy_str(st->n05_member_name, sizeof st->n05_member_name, member_name);
}

static inline uint64_t f10_n05_seconds(const F10IslandState *st, uint64_t now_ms) {
  if (!st || !st->n05_active) return 0u;
  return f10_seconds(st->n05_deadline_ms, now_ms);
}

/* Atualiza apenas o prazo vivo de N05; nunca transfere controle nem mexe em N02. */
static inline uint64_t f10_n05_tick(F10IslandState *st, uint64_t now_ms) {
  uint64_t sec;
  if (!st || !st->n05_active) return 0u;
  sec = f10_seconds(st->n05_deadline_ms, now_ms);
  if (sec == 0u) st->n05_active = 0;
  return sec;
}

/* Retorna 1 se o membro ausente voltou durante P-12/P-13 (remove "Comecar sem X"). */
static inline int f10_n05_member_returned(F10IslandState *st, const char *member_id) {
  if (!st || !st->n05_active || !member_id || !member_id[0]) return 0;
  if (strcmp(st->n05_member_id, member_id) != 0) return 0;
  st->n05_active = 0;
  st->n05_deadline_ms = 0u;
  st->n05_member_id[0] = '\0';
  st->n05_member_name[0] = '\0';
  return 1;
}

static inline void f10_n02_start(F10IslandState *st, uint64_t now_ms, int prazo_s,
                                 const char *prev_host, const char *next_host_id,
                                 int to_me) {
  if (!st || prazo_s <= 0) return;
  st->n02_active = 1;
  st->n02_deadline_ms = now_ms + (uint64_t)prazo_s * 1000u;
  f10_focus_copy_str(st->n02_prev_host, sizeof st->n02_prev_host, prev_host);
  f10_focus_copy_str(st->n02_next_host_id, sizeof st->n02_next_host_id, next_host_id);
  st->n02_to_me = to_me ? 1 : 0;
  st->n02_posse_confirmada = 0;
}

static inline uint64_t f10_n02_seconds(const F10IslandState *st, uint64_t now_ms) {
  if (!st || !st->n02_active) return 0u;
  return f10_seconds(st->n02_deadline_ms, now_ms);
}

/* P-14 -> P-15 ocorre SOMENTE quando o servidor confirma a posse. */
static inline void f10_n02_confirm_ownership(F10IslandState *st, int new_host_is_me) {
  if (!st) return;
  st->n02_active = 0;
  st->n02_deadline_ms = 0u;
  st->n02_posse_confirmada = new_host_is_me ? 1 : 0;
}

static inline int f10_n02_show_p15(const F10IslandState *st) {
  return st && st->n02_posse_confirmada;
}

static inline void f10_toast_start(F10IslandState *st, uint64_t now_ms,
                                   uint64_t duration_ms, const char *key) {
  if (!st) return;
  st->toast_active = 1;
  st->toast_until_ms = now_ms + (duration_ms ? duration_ms : (uint64_t)F10_TOAST_DEFAULT_MS);
  f10_focus_copy_str(st->toast_key, sizeof st->toast_key, key);
}

/* Expira apenas o toast comum (ex.: 4000 ms), preservando N05 e N02 intactos. */
static inline void f10_toast_tick(F10IslandState *st, uint64_t now_ms) {
  if (!st || !st->toast_active) return;
  if (now_ms >= st->toast_until_ms) {
    st->toast_active = 0;
    st->toast_until_ms = 0u;
    st->toast_key[0] = '\0';
  }
}

/* ---- Validacao de geracao (session_gen, qr_gen) e deduplicacao ----------- */
typedef struct {
  uint32_t session_gen;
  uint32_t qr_gen;
  uint64_t qr_issued_ms;
  uint64_t qr_ttl_ms;
  int qr_valid;
  char last_ev_key[64];
  uint64_t last_ev_ms;
  int has_last_ev;
} F10GenGuard;

static inline void f10_gen_init(F10GenGuard *g) {
  if (!g) return;
  memset(g, 0, sizeof *g);
  g->session_gen = 1u;
  g->qr_gen = 1u;
  g->qr_ttl_ms = (uint64_t)F10_QR_TTL_MS;
}

static inline void f10_gen_next_session(F10GenGuard *g) {
  if (!g) return;
  g->session_gen++;
  if (g->session_gen == 0u) g->session_gen = 1u;
  g->qr_gen++;
  if (g->qr_gen == 0u) g->qr_gen = 1u;
  g->qr_valid = 0;
  g->qr_issued_ms = 0u;
  g->has_last_ev = 0;
  g->last_ev_key[0] = '\0';
}

static inline int f10_gen_accept_session(const F10GenGuard *g, uint32_t resp_gen) {
  return g && resp_gen != 0u && resp_gen == g->session_gen;
}

static inline uint32_t f10_qr_begin_request(F10GenGuard *g) {
  if (!g) return 0u;
  g->qr_gen++;
  if (g->qr_gen == 0u) g->qr_gen = 1u;
  g->qr_valid = 0;
  g->qr_issued_ms = 0u;
  return g->qr_gen;
}

static inline int f10_qr_accept_response(F10GenGuard *g, uint32_t resp_qr_gen, uint64_t now_ms) {
  if (!g || resp_qr_gen == 0u || resp_qr_gen != g->qr_gen) return 0;
  g->qr_valid = 1;
  g->qr_issued_ms = now_ms;
  return 1;
}

static inline int f10_qr_is_expired(const F10GenGuard *g, uint64_t now_ms) {
  uint64_t ttl;
  if (!g || !g->qr_valid) return 0;
  ttl = g->qr_ttl_ms ? g->qr_ttl_ms : (uint64_t)F10_QR_TTL_MS;
  return now_ms >= g->qr_issued_ms && (now_ms - g->qr_issued_ms) >= ttl;
}

/* L-07 (N04): ao vencer o QR, invalida a geracao anterior para rejeitar respostas velhas. */
static inline int f10_qr_expire_if_due(F10GenGuard *g, uint64_t now_ms) {
  if (!f10_qr_is_expired(g, now_ms)) return 0;
  g->qr_valid = 0;
  g->qr_gen++;
  if (g->qr_gen == 0u) g->qr_gen = 1u;
  return 1;
}

static inline int f10_dedup_event(F10GenGuard *g, const char *ev_key,
                                  uint64_t now_ms, uint64_t window_ms) {
  if (!g || !ev_key || !ev_key[0]) return 0;
  if (g->has_last_ev && strcmp(g->last_ev_key, ev_key) == 0 &&
      now_ms >= g->last_ev_ms && (now_ms - g->last_ev_ms) < window_ms) {
    return 0;
  }
  f10_focus_copy_str(g->last_ev_key, sizeof g->last_ev_key, ev_key);
  g->last_ev_ms = now_ms;
  g->has_last_ev = 1;
  return 1;
}

/* ---- Contagem monotonica C-01..C-04 (Voltar nao pausa prazo do servidor) - */
typedef struct {
  int active;
  uint64_t deadline_ms;
  int last_digit;
  int ask_exit_open;
  int zero_under_dialog;
  int reveal_cinema;
  int cancelled_by_drop;
} F10Countdown;

static inline void f10_cd_reset(F10Countdown *c) {
  if (!c) return;
  memset(c, 0, sizeof *c);
}

static inline void f10_cd_start(F10Countdown *c, uint64_t deadline_ms, uint64_t now_ms) {
  uint64_t s;
  if (!c) return;
  memset(c, 0, sizeof *c);
  c->active = 1;
  c->deadline_ms = deadline_ms;
  s = f10_seconds(deadline_ms, now_ms);
  c->last_digit = s > 3u ? 3 : (int)s;
  if (s == 0u) {
    c->active = 0;
    c->reveal_cinema = 1;
  }
}

/* Back abre pergunta "Sair da sala?" sem suspender nem alterar deadline_ms. */
static inline void f10_cd_press_back(F10Countdown *c) {
  if (!c || !c->active) return;
  c->ask_exit_open = 1;
}

static inline int f10_cd_tick(F10Countdown *c, uint64_t now_ms) {
  uint64_t s;
  if (!c || !c->active) return 0;
  s = f10_seconds(c->deadline_ms, now_ms);
  if (s == 0u) {
    c->last_digit = 0;
    if (c->ask_exit_open) {
      c->zero_under_dialog = 1;
      return 0;
    }
    c->active = 0;
    c->reveal_cinema = 1;
    return 0;
  }
  c->last_digit = s > 3u ? 3 : (int)s;
  return c->last_digit;
}

/* "Ficar" fecha a pergunta: se o zero chegou por baixo, revela C-04 na hora. */
static inline int f10_cd_close_dialog_stay(F10Countdown *c, uint64_t now_ms) {
  if (!c) return 0;
  c->ask_exit_open = 0;
  if (c->zero_under_dialog || (c->active && f10_seconds(c->deadline_ms, now_ms) == 0u)) {
    c->active = 0;
    c->zero_under_dialog = 0;
    c->reveal_cinema = 1;
    return 1; /* revelou C-04 */
  }
  return 0; /* segue contagem viva */
}

static inline void f10_cd_cancel_drop(F10Countdown *c) {
  if (!c) return;
  c->active = 0;
  c->ask_exit_open = 0;
  c->zero_under_dialog = 0;
  c->reveal_cinema = 0;
  c->cancelled_by_drop = 1;
}

/* ---- Sucessor de controle confirmado (P-05..P-07) ------------------------ */
typedef struct {
  char id[F10_ID_MAX];
  char nome[F10_NAME_MAX];
  int online;
  int is_host;
} F10MemberBrief;

/* Preenche dst com o nome do proximo controlador APENAS com dado confirmado
 * (confirmed_successor_id vindo do servidor). Sem confirmacao explicita,
 * devolve 0 para a UI usar a copia neutra ("Outro membro assume...").
 */
static inline int f10_next_controller_name(const F10MemberBrief *members, int count,
                                           const char *my_id,
                                           const char *confirmed_successor_id,
                                           char *dst, size_t dst_cap) {
  int i;
  if (dst && dst_cap > 0u) dst[0] = '\0';
  if (!members || count <= 0 || !confirmed_successor_id || !confirmed_successor_id[0]) return 0;
  if (my_id && strcmp(my_id, confirmed_successor_id) == 0) return 0;
  for (i = 0; i < count; i++) {
    if (members[i].online && members[i].nome[0] != '\0' &&
        strcmp(members[i].id, confirmed_successor_id) == 0) {
      f10_focus_copy_str(dst, dst_cap, members[i].nome);
      return 1;
    }
  }
  return 0;
}

/* ---- Companion P-16 & Trava T41 (P-22/P-23) ------------------------------ */
static inline int f10_companion_can_show_p16(int send_confirmed, const char *device_name) {
  return send_confirmed && device_name && device_name[0] != '\0';
}

/* Um pedido de licenca pendente NUNCA libera reproducao antes da resposta. */
static inline int f10_trava_license_allows_play(int license_requested, int license_approved) {
  (void)license_requested;
  return license_approved != 0;
}

#endif /* NV_JUNTOS_REGRAS_H */
