// SUBTITLE SELECTOR (F04, 1.8): the island panel that grows from the clock
// when the person opens Subtitles in the player.
//
// #425: Off + best primary/backup language + current pair. OK applies the
// primary; hold OK opens a dropdown below the row (RIGHT goes to Estilo). All tracks remain accessible.
// No primary preference, or "Todas" in Settings: open the full list.
//
// FOCUS is an opaque row identity, never an index: embedded tracks discovered
// late and addon results arriving late insert rows without moving focus or
// closing the panel.
//
// SECOND SUBTITLE: only external SRT/VTT files (legenda2.h). The recommended
// language action resolves its best drawable external file. The full list
// keeps embedded/ASS choices dimmed with the existing refusal message.
//
// The full Estilo bar stays in faixas.c; this module is reached through
// faixas_abrir_em(1) and hands control back with LEGUI_ESTILO / LEGUI_FECHAR.
#ifndef NV_LEGENDASUI_H
#define NV_LEGENDASUI_H
#include "gfx.h"
#include "addons.h"
#include "legenda.h"
#include "video.h"
#include <SDL2/SDL.h>

// Manual delay bounds shared by every platform and both UI entry points.
#define LEGUI_ATRASO_MAX LEG_ATRASO_MANUAL_MAX
void legendasui_atualizar(float dt);

// --- panel, driven by faixas.c -----------------------------------------------
void  legendasui_abrir(void);
// 1 = the person is in "Todas as legendas".
int   legendasui_mais(void);
// 1 while the versions list of one language row is open (#202).
int   legendasui_versoes(void);
enum { LEGUI_NADA = 0, LEGUI_TRATADO, LEGUI_FECHAR, LEGUI_ESTILO, LEGUI_AUDIO };
int   legendasui_evento(const SDL_Event *e);
float legendasui_altura(void);
void  legendasui_corpo(GfxRect corpo, float a);
// A pagina de agora (raiz, todas, versoes...) e o desenho de uma pagina que esta saindo.
int   legendasui_pagina(void);
void  legendasui_corpo_de(int pagina, GfxRect corpo, float a);
// Media change (faixas_reiniciar): drops the second subtitle and the focus.
void  legendasui_reiniciar(void);
// Tests (#99 pointer): focused row index (-1 = panel closed), and the "Usar
// como" slot (0 primary, 1 second) and the chosen AutoSync action.
int   legendasui_teste_foco(int *alvo, int *syncAcao);

// --- a folha Legendas da TV (faixas_folha_tv.inc) ------------------------------
// Abre "Todas as legendas" ja no modo Segunda.
void legendasui_abrir_segunda(void);
// Na lista compacta e no toque, a mesma folha de consentimento da TV.
// Um resumo NULL omite a acao (canal ao vivo, perfil restrito).
void legendasui_definir_traducao(const char *(*resumo)(void), void (*abrir)(void), void (*agendar)(void), void (*cancelar)(void));
// 1 quando as faixas-base da traducao estao sendo oferecidas nas listas.
int  legendasui_base_traducao_oferecida(void);
// Abre "Todas as legendas" na TV com o foco ja no bloco de bases.
void legendasui_abrir_todas_base(void);
// Cartao da faixa principal na TV. So o segundo OK aplica a escolha.
void legendasui_abrir_idiomas(int passo);
void legendasui_abrir_todas(void);
int  legendasui_total_todas(void);
void legendasui_abrir_busca(void);        // procura nos add-ons e mostra por idioma
const char *legendasui_tv_titulo(void);   // NULL = a lista antiga
const char *legendasui_segunda_texto(void);   // o idioma, o estado ou "Desligada"
const char *legendasui_sync_texto(void);      // o estado da sincronia da principal; "" = nao oferecer
void legendasui_sync_agir(void);              // a primeira acao que ela oferece agora

