// Fluxo 05 (Codex P1): teste integrado real de app_evento() + app_atualizar()
// com guiav5ui.c + guialembrete.c + lembrete.c:
//  - g5ui_camada_bloqueante() == 1 em parental-pin, parental-desbloqueio e
//    confirmacao de exclusao DVR;
//  - com parental-pin aberto e E-04 armado, -> e OK vao EXCLUSIVAMENTE para o
//    PIN (pin_value recebe o digito), E-04 fica adiado e reminder_requested==0;
//  - ao fechar o PIN, E-04 revalida de forma limpa e retoma a contagem!
#define sessao_logada pinSessaoLogada
#define desc_sessao_aberta pinDescAberta
#define esportes_pedir_favoritos pinSemRedeFav
#define esportes_seguir_lembretes pinSemSeguir
#define espcasar_canal pinResolverCanal
#define travarede_passo pinSemTravaRede
#define guia_item_do_canal pinItemCanal
#include "../src/app.c"
#undef sessao_logada
#undef desc_sessao_aberta
#undef esportes_pedir_favoritos
#undef esportes_seguir_lembretes
#undef espcasar_canal
#undef travarede_passo
#undef guia_item_do_canal

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

void f05pin_abrir_parental(void);
void f05pin_abrir_desbloqueio(void);
void f05pin_abrir_dvr_conf(void);
int  f05pin_abrir_dvr_conf_real(void);
void f05pin_fechar_dvr_conf(void);
int  f05pin_dvr_conf_ativo(void);
int  f05pin_focus(void);
const char *f05pin_valor(void);
const char *f05pin_screen(void);

int pinSessaoLogada(void) { return 1; }
int pinDescAberta(void) { return 1; }
void pinSemRedeFav(int forcar) { (void)forcar; }
void pinSemSeguir(void) {}
void pinSemTravaRede(Uint32 agora) { (void)agora; }
static int pinCanalDisponivel = 1;
static int pinTunePediu = 0;

int pinResolverCanal(const Lembrete *l, char *id, size_t nId,
                     char *nome, size_t nNome, char *base, size_t nBase) {
  (void)l;
  if (!pinCanalDisponivel) return 0;
  snprintf(id, nId, "ch-bbc");
  snprintf(nome, nNome, "BBC One HD");
  snprintf(base, nBase, "http://127.0.0.1/bbc");
  return 1;
}

int pinItemCanal(const char *id, const char *nome, const char *base, CatItem *out) {
  (void)nome; (void)base;
  pinTunePediu++;
  if (out) {
    memset(out, 0, sizeof *out);
    snprintf(out->imdb, sizeof out->imdb, "%s", id ? id : "");
    snprintf(out->tipo, sizeof out->tipo, "channel");
  }
  return 0; /* nao tenta abrir pipeline de video real em headless */
}

static SDL_Event makeKey(Uint32 type, SDL_Keycode sym) {
  SDL_Event e;
  memset(&e, 0, sizeof e);
  e.type = type;
  e.key.keysym.sym = sym;
  return e;
}

