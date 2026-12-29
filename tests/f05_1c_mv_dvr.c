/* Fluxo 05 · Onda 1 · Trilha 1C (Multiview M-01..06/T8, DVR D-01..03 +
 * confirmacao explicita de exclusao, Companion D-04a..d/D-08/VM12).
 * Testa a logica real de guiav5.c + guiav5ui.c + guiav5_multiview.inc +
 * guiav5_dvr_comp.inc + edremoto.c com fakes apenas na fronteira de plataforma. */
#include <SDL2/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Uint32 f05_now_ms = 50000;
static Uint32 f05_ticks(void) { return f05_now_ms; }
#define SDL_GetTicks f05_ticks

static int f05_clean_names, f05_transparent = 1;
__attribute__((weak)) int ajustes_guia_nomes_limpos(void) { return f05_clean_names; }
__attribute__((weak)) void ajustes_definir_guia_nomes_limpos(int v) { f05_clean_names = v != 0; }
__attribute__((weak)) int ajustes_guia_transparente(void) { return f05_transparent; }
__attribute__((weak)) void ajustes_definir_guia_transparente(int v) { f05_transparent = v != 0; }

#include "../src/guia.c"
#include "dvr.h"
#include "companion.h"
#include "celular.h"
#include "edremoto.h"
#include "tela21.h"
#include "badges.h"

/* --- Platform-boundary fakes (DVR, Companion, Celular LAN) ----------------- */
static int fk_dvr_sup = 1;
static DvrAgendamento fk_ag[16];
static int fk_nag;
static DvrGravacao fk_gr[16];
static int fk_ngr;
static int fk_del_calls;
static int fk_del_fail_next;
static char fk_last_del_id[96];
static int fk_cancel_calls;

static int fk_dvr_suportado(char *motivo, size_t n) {
  if (motivo && n) snprintf(motivo, n, "%s", fk_dvr_sup ? "" : "Indisponível nesta TV");
  return fk_dvr_sup;
}
static int fk_dvr_listar_agendados(DvrAgendamento *out, int max) {
  int n = fk_nag;
  if (out && max > 0) {
    if (n > max) n = max;
    for (int i = 0; i < n; i++) out[i] = fk_ag[i];
  }
  return n;
}
static int fk_dvr_listar_gravacoes(DvrGravacao *out, int max) {
  int n = fk_ngr;
  if (out && max > 0) {
    if (n > max) n = max;
    for (int i = 0; i < n; i++) out[i] = fk_gr[i];
  }
  return n;
}
static int fk_dvr_cancelar(const char *canalId, time_t ini) {
  fk_cancel_calls++;
  for (int i = 0; i < fk_nag; i++) {
    if (!strcmp(fk_ag[i].canalId, canalId) && fk_ag[i].ini == ini) {
      fk_ag[i].estado = DVR_AG_CANCELADO;
      return 1;
    }
  }
  return 0;
}
static int fk_dvr_apagar_gravacao(const char *id) {
  fk_del_calls++;
  snprintf(fk_last_del_id, sizeof fk_last_del_id, "%s", id ? id : "");
  if (fk_del_fail_next) { fk_del_fail_next = 0; return 0; }
  for (int i = 0; i < fk_ngr; i++) {
    if (!strcmp(fk_gr[i].id, id)) {
      for (int j = i + 1; j < fk_ngr; j++) fk_gr[j - 1] = fk_gr[j];
      fk_ngr--;
      return 1;
    }
  }
  return 0;
}
static const char *fk_dvr_pasta(void) { return "/tmp"; }

static CompDispositivo fk_comp[4];
static int fk_ncomp;
static int fk_comp_chamar_calls;
static char fk_comp_last_id[COMP_ID_MAX];
static char fk_comp_last_motivo[64];