// --- second subtitle on screen, called by player.c -----------------------------
// Geometry is passed explicitly by the player (real 1920x1080 coordinates).
typedef struct {
  float videoX, videoY, videoW, videoH;  // where the picture is this frame
  float osd;       // 0..1 controls on screen (the clock island moves the band)
  float alpha;     // player fade-in
  double pos;      // manual: playback clock (s), translation: effective primary cue time (s)
  // R4: "Junto da principal". 1 = stacked: the block ends `baseY` (y of the TOP of
  // the primary's bottom stack, 1080 coordinates) minus a gap and grows upward.
  int   junto;
  float baseY;
  // 06/11 (dono): a Signs & Songs main (libass signs) leaves the dialogue spot
  // to the second: 1 = draw the second there, its block ending at `baseY`
  // (the main's bottom base). Overrides "junto" and the explicit position.
  int   lugarPrincipal;
} LegendasGeo;
// Draws the second document in the TOP band (primary stays at the bottom).
// Must run before any primary early return so both show in every branch.
void  legendasui_desenhar_secundaria(const LegendasGeo *g);
// R4: forgets the top band of the previous frame. The stacked mode draws the second
// subtitle AFTER the primary, so the primary must not read last frame's band.
void  legendasui_banda_zerar(void);
// Lowest y the primary's TOP-anchored stack (\an7-9) may start at so it does
// not collide with the second band drawn this frame. `minimo` when no band.
float legendasui_altura_secundaria(const LegendasGeo *g);
float legendasui_topo_livre(float minimo);

// --- AutoSync (F05) plugs in here ---------------------------------------------
// A NULL provider (the default) hides the sync row. `estado` returns the state
// text for a slot (0 = Principal, 1 = Secundária), already translated, or
// NULL/"" to hide that slot's row. `acoes` fills up to `max` translated action
// labels ("Sincronizar", "Desfazer", "Tentar outra referência") available now;
// `executar` runs action `i` of that list. All called on the UI thread.
typedef struct {
  const char *(*estado)(int slot, void *u);
  int  (*acoes)(int slot, const char **rotulos, int max, void *u);
  void (*executar)(int slot, int acao, void *u);
  void *u;
} LegendasSyncProvider;
void legendasui_definir_sync(const LegendasSyncProvider *p);
// Manual online subtitle search (F11-10): triggers addon search in-place
// without closing the sheet. A NULL provider falls back to
// addons_legendas_reiniciar() on VOD (hidden on live channels).
typedef struct {
  void (*buscar)(void *u);
  int  (*buscando)(void *u);
  void *u;
} LegendasBuscaProvider;
void legendasui_definir_busca(const LegendasBuscaProvider *p);
// Opaque identity of what each slot shows ("" = none / not yet active).
const char *legendasui_slot_identidade(int slot);
// 1 when the main subtitle is an embedded ASS Signs & Songs track (06/11): the
// second may share its language and draws in the main's dialogue spot.
int legendasui_principal_letreiros(void);

// --- model (pure; tests use it without SDL windows) ---------------------------
#define LEGUI_MAX_CAND (NV_FAIXA_MAX + LEG_MAX)
typedef struct {
  char id[24];       // opaque identity: 'e'/'a' + 16 hex digits
  int  embutida;     // 1 = track inside the file
  int  indice;       // embedded track index, or addon list index (snapshot)
  char idioma[16];
  char rotulo[64];   // embedded: track label; addon: the addon's label
  char nome[128];    // actual embedded track name; empty when not supplied
  char origem[64];   // provider name, "" for embedded
  char arquivo[96];  // release/file name when the addon sent one
  char codec[24];    // Matroska CodecID when probed
  char formato[8];   // "SRT"/"VTT"/"ASS"/"PGS" when actually known, else ""
  int  letreiro;     // forced / signs track
  int  tipo;         // LING_LEG_* of an embedded track (#287); 0 for addons
  int  completaPar;  // 1 = plain embedded track whose language also has a forced/signs one:
                     // shown as "Legenda completa" so the two read apart (#287)
  Legenda leg;       // private copy (URL never shown or logged)
} LegUiCand;
// Numero de idiomas do cartao e faixa principal da captura atual (nao reter).
int legendasui_idiomas_tv(const LegUiCand **ativa);
// Identity helpers: stable within a media session.
void legendasui_id_embutida(const VideoFaixa *f, char out[24]);
void legendasui_id_addon(const Legenda *l, char out[24]);
int  legendasui_montar(const VideoFaixa *const *emb, int nEmb,
                       const Legenda *add, int nAdd, LegUiCand *out, int max);
// Short translated kind of an embedded candidate ("Forçada", "Letreiros",
// "SDH", "Legenda completa"); NULL when there is nothing to say (#287).
const char *legendasui_tipo_rotulo(const LegUiCand *c);
// Row title of cs[i] (#511): its track name / add-on file label, else the
// language; duplicates among cs get " (k)". Returns 1 when it is a name.
int  legendasui_titulo(const LegUiCand *cs, int n, int i, char *out, size_t sz);
// 1 when the candidate can be the SECOND subtitle (external, not ASS).
int  legendasui_cand_secundaria_ok(const LegUiCand *c);

#endif