static int falhas = 0;
#define CHECK(ok, msg) do { \
  if (ok) printf("  ok  %s\n", msg); \
  else { printf("  FALHOU %s:%d: %s\n", __FILE__, __LINE__, msg); falhas++; } \
} while (0)

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && dir[0]);
  perfis_manter_ativo();
  dados_iniciar(dir);
  dados_gravar("ajustes.txt", "idioma 0\nidiomaAutoLocal 0\nanimacoes 0\n");
  ajustes_dir(dir);
  glem_abrir_sessao();
  glem_definir_autosintonia(1);

  /* Ativa o Guia como tela ativa para app_evento() rotear para guia_evento() -> g5ui_event(). */
  perfilSessaoAplicada = perfis_sessao_geracao();
  homePronta = 1;
  tela = TELA_GUIA;
  guia_abrir();
  g5ui_open("grade");
  CHECK(g5ui_active() && g5ui_camada_bloqueante() == 0 && appLembreteAdiado() == 0,
        "grade comum do Guia nao e camada bloqueante");

  /* Verifica predicado unificado para parental-desbloqueio e confirmacao DVR */
  f05pin_abrir_desbloqueio();
  CHECK(g5ui_camada_bloqueante() == 1 && appLembreteAdiado() == 1,
        "parental-desbloqueio marca g5ui_camada_bloqueante()==1");

  f05pin_abrir_dvr_conf();
  CHECK(g5ui_camada_bloqueante() == 1 && appLembreteAdiado() == 1,
        "confirmacao de exclusao DVR marca g5ui_camada_bloqueante()==1");
  f05pin_fechar_dvr_conf();
  CHECK(g5ui_camada_bloqueante() == 0 && appLembreteAdiado() == 0,
        "fechar confirmacao DVR libera camada bloqueante");

  /* Caso 1 (reproducao exata do Codex P1):
   * Abre parental-pin no Guia, arma E-04 e envia -> e OK via app_evento(). */
  f05pin_abrir_parental();
  CHECK(!strcmp(f05pin_screen(), "parental-pin") && g5ui_camada_bloqueante() == 1 &&
        appLembreteAdiado() == 1 && f05pin_focus() == 20 && f05pin_valor()[0] == 0,
        "parental-pin aberto com foco no digito 1 (20) e g5ui_camada_bloqueante()==1");

  glem_teste_autosintonia("Everton × Sevilla FC", "BBC One HD", "ch-bbc", 1000u);
  CHECK(glem_teste_foco() == 1, "E-04 armado em foco seguro Ficar (1)");

  /* Mesmo ANTES de app_atualizar rodar, app_evento() nao pode entregar -> nem OK ao lembrete! */
  SDL_Event ev = makeKey(SDL_KEYDOWN, SDLK_RIGHT);
  app_evento(&ev);
  ev = makeKey(SDL_KEYUP, SDLK_RIGHT);
  app_evento(&ev);
  CHECK(f05pin_focus() == 21 && glem_teste_foco() == 1,
        "-> com parental-pin aberto move o foco do PIN (20->21) e NAO altera foco do E-04");

  ev = makeKey(SDL_KEYDOWN, SDLK_RETURN);
  app_evento(&ev);
  ev = makeKey(SDL_KEYUP, SDLK_RETURN);
  app_evento(&ev);
  {
    char lid[80], lnome[120], lbase[600];
    int req = glem_pediu_assistir(lid, sizeof lid, lnome, sizeof lnome, lbase, sizeof lbase);
    CHECK(!strcmp(f05pin_valor(), "2") && req == 0 && pinTunePediu == 0,
          "OK com parental-pin aberto digita '2' no PIN e mantem reminder_requested==0");
  }

  /* Durante app_atualizar com parental-pin aberto, E-04 fica suspenso e nao dispara sintonia mesmo apos >6 s. */
  app_atualizar(0.016f, 2000u);
  CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem() && pinTunePediu == 0,
        "app_atualizar suspende E-04 enquanto parental-pin esta aberto");
  app_atualizar(0.016f, 12000u);
  CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem() && pinTunePediu == 0,
        "apos +10 s sob parental-pin, E-04 permanece adiado com 0 sintonias");

  /* Fecha o PIN com ESC via app_evento(): camada libera e app_atualizar revalida e retoma E-04! */
  ev = makeKey(SDL_KEYDOWN, SDLK_ESCAPE);
  app_evento(&ev);
  ev = makeKey(SDL_KEYUP, SDLK_ESCAPE);
  app_evento(&ev);
  CHECK(g5ui_camada_bloqueante() == 0 && appLembreteAdiado() == 0,
        "ESC fecha parental-pin e libera g5ui_camada_bloqueante()");
  app_atualizar(0.016f, 12100u);
  CHECK(glem_cartao_aberto() && glem_autosintonia_contagem() && glem_teste_foco() == 1,
        "ao fechar parental-pin, E-04 revalida de forma limpa e retoma a contagem");

  /* Limpa E-04 atual via ESC em app_evento() (agora sem PIN, E-04 recebe o ESC). */
  ev = makeKey(SDL_KEYDOWN, SDLK_ESCAPE);
  app_evento(&ev);
  ev = makeKey(SDL_KEYUP, SDLK_ESCAPE);
  app_evento(&ev);
  CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem(),
        "sem camada bloqueante, ESC cancela E-04 normalmente");

  /* Caso 2: Lembrete real vencendo DURANTE parental-pin fica adiado e abre ao fechar o PIN. */
  lembrete_esquecer_todos();
  glem_abrir_sessao();
  f05pin_abrir_parental();
  time_t agora = time(NULL);
  lembrete_alternar("sport:ev-pin-app", "BBC One HD", "Arsenal × Chelsea", "sports|soccer",
                    agora - 5, agora + 1800);
  app_atualizar(0.016f, 20000u);
  CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem() && pinTunePediu == 0,
        "lembrete real vencido durante parental-pin fica adiado");
  ev = makeKey(SDL_KEYDOWN, SDLK_RIGHT);
  app_evento(&ev);
  ev = makeKey(SDL_KEYDOWN, SDLK_RETURN);
  app_evento(&ev);
  CHECK(!strcmp(f05pin_valor(), "2") && !glem_cartao_aberto() && pinTunePediu == 0,
        "-> e OK durante lembrete adiado vao exclusivamente para o PIN");
  ev = makeKey(SDL_KEYDOWN, SDLK_ESCAPE);
  app_evento(&ev);
  ev = makeKey(SDL_KEYUP, SDLK_ESCAPE);
  app_evento(&ev);
  app_atualizar(0.016f, 21100u);
  CHECK(glem_cartao_aberto() && glem_autosintonia_contagem() && glem_teste_foco() == 1,
        "fechar parental-pin revalida e abre E-04 com foco seguro Ficar (1)");

  /* Caso 3 (Codex R2 P2-1): confirmar exclusao DVR real com E-04 armado (prazo restante)
   * chama glem_aviso_curto("Gravacao apagada") e NAO pode destruir o E-04 suspenso! */
  {
    char dvrDir[512], tsPath[576], gravTxt[1024];
    int tunesAntes;
    snprintf(dvrDir, sizeof dvrDir, "%s/dvr-fixture", dir);
    dvr_definir_pasta(dvrDir);

    /* 3a: Prazo restante durante o modal */
    snprintf(tsPath, sizeof tsPath, "%s/rec-1.ts", dvrDir);
    dvr_reiniciar_estado();
    snprintf(gravTxt, sizeof gravTxt,
             "rec-1\tch-bbc\tBBC One HD\tJogo Gravado 1\t%s\t\t1700000000\t1700003600\t1048576\t0\t0\t0\n",
             tsPath);
    dados_gravar("dvr-gravacoes.txt", gravTxt);
    CHECK(dvr_listar_gravacoes(NULL, 0) == 1, "fixture DVR real carregada (rec-1)");

    lembrete_esquecer_todos();
    glem_abrir_sessao();
    glem_definir_autosintonia(1);
    tunesAntes = pinTunePediu;
    CHECK(f05pin_abrir_dvr_conf_real() == 1 && f05pin_dvr_conf_ativo() == 1 &&
          g5ui_camada_bloqueante() == 1 && f05pin_focus() == 2928,
          "modal real de confirmacao DVR aberto em Cancelar (2928)");
    glem_teste_autosintonia("Everton × Sevilla FC", "BBC One HD", "ch-bbc", 30000u);
    app_atualizar(0.016f, 31000u);
    CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem() && pinTunePediu == tunesAntes,
          "E-04 suspenso com ~5 s restantes enquanto modal DVR esta aberto");

    ev = makeKey(SDL_KEYDOWN, SDLK_RIGHT); app_evento(&ev);
    ev = makeKey(SDL_KEYUP, SDLK_RIGHT);   app_evento(&ev);
    CHECK(f05pin_focus() == 2929 && glem_teste_foco() == 1 && pinTunePediu == tunesAntes,
          "-> no modal DVR vai para Apagar (2929) sem tocar no E-04");

    ev = makeKey(SDL_KEYDOWN, SDLK_RETURN); app_evento(&ev);
    ev = makeKey(SDL_KEYUP, SDLK_RETURN);   app_evento(&ev);
    CHECK(f05pin_dvr_conf_ativo() == 0 && g5ui_camada_bloqueante() == 0 &&
          dvr_listar_gravacoes(NULL, 0) == 0 && pinTunePediu == tunesAntes,
          "OK em Apagar remove gravacao real, fecha modal e dispara aviso curto sem sintonia prematura");

    app_atualizar(0.016f, 31100u);
    CHECK(glem_cartao_aberto() == 1 && glem_autosintonia_contagem() == 1 && glem_teste_foco() == 1,
          "P2-1 (prazo restante): no tick pos-modal, E-04 retoma integralmente apos glem_aviso_curto");
    app_atualizar(0.016f, 36200u);
    CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem() && pinTunePediu == tunesAntes + 1,
          "P2-1 (prazo restante): contagem retomada conclui sintonia apos os 5 s restantes");

    /* 3b: Prazo vencido durante o modal (tanto com >6 s passados no modal quanto ja vencido ao adiar) */
    dvr_reiniciar_estado();
    snprintf(gravTxt, sizeof gravTxt,
             "rec-2\tch-bbc\tBBC One HD\tJogo Gravado 2\t%s\t\t1700000000\t1700003600\t2097152\t0\t0\t0\n",
             tsPath);
    dados_gravar("dvr-gravacoes.txt", gravTxt);
    CHECK(dvr_listar_gravacoes(NULL, 0) == 1, "fixture DVR real carregada (rec-2)");

    glem_abrir_sessao();
    glem_definir_autosintonia(1);
    tunesAntes = pinTunePediu;
    CHECK(f05pin_abrir_dvr_conf_real() == 1 && g5ui_camada_bloqueante() == 1,
          "modal real DVR aberto para caso prazo vencido");
    glem_teste_autosintonia("Arsenal × Chelsea", "BBC One HD", "ch-bbc", 50000u);
    /* Primeiro tick adiado ja com >=6 s vencidos (adiadoRestaMs == 1 ms) e mais 10 s sob o modal */
    app_atualizar(0.016f, 57000u);
    app_atualizar(0.016f, 67000u);
    CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem() && pinTunePediu == tunesAntes,
          "E-04 com prazo vencido sob modal DVR permanece suspenso com 0 sintonias");

    ev = makeKey(SDL_KEYDOWN, SDLK_RIGHT);  app_evento(&ev);
    ev = makeKey(SDL_KEYUP, SDLK_RIGHT);    app_evento(&ev);
    ev = makeKey(SDL_KEYDOWN, SDLK_RETURN); app_evento(&ev);
    ev = makeKey(SDL_KEYUP, SDLK_RETURN);   app_evento(&ev);
    CHECK(f05pin_dvr_conf_ativo() == 0 && dvr_listar_gravacoes(NULL, 0) == 0 &&
          pinTunePediu == tunesAntes,
          "confirmacao DVR com E-04 vencido apaga gravacao e fecha modal");

    app_atualizar(0.016f, 67100u);
    CHECK(glem_cartao_aberto() == 1 && glem_autosintonia_contagem() == 1 && glem_teste_foco() == 1,
          "P2-1 (prazo vencido): E-04 retoma no tick seguinte pos-modal");
    app_atualizar(0.016f, 67120u);
    CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem() && pinTunePediu == tunesAntes + 1,
          "P2-1 (prazo vencido): sintonia preservada conclui imediatamente apos retomada");

    /* 3c: Cancelar exclusao DVR continua preservando gravacao e retomando E-04 */
    dvr_reiniciar_estado();
    snprintf(gravTxt, sizeof gravTxt,
             "rec-3\tch-bbc\tBBC One HD\tJogo Gravado 3\t%s\t\t1700000000\t1700003600\t1048576\t0\t0\t0\n",
             tsPath);
    dados_gravar("dvr-gravacoes.txt", gravTxt);
    glem_abrir_sessao();
    glem_definir_autosintonia(1);
    tunesAntes = pinTunePediu;
    CHECK(f05pin_abrir_dvr_conf_real() == 1 && f05pin_focus() == 2928,
          "modal real DVR aberto para cancelamento");
    glem_teste_autosintonia("Milan × Inter", "BBC One HD", "ch-bbc", 80000u);
    app_atualizar(0.016f, 81000u);
    ev = makeKey(SDL_KEYDOWN, SDLK_RETURN); app_evento(&ev); /* Cancelar */
    ev = makeKey(SDL_KEYUP, SDLK_RETURN);   app_evento(&ev);
    CHECK(f05pin_dvr_conf_ativo() == 0 && dvr_listar_gravacoes(NULL, 0) == 1 &&
          pinTunePediu == tunesAntes,
          "cancelar modal DVR mantem gravacao intacta");
    app_atualizar(0.016f, 81100u);
    CHECK(glem_cartao_aberto() == 1 && glem_autosintonia_contagem() == 1,
          "cancelar modal DVR tambem retoma E-04 normalmente");

    /* 3d: glem_aviso_curto() quando ocioso (modo == 0) preserva comportamento normal */
    glem_abrir_sessao();
    glem_aviso_curto("Aviso ocioso");
    app_atualizar(0.016f, 90000u);
    CHECK(!glem_cartao_aberto() && !glem_autosintonia_contagem(),
          "glem_aviso_curto ocioso nao abre cartao interativo nem autosintonia");
    ev = makeKey(SDL_KEYDOWN, SDLK_RETURN);
    CHECK(glem_evento(&ev) == 0, "glem_aviso_curto ocioso nao consome OK");
    ev = makeKey(SDL_KEYDOWN, SDLK_ESCAPE);
    CHECK(glem_evento(&ev) == 0, "glem_aviso_curto ocioso nao consome ESC");
  }

  if (falhas) {
    printf("f05_1b_pin_app: %d FALHA(S)\n", falhas);
    return 1;
  }
  puts("PASS: f05_1b_pin_app (Codex P1: app_evento + g5ui_camada_bloqueante + E-04).");
  return 0;
}