static int fk_companion_dispositivos(CompDispositivo *out, int max) {
  int n = fk_ncomp < max ? fk_ncomp : max;
  for (int i = 0; i < n; i++) out[i] = fk_comp[i];
  return n;
}
static int fk_companion_chamar_celular(const char *celId, const char *motivo) {
  fk_comp_chamar_calls++;
  snprintf(fk_comp_last_id, sizeof fk_comp_last_id, "%s", celId ? celId : "");
  snprintf(fk_comp_last_motivo, sizeof fk_comp_last_motivo, "%s", motivo ? motivo : "");
  return 1;
}

static int fk_cel_estado = CEL_PARADO;
static int fk_cel_conectado;
static int fk_cel_tem_rede = 1;
static char fk_cel_url[128] = "http://192.168.1.50:47899/tok12345";
static char fk_cel_last_status[128];
static char fk_cel_last_html[24576];
static char fk_cel_pending[CEL_CORPO_MAX + 1];
static int fk_cel_has_pending;
static int fk_cel_open_calls;
static int fk_cel_close_calls;

static void fk_celular_sessao_opcoes(int validade_s, int imagens) {
  (void)validade_s; (void)imagens;
}
static int fk_celular_abrir_sessao(const char *titulo, const char *html) {
  (void)titulo;
  fk_cel_open_calls++;
  if (html) snprintf(fk_cel_last_html, sizeof fk_cel_last_html, "%s", html);
  fk_cel_conectado = 0;
  if (!fk_cel_tem_rede) {
    fk_cel_estado = CEL_PARADO;
    return 0;
  }
  fk_cel_estado = CEL_ESPERANDO;
  return 1;
}
static void fk_celular_status(const char *s) {
  snprintf(fk_cel_last_status, sizeof fk_cel_last_status, "%s", s ? s : "");
}
static void fk_celular_fechar(void) {
  fk_cel_close_calls++;
  fk_cel_estado = CEL_PARADO;
  fk_cel_conectado = 0;
}
static int fk_celular_estado(void) { return fk_cel_estado; }
static int fk_celular_conectado(void) { return fk_cel_conectado; }
static const char *fk_celular_url(void) { return fk_cel_tem_rede && fk_cel_estado != CEL_PARADO ? fk_cel_url : ""; }
static int fk_celular_pegar(char *dst, size_t n) {
  if (!fk_cel_has_pending) return 0;
  fk_cel_has_pending = 0;
  snprintf(dst, n, "%s", fk_cel_pending);
  return 1;
}

static time_t fk_ed_now = 1700000000;
static time_t fk_ed_clock(void) { return fk_ed_now; }

#define dvr_suportado fk_dvr_suportado
#define dvr_listar_agendados fk_dvr_listar_agendados
#define dvr_listar_gravacoes fk_dvr_listar_gravacoes
#define dvr_cancelar fk_dvr_cancelar
#define dvr_apagar_gravacao fk_dvr_apagar_gravacao
#define dvr_pasta fk_dvr_pasta
#define companion_dispositivos fk_companion_dispositivos
#define companion_chamar_celular fk_companion_chamar_celular
#define celular_sessao_opcoes fk_celular_sessao_opcoes
#define celular_abrir_sessao fk_celular_abrir_sessao
#define celular_status fk_celular_status
#define celular_fechar fk_celular_fechar
#define celular_estado fk_celular_estado
#define celular_conectado fk_celular_conectado
#define celular_url fk_celular_url
#define celular_pegar fk_celular_pegar

/* Headless draw stubs */
#define gfx_cor(...) ((void)0)
#define gfx_rect(...) ((void)0)
#define gfx_furo_raio(...) ((void)0)
#define gfx_icone(...) ((void)0)
#define gfx_sem_transformar(...) ((void)0)
#define gfx_transformar(...) ((void)0)
#define t21_ilha(...) ((void)0)
#define t21_ilha_folha(...) ((void)0)
#define plrui_botao_repouso(...) ((void)0)
#define plrui_pilula_foco(...) ((void)0)
#define plrui_linha_foco(...) ((void)0)
#define plrui_kicker(...) ((void)0)
#define ajustes_ui_interruptor(...) ((void)0)

#include "../src/guiav5ui.c"
#undef SDL_GetTicks

static int failures;
#define CHECK(ok, msg) do { \
  if (!(ok)) { fprintf(stderr, "FAIL [line %d]: %s\n", __LINE__, msg); failures++; } \
  else { printf("PASS: %s\n", msg); } \
} while (0)

static void send_key_r(SDL_Keycode key, int repeat) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN;
  e.key.keysym.sym = key;
  e.key.repeat = (Uint8)(repeat ? 1 : 0);
  g5ui_event(&e);
  if (!repeat) {
    e.type = SDL_KEYUP;
    g5ui_event(&e);
  }
}

static void seed_guide(void) {
  stagingZerar();
  sTeto = 30000;
  int f = sFonteChave("m00000001", LTV_M3U, "Lista Local", "");
  GCru c = {0};
  c.id = "ch-1"; c.nome = "Canal Um"; c.grupo = "Geral";
  c.url = "http://fixture.invalid/1.m3u8";
  c.logo = c.desc = c.epgId = c.tvgNome = c.ua = c.ref = "";
  sGrupoInfo(f, c.grupo, 1);
  sCanalAdd(f, &c);
  sLtvF[f].total++;
  c.id = "ch-2"; c.nome = "Canal Dois";
  c.url = "http://fixture.invalid/2.m3u8";
  sCanalAdd(f, &c);
  sLtvF[f].total++;
  favLido = 1;
  adotarStaging();
  estado = G_PRONTO;
}

static void add_ag(const char *cid, const char *cnome, const char *tit, int est, time_t ini) {
  DvrAgendamento *a = &fk_ag[fk_nag++];
  memset(a, 0, sizeof *a);
  snprintf(a->canalId, sizeof a->canalId, "%s", cid);
  snprintf(a->canalNome, sizeof a->canalNome, "%s", cnome);
  snprintf(a->titulo, sizeof a->titulo, "%s", tit);
  a->estado = est;
  a->ini = ini;
  a->fim = ini + 3600;
}

static void add_gr(const char *id, const char *tit, int smb) {
  DvrGravacao *g = &fk_gr[fk_ngr++];
  memset(g, 0, sizeof *g);
  snprintf(g->id, sizeof g->id, "%s", id);
  snprintf(g->canalId, sizeof g->canalId, "ch-1");
  snprintf(g->canalNome, sizeof g->canalNome, "Canal Um");
  snprintf(g->titulo, sizeof g->titulo, "%s", tit);
  snprintf(g->arquivoLocal, sizeof g->arquivoLocal, "/tmp/nuvio-missing.ts");
  g->ini = 1700000000;
  g->fim = 1700003600;
  g->bytes = 512ULL * 1024ULL * 1024ULL;
  g->smbEstado = smb;
}

/* Tela cheia sai do Multiview com a folha do quadro aberta: o fechamento nao e
 * desenhado, e a Ilha presa escondia o relogio do guia e segurava os avisos. */
static void test_mv_ilha_saida(void) {
  g5ui_open("grade");
  mv_slot_ilha_ativo = 1;
  CHECK(!gd_ilha_aberta() && !g5ui_cobre_ilha() && !mv_slot_ilha_ativo,
        "leaving Multiview with a sheet open does not keep the island alive");
}

static void test_dvr_all(void) {
  /* D-03: unsupported TV -> focus 2930, OK closes. */
  fk_dvr_sup = 0; fk_nag = 0; fk_ngr = 0;
  g5ui_open("grade");
  gv_go("dvr-lista");
  gv_tick();
  CHECK(!strcmp(screen, "dvr-lista") && focus == GV_DVR_ID_VOLTAR,
        "D-03 unsupported TV lands on Voltar (2930)");
  CHECK(!gd_doca_folha_t5_esconde(screen), "D-03 keeps guide visible behind the DVR sheet");
  send_key_r(SDLK_RETURN, 0);
  CHECK(strcmp(screen, "dvr-lista") != 0, "D-03 OK closes sheet back to guide");

  /* D-02: supported TV with empty lists -> focus 2930, Back closes. */
  fk_dvr_sup = 1; fk_nag = 0; fk_ngr = 0;
  gv_go("dvr-lista");
  gv_tick();
  CHECK(!strcmp(screen, "dvr-lista") && focus == GV_DVR_ID_VOLTAR,
        "D-02 empty state lands on Voltar ao Guia (2930)");
  send_key_r(SDLK_ESCAPE, 0);
  CHECK(strcmp(screen, "dvr-lista") != 0, "D-02 Back closes sheet back to guide");

  /* D-01: ineligible statuses (Concluido/Cancelado/Erro) preserve index & skip focus. */
  fk_nag = 0; fk_ngr = 0; fk_del_calls = 0; fk_cancel_calls = 0;
  add_ag("ch-1", "Canal Um", "Ja concluido", DVR_AG_CONCLUIDO, 1700001000);
  add_ag("ch-1", "Canal Um", "Ja cancelado", DVR_AG_CANCELADO, 1700002000);
  add_ag("ch-1", "Canal Um", "Com erro",     DVR_AG_ERRO,      1700003000);
  add_ag("ch-1", "Canal Um", "Elegivel 3",   DVR_AG_PENDENTE,  1700004000);
  add_gr("rec-0", "Gravacao Zero", DVR_SMB_NAO_CONFIGURADO);
  add_gr("rec-1", "Gravacao Um",   DVR_SMB_ENVIADO);
  add_gr("rec-2", "Gravacao Dois", DVR_SMB_PENDENTE);

  gv_go("dvr-lista");
  gv_tick();
  CHECK(focus == 2903, "D-01 arrival skips Concluido/Cancelado/Erro and preserves index (2903)");
  send_key_r(SDLK_UP, 0);
  CHECK(focus == 2903, "D-01 Up from first eligible schedule does not enter ineligible rows");
  send_key_r(SDLK_DOWN, 0);
  CHECK(focus == 2910, "D-01: BAIXO do agendamento vai a primeira gravacao (2910)");
  send_key_r(SDLK_DOWN, 0);
  CHECK(focus == 2911, "D-01: BAIXO anda pelas linhas (2911)");
  send_key_r(SDLK_RIGHT, 0);
  CHECK(focus == 2921, "D-01: DIREITA vai a Apagar da linha (2921)");
  send_key_r(SDLK_LEFT, 0);
  CHECK(focus == 2911, "D-01 Left moves to recording row (2911)");
  send_key_r(SDLK_UP, 0);
  CHECK(focus == 2910, "D-01 Up keeps play column (2910)");
  send_key_r(SDLK_UP, 0);
  CHECK(focus == 2903, "D-01 Up from first recording returns to last eligible schedule (2903)");
  send_key_r(SDLK_DOWN, 0);
  CHECK(focus == 2910, "D-01: BAIXO volta a gravacao (2910)");
  send_key_r(SDLK_RIGHT, 0);
  CHECK(focus == 2920, "D-01: DIREITA vai a Apagar (2920)");

  /* Mandatory explicit confirmation: Cancel, Back, repeat blocked, single delete. */
  send_key_r(SDLK_RETURN, 0);
  CHECK(dvr_conf_ativo && focus == GV_DVR_ID_CONF_CANCEL && fk_del_calls == 0,
        "DVR delete confirmation opens on safe Cancelar (2928) with 0 delete calls");
  send_key_r(SDLK_RETURN, 1); /* held OK repeat */
  CHECK(dvr_conf_ativo && fk_del_calls == 0, "DVR confirmation blocks repeat on Cancelar");
  send_key_r(SDLK_RIGHT, 0);
  CHECK(focus == GV_DVR_ID_CONF_APAGAR, "DVR confirmation Right selects Apagar (2929)");
  send_key_r(SDLK_RETURN, 1); /* held OK repeat on Apagar */
  CHECK(dvr_conf_ativo && fk_del_calls == 0, "DVR confirmation blocks repeat on Apagar");
  send_key_r(SDLK_LEFT, 0);
  CHECK(focus == GV_DVR_ID_CONF_CANCEL, "DVR confirmation Left returns to Cancelar (2928)");
  send_key_r(SDLK_ESCAPE, 0);
  CHECK(!dvr_conf_ativo && !strcmp(screen, "dvr-lista") && focus == 2920 && fk_del_calls == 0,
        "DVR confirmation Back cancels without deleting and stays in dvr-lista");

  /* Reopen -> confirm deletes rec-0 exactly once. */
  send_key_r(SDLK_RETURN, 0);
  send_key_r(SDLK_RIGHT, 0);
  send_key_r(SDLK_RETURN, 0);
  CHECK(!dvr_conf_ativo && fk_del_calls == 1 && !strcmp(fk_last_del_id, "rec-0") &&
        fk_ngr == 2 && focus == 2920,
        "DVR confirmation deletes target once by stable ID and focuses next row");

  /* External mutation during confirmation: target rec-1 removed externally -> never deletes rec-2! */
  send_key_r(SDLK_RETURN, 0);
  CHECK(dvr_conf_ativo && !strcmp(dvr_conf_id, "rec-1"), "confirmation latched stable ID rec-1");
  fk_gr[0] = fk_gr[1]; fk_ngr = 1; /* external removal shifted rec-2 into index 0 */
  send_key_r(SDLK_RIGHT, 0);
  send_key_r(SDLK_RETURN, 0);
  CHECK(!dvr_conf_ativo && fk_del_calls == 1 && fk_ngr == 1 && !strcmp(fk_gr[0].id, "rec-2"),
        "stable ID revalidation refuses to delete shifted recording rec-2");

  /* Delete failure preserves row and focus. */
  fk_del_fail_next = 1;
  send_key_r(SDLK_RETURN, 0);
  send_key_r(SDLK_RIGHT, 0);
  send_key_r(SDLK_RETURN, 0);
  CHECK(!dvr_conf_ativo && fk_del_calls == 2 && fk_ngr == 1 && focus == 2920,
        "DVR delete failure preserves remaining recording and restores focus");

  /* Profile switch while confirmation is open resets confirmation cleanly. */
  send_key_r(SDLK_RETURN, 0);
  CHECK(dvr_conf_ativo, "confirmation active before profile change");
  profile = 2;
  gv_tick();
  CHECK(!dvr_conf_ativo, "profile switch invalidates pending DVR delete confirmation");
  profile = 1;
  gv_tick();

  /* Delete final recording + cancel final eligible schedule -> D-02 (2930). */
  focus = 2920;
  send_key_r(SDLK_RETURN, 0);
  send_key_r(SDLK_RIGHT, 0);
  send_key_r(SDLK_RETURN, 0);
  CHECK(fk_ngr == 0 && focus == 2903, "after last recording deleted, focus returns to eligible schedule 2903");
  send_key_r(SDLK_RETURN, 0);
  CHECK(fk_cancel_calls == 1 && focus == GV_DVR_ID_VOLTAR,
        "cancelling last eligible schedule moves focus to Voltar (2930)");
  send_key_r(SDLK_ESCAPE, 0);
}

static void test_companion_all(void) {
  edremoto_definir_agora(fk_ed_clock);
  edremoto_reiniciar_estado();
  g5ui_open("grade");
  gv_tick();

  /* D-04a: paired Companion opens GV_ED_ENVIADO, focus 2944, sends invite. */
  fk_cel_tem_rede = 1; fk_cel_conectado = 0; fk_cel_has_pending = 0;
  fk_ncomp = 1; fk_comp_chamar_calls = 0;
  memset(&fk_comp[0], 0, sizeof fk_comp[0]);
  snprintf(fk_comp[0].celId, sizeof fk_comp[0].celId, "cel-henrique");
  snprintf(fk_comp[0].nome, sizeof fk_comp[0].nome, "Henrique");
  fk_comp[0].online = 1;

  f05_now_ms = 100000;
  gv_edremoto_abrir();
  CHECK(!strcmp(screen, "edremoto-tv") && gv_ed_modo == GV_ED_ENVIADO && focus == GV_ED_ID_QR,
        "D-04a paired Companion enters GV_ED_ENVIADO focused on Usar QR (2944)");
  CHECK(fk_comp_chamar_calls == 1 && !strcmp(fk_comp_last_id, "cel-henrique") &&
        !strcmp(fk_comp_last_motivo, "chamar_editor"),
        "D-04a sends Companion invite on open");
  CHECK(strstr(fk_cel_last_html, i18n("Editor no celular")) != NULL &&
        strstr(fk_cel_last_html, "<title>#") == NULL &&
        strstr(fk_cel_last_html, "button.on{background:#") != NULL,
        "ed_html snprintf formats title and accent hex in the right slots");

  /* Pressing Usar QR before 20 s cancels invite and opens clean QR (D-04c, no warning). */
  f05_now_ms += 5000;
  gv_tick();
  CHECK(gv_ed_modo == GV_ED_ENVIADO, "D-04a still waiting before 20 s");
  send_key_r(SDLK_RETURN, 0);
  CHECK(gv_ed_modo == GV_ED_QR && !gv_ed_convite_ativo && focus == 2942 &&
        !strcmp(fk_comp_last_motivo, "cancelado"),
        "D-04a Usar QR cancels invite and switches to clean GV_ED_QR (focus 2942)");
  send_key_r(SDLK_ESCAPE, 0);

  /* D-04b: real 20 s timeout (19999 ms still waiting -> 20000 ms switches to GV_ED_QR_AVISO). */
  f05_now_ms = 200000;
  gv_edremoto_abrir();
  CHECK(gv_ed_modo == GV_ED_ENVIADO && gv_ed_convite_ativo && focus == GV_ED_ID_QR,
        "D-04b starts waiting with active invite");
  f05_now_ms = 219999;
  gv_tick();
  CHECK(gv_ed_modo == GV_ED_ENVIADO && gv_ed_convite_ativo && focus == GV_ED_ID_QR,
        "D-04b at 19999 ms stays in GV_ED_ENVIADO");
  f05_now_ms = 220000;
  gv_tick();
  CHECK(gv_ed_modo == GV_ED_QR_AVISO && !gv_ed_convite_ativo && focus == 2942 &&
        !strcmp(fk_comp_last_motivo, "cancelado"),
        "D-04b at 20000 ms expires invite and switches to GV_ED_QR_AVISO (focus 2942)");
  /* Late phone response MUST NOT reopen GV_ED_ENVIADO. */
  fk_cel_conectado = 1;
  f05_now_ms += 1000;
  gv_tick();
  CHECK(gv_ed_modo == GV_ED_QR_AVISO && gd_ed_tipo() == GV_ED_QR_AVISO,
        "D-04b late phone connection never reopens GV_ED_ENVIADO");
  fk_cel_conectado = 0;
  send_key_r(SDLK_ESCAPE, 0);

  /* D-04a phone opens page before 20 s -> does not time out after 25 s. */
  f05_now_ms = 300000;
  gv_edremoto_abrir();
  f05_now_ms += 4000;
  fk_cel_conectado = 1;
  f05_now_ms += 25000;
  gv_tick();
  CHECK(gv_ed_modo == GV_ED_ENVIADO && gv_ed_convite_ativo,
        "D-04a connected phone stays in GV_ED_ENVIADO past 20 s");
  fk_cel_conectado = 0;
  send_key_r(SDLK_ESCAPE, 0);

  /* D-04c: no paired Companion -> immediate GV_ED_QR; no LAN -> GV_ED_SEM_REDE. */
  fk_ncomp = 0;
  fk_cel_tem_rede = 1;
  gv_edremoto_abrir();
  CHECK(gv_ed_modo == GV_ED_QR && focus == 2942,
        "D-04c without paired Companion opens directly in GV_ED_QR (focus 2942)");
  send_key_r(SDLK_ESCAPE, 0);

  fk_cel_tem_rede = 0;
  gv_edremoto_abrir();
  CHECK(gv_ed_modo == GV_ED_SEM_REDE && focus == 2942,
        "D-04c without LAN URL opens GV_ED_SEM_REDE without invalid address");
  send_key_r(SDLK_ESCAPE, 0);

  /* D-04d: exact 48 h boundary (172799 s valid, 172800 s expired) + held OK single renewal. */
  fk_cel_tem_rede = 1;
  fk_ed_now = 1700100000;
  edremoto_reiniciar_estado();
  edremoto_definir_agora(fk_ed_clock);
  edremoto_encerrar();
  gv_edremoto_abrir();
  CHECK(gv_ed_modo == GV_ED_QR && !gd_ed_vencido(), "D-04d fresh 48 h code is valid");
  fk_ed_now = 1700100000 + 48 * 3600 - 1;
  gv_tick();
  CHECK(!gd_ed_vencido() && gv_ed_modo == GV_ED_QR, "D-04d at 48h-1s code is still valid");
  fk_ed_now = 1700100000 + 48 * 3600;
  gv_tick();
  CHECK(gd_ed_vencido() && gv_ed_modo == GV_ED_QR_AVISO && focus == 2942,
        "D-04d at exact 48h code expires to GV_ED_QR_AVISO focused on Novo codigo (2942)");

  unsigned r0 = gv_ed_renov_seq;
  send_key_r(SDLK_RETURN, 0);
  send_key_r(SDLK_RETURN, 1);
  send_key_r(SDLK_RETURN, 1);
  send_key_r(SDLK_RETURN, 1);
  CHECK(gv_ed_renov_seq == r0 + 1 && !gd_ed_vencido() && gv_ed_modo == GV_ED_QR,
        "D-04d held OK renews code exactly once and clears expired state");

  /* D-08@DEMJa: pending edits open GV_ED_REVISAR directly, Back preserves, Aplicar/Descartar work. */
  char code[16] = "";
  CHECK(edremoto_codigo_atual(code, sizeof code, NULL, NULL) && code[0],
        "D-08 precondition: active remote code available");
  char payload[512];
  snprintf(payload, sizeof payload,
    "{\"code\":\"%s\",\"auto_commit\":0,\"reset_seq\":%u,\"edits\":[{\"id\":\"ch-1\",\"nome\":\"Canal Um HD\"}]}",
    code, gv_edremoto_reset_seq);
  snprintf(fk_cel_pending, sizeof fk_cel_pending, "%s", payload);
  fk_cel_has_pending = 1;
  gv_tick();
  CHECK(edremoto_pendentes() == 1 && gv_ed_modo == GV_ED_REVISAR && focus == 2940,
        "D-08 incoming staged edit enters GV_ED_REVISAR focused on Aplicar (2940)");
  send_key_r(SDLK_RIGHT, 0);
  CHECK(focus == 2941, "D-08 Right focuses Descartar (2941)");
  send_key_r(SDLK_LEFT, 0);
  CHECK(focus == 2940, "D-08 Left returns to Aplicar (2940)");

  /* Back closes sheet WITHOUT discarding pending edits; reopening returns straight to D-08. */
  send_key_r(SDLK_ESCAPE, 0);
  CHECK(strcmp(screen, "edremoto-tv") != 0 && edremoto_pendentes() == 1,
        "D-08 Back closes sheet while preserving pending edits");
  fk_ncomp = 1; /* even with Companion paired, pending edits take priority (rule 1) */
  gv_edremoto_abrir();
  CHECK(gv_ed_modo == GV_ED_REVISAR && focus == 2940,
        "D-08 reopening with pending edits opens GV_ED_REVISAR directly (no QR/invite)");

  /* Aplicar commits edits and restores focus to 2942. */
  send_key_r(SDLK_RETURN, 0);
  CHECK(edremoto_pendentes() == 0 && gv_ed_modo == GV_ED_QR && focus == 2942,
        "D-08 Aplicar commits edits and restores focus to 2942");

  /* Stage another edit and test Descartar (2941). */
  gv_edremoto_novo();
  CHECK(edremoto_codigo_atual(code, sizeof code, NULL, NULL) && code[0], "fresh code for Descartar");
  snprintf(payload, sizeof payload,
    "{\"code\":\"%s\",\"auto_commit\":0,\"reset_seq\":%u,\"edits\":[{\"id\":\"ch-2\",\"oculto\":1}]}",
    code, gv_edremoto_reset_seq);
  snprintf(fk_cel_pending, sizeof fk_cel_pending, "%s", payload);
  fk_cel_has_pending = 1;
  gv_tick();
  CHECK(edremoto_pendentes() == 1 && gv_ed_modo == GV_ED_REVISAR && focus == 2940,
        "D-08 second staged edit enters review");
  send_key_r(SDLK_RIGHT, 0);
  send_key_r(SDLK_RETURN, 0);
  CHECK(edremoto_pendentes() == 0 && gv_ed_modo == GV_ED_QR && focus == 2942 &&
        strstr(fk_cel_last_status, "\"reset\"") != NULL,
        "D-08 Descartar drops staged edits, notifies phone reset, restores focus 2942");
  send_key_r(SDLK_ESCAPE, 0);

  /* Profile/account switch cancels active invite and discards stale LAN payloads. */
  fk_ncomp = 1;
  gv_edremoto_abrir();
  CHECK(gv_ed_modo == GV_ED_ENVIADO && gv_ed_convite_ativo,
        "profile-switch precondition: active Companion invite");
  CHECK(edremoto_codigo_atual(code, sizeof code, NULL, NULL) && code[0], "code before profile switch");
  snprintf(payload, sizeof payload,
    "{\"code\":\"%s\",\"auto_commit\":0,\"reset_seq\":%u,\"edits\":[{\"id\":\"ch-1\",\"nome\":\"Stale\"}]}",
    code, gv_edremoto_reset_seq);
  snprintf(fk_cel_pending, sizeof fk_cel_pending, "%s", payload);
  fk_cel_has_pending = 1;
  profile = 2;
  gv_tick();
  CHECK(!gv_ed_convite_ativo && !fk_cel_has_pending && edremoto_pendentes() == 0 &&
        gv_ed_modo == GV_ED_QR && focus == 2942,
        "profile switch cancels invite, drains stale LAN payload, and resets session safely");
  profile = 1;
  gv_tick();
  send_key_r(SDLK_ESCAPE, 0);
  edremoto_definir_agora(NULL);
}

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(SDL_Init(SDL_INIT_TIMER) == 0);
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && dir[0]);
  dados_iniciar(dir);
  ajustes_dir(dir);
  context();
  seed_guide();

  test_mv_ilha_saida();
  test_dvr_all();
  test_companion_all();

  SDL_Quit();
  printf("%s: Fluxo 05 Trilha 1C DVR + Companion (%d failures)\n",
         failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
