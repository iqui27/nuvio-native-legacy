// Fixtures offline. A interface, as texturas e os gestos da Ilha são de produção.
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "anim.h"
#include "app.h"
#include "avisos.h"
#include "biblioteca.h"
#include "catalogo.h"
#include "ctxmenu.h"
#include "corviva.h"
#include "dados.h"
#include "detail.h"
#include "ilha.h"
#include "ilha_voo.h"
#include "ilhaacao.h"
#include "layout.h"
#include "menu.h"
#include "perfis.h"
#include "perfilsel.h"
#include "player.h"
#include "plrilha.h"
#include "relogiocap.h"
#include "salvos.h"
#include "salvospainel.h"
#include <time.h>

// As artes das pranchas do Fluxo 09 nao moram no repositorio: NV_ARTE aponta a
// pasta delas (dune-part-two-hero.jpg...). Sem ela valem as artes do app.
static char clara[256], azul[256], escura[256], nevoa[256], social[256], estreia[256];
static char poster[256], posterDuna[256], posterSocial[256], logoAzul[256], logoEstreia[256], logoSocial[256], logoClara[256];
static void arteDe(char *d, const char *nome, const char *reserva) {
  const char *dir = getenv("NV_ARTE");
  if (dir && *dir) snprintf(d, 256, "%s/%s", dir, nome);
  else snprintf(d, 256, "%s", reserva);
}
static void artes_iniciar(void) {
  arteDe(clara, "dune-part-two-hero.jpg", "deploy/app/art/28.jpg");
  arteDe(azul, "severance-hero.jpg", "deploy/app/art/23.jpg");
  arteDe(escura, "nope-hero.jpg", "deploy/app/art/04.jpg");
  arteDe(nevoa, "arrival-hero.jpg", "deploy/app/art/19.jpg");
  arteDe(social, "past-lives-hero.jpg", "deploy/app/art/08.jpg");
  arteDe(estreia, "andor-hero.jpg", "deploy/app/art/11.jpg");
  arteDe(poster, "severance-poster.jpg", "deploy/app/art/poster/00.jpg");
  arteDe(posterDuna, "dune-part-two-poster.jpg", "deploy/app/art/poster/01.jpg");
  arteDe(posterSocial, "past-lives-poster.jpg", "deploy/app/art/poster/03.jpg");
  arteDe(logoAzul, "severance-logo.png", "");
  arteDe(logoEstreia, "andor-logo.png", "");
  arteDe(logoSocial, "past-lives-logo.png", "");
  arteDe(logoClara, "dune-part-two-logo.png", "");
}
static const char *const arteEnquete = "tests/fixtures/arte/enquete-logo-480x270.png";

static Uint32 agora = 1000;
Uint32 __wrap_SDL_GetTicks(void) { return agora; }
time_t __wrap_time(time_t *out) {
  const time_t fixo = 1796765580;
  if (out) *out = fixo;
  return fixo;
}

static Fluxo00Shot shot;
static const char *saida, *fundo;
static FILE *motion;
static int contexto, atividade;
enum { HOME, AJUSTES, MENU, CONTEXTO, PERFIS, DETALHE, PLAYER, PAINEL, CENTRAL, BRANCO, BIBLIOTECA, AGENDA };
enum { AT_NADA, AT_FILEIRAS, AT_PRONTA, AT_SYNC, AT_BUSCA, AT_INSTALA };

static void passo(Uint32 ms) {
  agora += ms;
  glClearColor(contexto == BRANCO ? 1.f : .04f, contexto == BRANCO ? 1.f : .04f,
               contexto == BRANCO ? 1.f : .04f, 1.f);
  fluxo00_shot_quadro(shot, agora);
  if (contexto != BRANCO && fundo) {
    GLuint t = tex_obter(fundo);
    assert(t);
    gfx_tex_aspect_atual = tex_aspecto(fundo);
    gfx_rect((GfxRect){0, 0, SHOT_W, SHOT_H}, t, GFX_CARD, 0, 0, 0, 0, 1, 1, 1, 1);
    gfx_tex_aspect_atual = 0;
    // O degrade das pranchas: #080809 a 95 % na esquerda, zero em 70 %.
    for (int i = 0; i < 84; i++)
      gfx_cor((GfxRect){i * 16.f, 0, 16.f, SHOT_H}, 0, GFX_TOK_RGB(NV_C_BG_NEUTRAL), .95f * (1.f - (i + .5f) / 84.f));
  }
  if (contexto == PLAYER) {
    player_desenhar(agora);
    plrilha_desenhar(agora);
    return;
  }
  if (contexto == PERFIS) {
    perfilsel_atualizar(ms / 1000.f, agora);
    perfilsel_desenhar(agora);
    return;
  }
  if (contexto == AJUSTES) {
    ajustes_atualizar(ms / 1000.f, agora);
    ajustes_desenhar(agora);
  }
  if (contexto == MENU) {
    menu_atualizar(ms / 1000.f, agora);
    menu_desenhar(agora);
  }
  if (contexto == DETALHE) {
    detail_atualizar(ms / 1000.f, agora);
    detail_desenhar(agora);
  }
  if (contexto == CONTEXTO) {
    ctx_atualizar(ms / 1000.f, agora);
    ctx_desenhar(agora);
  }
  if (atividade == AT_FILEIRAS || atividade == AT_PRONTA) {
    int carregando = atividade == AT_FILEIRAS;
    ilha_atividade_detalhes(carregando ? "Home loading" : "Home loaded", carregando ? "Loading rows…" : "Ready");
    ilha_atividade_carga(&(IlhaAtvCarga){NULL, carregando ? 4000u : 8000u, carregando ? 4 : 6, 6, 11, 0, carregando});
    ilha_atividade(carregando ? "Loading rows…" : "Home loaded", -1.f);
  } else if (atividade == AT_SYNC) {
    ilha_atividade_detalhes("Home loading", "Syncing your account…");
    ilha_atividade("Syncing your account…", -1.f);
  }
  else if (atividade == AT_BUSCA) ilha_atividade_ex("Checking for updates…", -1.f, "");
  else if (atividade == AT_INSTALA) ilha_atividade_ex("Downloading the update…", .64f, "aj_download");
  ilha_relogio_visivel(contexto != CONTEXTO && contexto != PAINEL && contexto != CENTRAL);
  ilha_posicionar(contexto == AJUSTES ? 3 : contexto == DETALHE ? 2 : contexto == BIBLIOTECA ? ILHA_POS_BIBLIOTECA :
                  contexto == AGENDA ? ILHA_POS_AGENDA : 1);
  ilha_coberta(contexto == CONTEXTO || contexto == PAINEL || contexto == CENTRAL);
  ilha_desenhar(agora);
  if (contexto == PAINEL) { spainel_atualizar(ms / 1000.f, agora); spainel_desenhar(agora); }
  if (contexto == CENTRAL) { avisos_atualizar(ms / 1000.f, agora); avisos_desenhar(agora); }
}

static void assentar(void) {
  for (int i = 0; i < 22; i++) passo(84);
}

static void cena(const char *arte) {
  ilha_abrir_sessao();
  // A fila de aparelho é preservada no app. Cada caso começa sem seus avisos.
  while (ilha_aviso_vez()[0]) {
    char chave[80];
    snprintf(chave, sizeof chave, "%s", ilha_aviso_vez());
    ilha_retirar(chave);
  }
  ilhaacao_abrir_sessao();
  ajustes_definir_vidro(1);
  anim_politica_reduzida = 0;
  contexto = HOME;
  atividade = AT_NADA;
  fundo = arte;
}

static void capturar(const char *id, const char *rota) {
  char nome[512];
  assert(snprintf(nome, sizeof nome, "%s/%s.png", saida, id) < (int)sizeof nome);
  fluxo00_shot_png(shot, nome);
  printf("captura\t%s\t%s\n", id, rota);
}

static SDL_Event tecla(Uint32 tipo, SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = tipo;
  e.key.keysym.sym = k;
  return e;
}

static void teclaModal(SDL_Keycode k) {
  SDL_Event e = tecla(SDL_KEYDOWN, k);
  assert(ilha_evento(&e));
  e.type = SDL_KEYUP;
  ilha_evento(&e);
}

static void abrirOk(void) {
  ilha_relogio_focar(1);
  ilha_ok_armar();
  assert(!ilha_modal_aberto());
  assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO);
  assert(ilha_modal_aberto());
  ilha_relogio_focar(0);
  assentar();
}

static IlhaCartao cartao(int qual, int longo) {
  const char *const titulos[] = {"Severance", "Andor", "Past Lives", "Dune: Part Two"};
  const char *const artes[] = {azul, estreia, social, clara};
  const char *const logos[] = {logoAzul, logoEstreia, logoSocial, logoClara};
  const char *const posters[] = {poster, poster, posterSocial, posterDuna};
  const char *const episodios[] = {"Hello, Ms. Cobel", "One Year Later", "", ""};
  const char *const pessoas[] = {"", "", "Leo", "Maya · Watch Together"};
  const char *const sinopses[] = {
    "Mark and his team return to Lumon and find the severed floor changed while they were gone.",
    "A year has passed. Cassian takes a dangerous job as the rebellion starts to take shape.",
    "Two deeply connected childhood friends are reunited for one fateful week in New York.",
    "Paul Atreides unites with Chani and the Fremen while seeking revenge against those who destroyed his family."};
  IlhaCartao c = {.chave = "fixture", .imdb = "tt11280740", .serie = qual < 2, .t = 2, .e = 1,
                 .restanteMin = 24, .progresso = .68f, .quando = "today"};
  snprintf(c.chave, sizeof c.chave, "fixture:%d", qual);
  snprintf(c.titulo, sizeof c.titulo, "%s", longo ? "The Lord of the Rings: The Return of the King — Extended Edition" : titulos[qual]);
  snprintf(c.arte, sizeof c.arte, "%s", artes[qual]);
  snprintf(c.poster, sizeof c.poster, "%s", posters[qual]);
  snprintf(c.pessoa, sizeof c.pessoa, "%s", pessoas[qual]);
  if (!longo) snprintf(c.logo, sizeof c.logo, "%s", logos[qual]);
  snprintf(c.epNome, sizeof c.epNome, "%s", episodios[qual]);
  snprintf(c.sinopse, sizeof c.sinopse, "%s", longo ?
    "Mark and his team search for answers in the labyrinthine corridors of Lumon. Meanwhile, the mystery outside grows as old alliances are tested. A new threat forces everyone to decide what must be left behind and what can still be saved, even as the rules of the world begin to change around them." :
    sinopses[qual]);
  return c;
}

static void cartoes(void) {
  cena(clara);
  assentar(); capturar("BhYHS", "Ilha");
  ilha_relogio_focar(1); assentar(); capturar("d3Hey", "Ilha");
  cena(nevoa); contexto = BIBLIOTECA; assentar(); capturar("TgMew-pilula", "Biblioteca, pilula de 60 na linha do cabecalho");
  cena(nevoa); contexto = AGENDA; assentar(); capturar("rBjFX-pilula", "Agenda, pilula de 64 com avatar na linha do cabecalho");
  const char *const ids[] = {"dH3yU", "gSHzx", "EzHTh", "Y3eKNA"};
  const char *const artes[] = {azul, estreia, social, clara};
  for (int i = 0; i < ILHA_N_CARTOES; i++) {
    cena(artes[i]);
    IlhaCartao c = cartao(i, 0);
    ilha_cartao(i, &c); assentar();
    if (i == ILHA_VIVO) {
      capturar("HIU93", "Ilha");
      ilha_relogio_focar(1); assentar(); capturar("mjkM6", "Ilha");
    }
    abrirOk(); capturar(ids[i], "Ilha");
    if (i == ILHA_VIVO) {
      teclaModal(SDLK_RIGHT); teclaModal(SDLK_RIGHT); assentar(); capturar("OwO8e", "Ilha");
      // O cartao do player minimizado (F11-29) nao tem saida para Salvos.
      teclaModal(SDLK_RIGHT);
      assert(!ilha_pediu(NULL, NULL));
    } else if (i == ILHA_JUNTOS) {
      teclaModal(SDLK_RIGHT);
      assert(!ilha_pediu(NULL, NULL));
    }
  }
  cena(azul);
  IlhaCartao longo = cartao(ILHA_VIVO, 1);
  ilha_cartao(ILHA_VIVO, &longo); assentar(); abrirOk(); capturar("DAK98", "Ilha");
}

static IlhaModal modal(const char *titulo, const char *texto, const char *icone, int tipo,
                       const char *primeiro, const char *segundo, const char *terceiro) {
  IlhaModal m = {.tipo = tipo, .nBotoes = 1 + !!segundo + !!terceiro};
  snprintf(m.titulo, sizeof m.titulo, "%s", titulo);
  snprintf(m.texto, sizeof m.texto, "%s", texto);
  snprintf(m.icone, sizeof m.icone, "%s", icone ? icone : "");
  snprintf(m.botao[0], sizeof m.botao[0], "%s", primeiro);
  if (segundo) snprintf(m.botao[1], sizeof m.botao[1], "%s", segundo);
  if (terceiro) snprintf(m.botao[2], sizeof m.botao[2], "%s", terceiro);
  return m;
}

static void botoesIcones(IlhaModal *m, const char *i0, const char *i1, const char *i2) {
  if (i0) snprintf(m->botaoIcone[0], sizeof m->botaoIcone[0], "%s", i0);
  if (i1) snprintf(m->botaoIcone[1], sizeof m->botaoIcone[1], "%s", i1);
  if (i2) snprintf(m->botaoIcone[2], sizeof m->botaoIcone[2], "%s", i2);
}

static void aviso(const IlhaAvisoEx *e, const char *idPilula, const char *idModal) {
  ilha_avisar_ex(e);
  assentar();
  assert(!ilha_modal_aberto());
  if (idPilula) capturar(idPilula, "Ilha");
  if (idModal) { abrirOk(); capturar(idModal, "Ilha"); }
}

static void avisos(void) {
  cena(escura);
  ilha_avisar("rede", ILHA_ERRO, "aj_wifi-off", "No internet. Showing what was already saved.", 9000, 0);
  ilha_avisar("fila1", ILHA_INFO, NULL, "First queued notice", 6000, 0);
  ilha_avisar("fila2", ILHA_INFO, NULL, "Second queued notice", 6000, 0);
  assentar(); assert(ilha_esperando() == 2); capturar("SqP1K", "Ilha");

  cena(escura);
  IlhaModal trakt = modal("Trakt disconnected", "The Trakt session expired. Reconnect to keep your watch history in sync.",
                          "aj_link-2-off", ILHA_ERRO, "Reconnect", "Later", NULL);
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "grupo", .tipo = ILHA_INFO, .grupo = 1, .texto = "A new notice"});
  ilha_avisar("espera", ILHA_INFO, NULL, "An update is available", 9000, 0);
  // O aviso da central nao volta a fila quando o erro fura (ele ja apareceu):
  // para o "+2" do mockup K8uny esperam dois AVULSOS, entao vai mais um.
  ilha_avisar("espera2", ILHA_INFO, NULL, "Another notice waiting", 9000, 0);
  assentar(); ilha_ok_armar();
  aviso(&(IlhaAvisoEx){.chave = "trakt", .tipo = ILHA_ERRO, .texto = "Trakt disconnected", .ms = 9000,
                       .icone = "aj_link-2-off", .modal = &trakt}, "K8uny", NULL);
  // K8uny sai em REPOUSO (sem o aro branco de foco, so a borda vermelha e o
  // "+2"); o foco chega depois da captura, para o gtohH com os dois aneis.
  ilha_relogio_focar(1);
  assert(!strcmp(ilha_aviso_vez(), "trakt") && ilha_relogio_focado());
  assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO && !ilha_modal_aberto());
  passo(84);
  capturar("gtohH", "Ilha");
  abrirOk(); capturar("iY79x", "Ilha");
  teclaModal(SDLK_RIGHT); assentar(); capturar("mW7s5", "Ilha");
  SDL_Event e = tecla(SDL_KEYDOWN, SDLK_RETURN);
  e.key.keysym.scancode = SDL_SCANCODE_RETURN;
  ilha_evento(&e); ilha_evento(&e); assert(ilha_modal_aberto());
  SDL_Event outro = tecla(SDL_KEYUP, SDLK_RETURN);
  outro.key.keysym.scancode = SDL_SCANCODE_KP_ENTER;
  assert(ilha_evento(&outro) && ilha_modal_aberto());
  e.type = SDL_KEYUP; ilha_evento(&e);
  char chave[80];
  assert(ilha_aviso_pediu(chave, sizeof chave) == 2 && !strcmp(chave, "trakt"));

  cena(escura);
  ilha_avisar("trakt-reconectado", ILHA_OK, "aj_link-2", "Trakt reconnected", 6000u, 0);
  assentar(); capturar("qmFBZ", "Ilha, fixture de autenticação confirmada");
  cena(azul);
  IlhaCartao vivo = cartao(ILHA_VIVO, 0);
  ilha_cartao(ILHA_VIVO, &vivo);
  assentar();
  ilha_avisar("passivo", ILHA_OK, "aj_wifi", "Internet is back", 9000u, 0);
  assentar(); ilha_relogio_focar(1); ilha_ok_armar();
  assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO && !ilha_modal_aberto());
  capturar("D0dQk", "Ilha");

  cena(social);
  IlhaModal amizade = modal("Maya", "Maya wants to be your friend. Accept to see what she is watching.",
                            NULL, ILHA_ACENTO, "Accept", "Decline", NULL);
  snprintf(amizade.rostoNome, sizeof amizade.rostoNome, "Maya");
  // seYOT do Pencil: bio, chips de genero e a nota de rodape.
  snprintf(amizade.chips[0], sizeof amizade.chips[0], "Sci-Fi");
  snprintf(amizade.chips[1], sizeof amizade.chips[1], "Drama");
  snprintf(amizade.chips[2], sizeof amizade.chips[2], "Thriller");
  snprintf(amizade.rodape, sizeof amizade.rodape, "Declining doesn't notify the person.");
  aviso(&(IlhaAvisoEx){.chave = "av:amizade", .texto = "Maya wants to be your friend", .tipo = ILHA_ACENTO,
                       .rostoNome = "Maya", .modal = &amizade}, NULL, "seYOT");
  cena(social);
  // kP22I do Pencil: 2o botao "+ Save" (nunca "Later"), avatar+tempo na
  // coluna e a citacao com a barra lateral esquerda.
  IlhaModal rec = modal("Past Lives", "Maya recommended this title.", NULL, ILHA_ACENTO, "View", "Save", "Dismiss");
  snprintf(rec.arte, sizeof rec.arte, "%s", social); rec.salvos = 1;
  snprintf(rec.logo, sizeof rec.logo, "%s", logoSocial);
  snprintf(rec.rostoNome, sizeof rec.rostoNome, "Maya");
  snprintf(rec.estado, sizeof rec.estado, "2 h ago");
  snprintf(rec.fala, sizeof rec.fala, "“You'll cry at the bar scene. Trust me.”");
  botoesIcones(&rec, "aj_info", "aj_plus", NULL);
  aviso(&(IlhaAvisoEx){.chave = "av:rec", .texto = "Maya recommended Past Lives", .tipo = ILHA_ACENTO,
                       .capa = posterSocial, .modal = &rec}, NULL, "kP22I");
  cena(clara);
  IlhaModal queda = modal("The app closed on its own last time", "Sending a log helps find the cause.",
                          "aj_triangle-alert", ILHA_ERRO, "Send log", "Not now", "Dismiss");
  queda.cabecalho = 1;
  aviso(&(IlhaAvisoEx){.chave = "av:queda", .tipo = ILHA_ERRO, .texto = "The app closed on its own",
                       .modal = &queda}, NULL, "rOH9X");
}

static void sequencias(void) {
  // TOQUE CURTO de AZUL/CH+ (KEYDOWN -> KEYUP pelo despacho real de
  // app_evento): arma no descer, solta no subir e aciona a ilha. Antes do
  // conserto o KEYUP caia na limpeza do foco e o toque nunca abria o modal
  // do cartao nem acionava o aviso/ponto da vez.
  cena(azul);
  { IlhaCartao vivo = cartao(ILHA_VIVO, 0);
    ilha_cartao(ILHA_VIVO, &vivo);
    assentar();
    assert(ilha_ok_tem_acao());
    SDL_Event ev = tecla(SDL_KEYDOWN, SDLK_s);
    app_evento(&ev);
    assert(!ilha_modal_aberto());
    ev.type = SDL_KEYUP;
    app_evento(&ev);
    assert(ilha_modal_aberto());
    ilha_modal_fechar(1); assentar();
    // O toque abriu o modal e devolveu o foco: nada fica preso no relogio.
    assert(!ilha_relogio_focado());
  }
  // Outra tecla (UP) enquanto AZUL/CH+ esta armado cancela o gesto:
  // soltar AZUL/CH+ depois nao pode abrir o modal da ilha.
  { SDL_Event ev = tecla(SDL_KEYDOWN, SDLK_s);
    app_evento(&ev);
    assert(!ilha_modal_aberto() && ilha_relogio_focado());
    SDL_Event up = tecla(SDL_KEYDOWN, SDLK_UP);
    app_evento(&up);
    up.type = SDL_KEYUP;
    app_evento(&up);
    ev.type = SDL_KEYUP;
    app_evento(&ev);
    assert(!ilha_modal_aberto() && !ilha_relogio_focado());
  }
  // O mesmo gesto num aviso interativo (o ponto/acao da vez): entrega a acao.
  { ilha_avisar_ex(&(IlhaAvisoEx){.chave = "atalho-acao", .tipo = ILHA_ACENTO,
                                  .texto = "Interactive notice", .ms = 9000u, .acao = 1});
    assentar();
    assert(ilha_ok_tem_acao());
    SDL_Event ev = tecla(SDL_KEYDOWN, SDLK_PAGEUP);
    app_evento(&ev);
    ev.type = SDL_KEYUP;
    app_evento(&ev);
    char chave[80];
    assert(ilha_aviso_pediu(chave, sizeof chave) == 1 && !strcmp(chave, "atalho-acao"));
  }

  cena(nevoa);
  IlhaModal diario = modal("Keep your diary in your account?", "Your diary can follow you to other TVs on this account.",
                           "aj_shield", ILHA_ACENTO, "Keep", "Not now", NULL);
  aviso(&(IlhaAvisoEx){.chave = "diario-cofre", .tipo = ILHA_ACENTO, .icone = "aj_shield", .texto = diario.titulo, .modal = &diario,
                       .ms = 15000u, .abrir = 1}, "TPLV6", "D3xJQ");
  teclaModal(SDLK_RETURN);
  ilha_avisar("diario-ok", ILHA_OK, "aj_shield-check", "Your diary is kept in your account.", 6000u, 0);
  assentar(); capturar("nmVQg", "Ilha, fixture de confirmação da conta");

  cena(escura);
  IlhaModal player = modal("Where to play?", "You can change this in Settings.", "aj_circle-play", ILHA_ACENTO,
                            "Internal", "External", NULL);
  botoesIcones(&player, "aj_play", NULL, NULL);
  aviso(&(IlhaAvisoEx){.chave = "extplayer:pergunta", .tipo = ILHA_ACENTO, .icone = "aj_monitor-play", .texto = player.titulo,
                       .modal = &player, .ms = 60000u, .abrir = 1}, "txs4z", "we30g");

  cena(clara); ilha_ponto_enquete(1);
  assentar(); capturar("EZv63", "Ilha");
  IlhaModal convite = modal("There’s a poll for you", "What should we watch on Friday? Answers are anonymous.",
                            "aj_vote", ILHA_ACENTO, "Reply", "Not now", "Stop receiving polls");
  convite.cabecalho = 1;
  aviso(&(IlhaAvisoEx){.chave = "enquete:convite", .tipo = ILHA_ACENTO, .texto = convite.titulo,
                       .modal = &convite, .icone = "aj_vote", .abrir = 1,
                       .ms = 60000u}, "n9QLvi", "IZMQB");
  teclaModal(SDLK_ESCAPE); assentar(); ilha_relogio_focar(1); passo(84); capturar("mecIu", "Ilha");
  ilha_ok_armar(); assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO && ilha_ponto_pediu());
  snprintf(convite.botao[1], sizeof convite.botao[1], "Dismiss");
  assert(ilha_ponto_abrir("enquete:convite", &convite));
  ilha_relogio_focar(0); assentar(); capturar("o9zQJ", "Ilha");
  teclaModal(SDLK_RETURN);
  IlhaModal opcoes = modal("What should we watch on Friday?", "", NULL, ILHA_ACENTO,
                            "Dune: Part Two", "Past Lives", "Nope");
  snprintf(opcoes.arte, sizeof opcoes.arte, "%s", clara);
  botoesIcones(&opcoes, "aj_circle", "aj_circle", "aj_circle");   // enquete.c, escolha unica
  snprintf(opcoes.rodape, sizeof opcoes.rodape, "Back leaves it for later.");
  aviso(&(IlhaAvisoEx){.chave = "enquete:v2", .tipo = ILHA_ACENTO, .icone = "aj_vote", .texto = convite.titulo,
                       .modal = &opcoes, .ms = 60000u, .abrir = 1}, "aVJuV", "N996uM");
  teclaModal(SDLK_RETURN);
  IlhaModal resultado = modal("What should we watch on Friday?", "", NULL, ILHA_OK, "OK", NULL, NULL);
  resultado.resultado = 1; resultado.escolha = 1;
  snprintf(resultado.kicker, sizeof resultado.kicker, "Thanks for voting");
  for (int i = 0; i < 3; i++) {
    snprintf(resultado.lista[i], sizeof resultado.lista[i], "%s", opcoes.botao[i]);
    resultado.pct[i] = (const int[]){62, 27, 11}[i];
  }
  ilha_ponto_enquete(0);
  aviso(&(IlhaAvisoEx){.chave = "enquete:v3", .tipo = ILHA_OK, .texto = resultado.kicker, .icone = "aj_check",
                       .modal = &resultado, .ms = 30000u, .abrir = 1}, "ZqVT6", "WRMjh");
  capturar("W6Mgr", "Ilha, mesma variante de resultado de WRMjh");
  teclaModal(SDLK_ESCAPE);
  ilha_avisar("enquete:erro", ILHA_ERRO, "aj_circle-alert", "Couldn't send your vote. Try again.", 6000u, 0);
  assentar(); capturar("uuB6R", "Ilha, fixture de falha de voto");
  cena(clara);
  // bcpkd do Pencil: confirmacao limpa, sem ladrilho de icone a esquerda.
  IlhaModal feito = modal("Done", "You won't receive polls anymore", NULL, ILHA_OK, "Undo", "Ok", NULL);
  botoesIcones(&feito, "aj_undo-2", NULL, NULL);
  aviso(&(IlhaAvisoEx){.chave = ILHA_ACAO_CHAVE, .tipo = ILHA_INFO, .icone = "aj_bell-off", .texto = feito.texto,
                       .modal = &feito, .ms = 6000u}, "b0sC2", "bcpkd");

  cena(nevoa);
  IlhaModal juntos = modal("Severance", "Maya invited you to watch Severance", NULL, ILHA_ACENTO,
                            "Join", "Not now", "Don't get invites from this person");
  snprintf(juntos.arte, sizeof juntos.arte, "%s", azul);
  snprintf(juntos.rostoNome, sizeof juntos.rostoNome, "Maya");
  // s6Y67 do Pencil: o avatar junto de "Maya · now" na coluna (fora da
  // miniatura) e o botao Join com o icone de pessoas.
  snprintf(juntos.linha, sizeof juntos.linha, "Maya · now");
  botoesIcones(&juntos, "aj_users", NULL, NULL);
  aviso(&(IlhaAvisoEx){.chave = "juntos:convite", .tipo = ILHA_ACENTO, .texto = juntos.texto,
                       .rostoNome = "Maya", .capa = poster, .modal = &juntos, .ms = 12000u}, "Bibyq", "s6Y67");

  const char *const ids[] = {"Z6BBK", "PnzLG", "Qsv97", "Zjuk9"};
  for (int i = 0; i < 4; i++) {
    cena(nevoa);
    IlhaModal salvar = modal("Where does + save?", "Save to your Nuvio list or choose a connected service.",
                              "aj_bookmark", ILHA_ACENTO, i ? "Nuvio list" : "Save to Nuvio list",
                              i == 2 ? "Simkl" : i ? "Trakt" : NULL, i == 3 ? "Simkl" : NULL);
    aviso(&(IlhaAvisoEx){.chave = "salvar:onde", .tipo = ILHA_ACENTO, .icone = "aj_bookmark", .texto = salvar.titulo,
                         .modal = &salvar, .ms = 60000u, .abrir = 1}, i == 3 ? "Pjv7S" : NULL, ids[i]);
  }
}

static CatItem catalogo[6];
static void semearCatalogo(void) {
  const char *const nomes[] = {"Severance", "Dune: Part Two", "Andor", "Past Lives", "Alien", "The Martian"};
  const char *const artes[] = {azul, clara, estreia, social, escura, nevoa};
  for (int i = 0; i < 6; i++) {
    CatItem *c = &catalogo[i];
    snprintf(c->titulo, sizeof c->titulo, "%s", nomes[i]);
    snprintf(c->imdb, sizeof c->imdb, "tt1128074%d", i);
    snprintf(c->tipo, sizeof c->tipo, "movie");
    snprintf(c->poster, sizeof c->poster, "deploy/app/art/poster/%02d.jpg", i);
    snprintf(c->backdrop, sizeof c->backdrop, "%s", artes[i]);
  }
  cat_definir(catalogo, 6);
}

static GfxRect rect(void) {
  GfxRect r = {0};
  assert(ilha_rect(&r.x, &r.y, &r.w, &r.h));
  return r;
}

static void direita(void) {
  GfxRect r = rect();
  assert(fabsf(r.x + r.w - (SHOT_W - REL_MARGEM_D)) < 1.f);
  assert(fabsf(r.y - REL_TOPO) < 1.f);
}

static void track4(void) {
  cena(clara);
  for (int i = 0; i < 6; i++) assert(salvos_definir(&catalogo[i], 1));
  setenv("NUVIO_AVISOS_DEMO", "1", 0);   // fixture existente da Central
  avisos_iniciar();
  assert(avisos_lista_n() > 1);
  ilha_retirar_grupo();
  assentar();
  ilha_ok_armar(); assert(ilha_ok_soltar() == ILHA_OK_SALVOS);
  GfxRect r = rect();
  spainel_abrir_de(r.x, r.y, r.w, r.h);
  contexto = PAINEL; assentar();
  // A produção abre na primeira aba da faixa (Sense); o estado TrLuV é o da
  // aba Salvos, então o fixture navega nela antes de capturar.
  spainel_ir_aba(0);
  assentar();
  assert(spainel_aberto() && spainel_da_ilha() && spainel_aba_atual() == 0);
  capturar("TrLuV", "Track 4, Painel Saved ancorado na Ilha, renderer da base");
  // Ao entrar na aba Salvos a produção já põe o foco no primeiro cartaz da
  // grade (spainel_ir_aba). O Baixo seguinte anda na própria grade, como no
  // estado z3ZBX4; a âncora da Ilha é o que este harness prova.
  assert(spainel_foco_indice() == 0);
  capturar("z3ZBX4", "Track 4, foco no primeiro pôster, renderer da base");
  SDL_Event e = tecla(SDL_KEYDOWN, SDLK_DOWN);
  spainel_evento(&e); assentar();
  spainel_ir_aba(3);
  assentar(); assert(spainel_aba_atual() == 3);
  capturar("WxfnF", "Track 4, aba Alerts, renderer da base");
  spainel_fechar(); assentar();
  contexto = HOME;
  ilha_avisar("avisos", ILHA_ACENTO, "sino", "3 new notices", 9000u, 1);
  assentar();
  ilha_ok_armar(); assert(ilha_ok_soltar() == ILHA_OK_CENTRAL);
  e = tecla(SDL_KEYDOWN, SDLK_s);
  assert(avisos_evento(&e));
  contexto = CENTRAL; assentar();
  assert(avisos_teste_foco() == 0);
  capturar("a5yzT", "Track 4, Central independente, renderer da base");
  e = tecla(SDL_KEYDOWN, SDLK_RETURN);
  assert(avisos_evento(&e)); passo(84); passo(84);
  capturar("qNxHT", "Track 4, OK retido por 168 ms na Central, renderer da base");
  e = tecla(SDL_KEYDOWN, SDLK_ESCAPE);
  assert(avisos_evento(&e) && !avisos_aberto());
  avisos_encerrar();
}

static void contextos(void) {
  cena(nevoa); contexto = AJUSTES;
  assert(ajustes_iniciar());
  assentar(); direita(); capturar("rNe5V", "Ajustes e Ilha, renderers de produção");
  atividade = AT_BUSCA; assentar(); direita(); capturar("BLP7i", "Ajustes e atividade da Ilha");
  atividade = AT_INSTALA; assentar(); capturar("yJuTi", "Ajustes e trilho de instalação");
  atividade = AT_NADA;
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "atualizacao", .tipo = ILHA_OK, .icone = "check",
    .texto = "You're on the latest version (2.1.4)", .kicker = "Up to date", .ms = 6000u});
  ajustes_encerrar();
  // O caminho da referencia dRqQn e Settings > About > Updates: a tela
  // reabre ja em Sobre e ajuda com o foco na linha da atualizacao, que e o
  // mais fundo que o caminho vai neste runtime (o v2 da ilha fica por cima).
  { extern void ajustes_abrir_opcao(int op);
    extern int ajustes_teste_op_atualizar(void);
    ajustes_abrir_opcao(ajustes_teste_op_atualizar()); }
  assert(ajustes_iniciar());
  assentar(); direita(); capturar("dRqQn", "Ajustes e aviso de versão da Ilha");
  // sGVST: o mesmo aviso que ajustes.c manda quando o PIN do perfil e criado.
  ilha_retirar("atualizacao"); assentar();
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "ajustes-pin", .tipo = ILHA_OK, .icone = "aj_check",
    .texto = "PIN do perfil criado", .ms = 4500u, .comHora = 1});
  assentar(); direita(); capturar("sGVST", "Ajustes e aviso do PIN na Ilha");
  ajustes_encerrar();

  cena(clara); contexto = MENU;
  menu_abrir_sobre(1); assentar(); direita();
  capturar("HUC6c", "Sidebar e Ilha, renderers de produção");
  menu_fechar(); assentar(); direita();
  menu_sobre();   // libera o "sobre" da camada como em producao: sem ele a
                  // rail recolhida fica suprimida na captura seguinte
  passo(16);      // o frame da captura e o DEPOIS do latch limpo
  capturar("j7XW5r", "Rail em repouso e Ilha, renderers da base");
  const char *dir = getenv("NUVIO_DADOS");
  assert(dados_gravar("ajustes.txt", "idioma 1\nmenuTopoLocal 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"));
  ajustes_dir(dir);
  menu_abrir_sobre(1); assentar(); direita(); capturar("AmZpp", "Menu superior e Ilha, renderers da base");
  menu_fechar();

  cena(escura); contexto = CONTEXTO;
  // Um aviso enfileirado também fica sob o menu quando a Ilha está coberta.
  ilha_avisar("ctx-fixture", ILHA_ERRO, NULL, "Should remain hidden", 6000u, 0);
  ctx_abrir_salvo(&catalogo[0]);
  assentar(); assert(ctx_aberto() && !ilha_mostrou("ctx-fixture"));
  capturar("sTCt5", "Menu de contexto da base, Ilha coberta");
  ctx_abrir_sessao();

  cena(social); contexto = PERFIS;
  perfilsel_iniciar(); assentar();
  capturar("yv7WS", "Seletor de perfis da base, fora da camada da Ilha");

  cena(nevoa); contexto = DETALHE;
  HomeItem item = {.indice = 1, .rect = {64, 420, 384, 216}, .arte = nevoa, .titulo = catalogo[1].titulo};
  detail_abrir(&item); assentar(); direita();
  capturar("tozMn", "Detalhe e Ilha, renderers de produção");
  detail_fechar_seco();
}

static void playerCapsula(void) {
  cena(azul); contexto = PLAYER;
  player_abrir(0, NULL);
  player_shot_video(1);
  player_shot_estado(agora, 900.f, 3600.f, 1, 0, 0, 0);
  assentar();
  GfxRect r;
  // O guia parental da abertura passa antes da capsula em repouso.
  for (int i = 0; i < 40 && plrilha_rect(&r) && r.h > 100.f; i++) {
    player_shot_estado(agora, 900.f, 3600.f, 1, 0, 0, 0);
    assentar();
  }
  capturar("XfFd3", "Player, OSD e relógio");
  assert(plrilha_rect(&r) && fabsf(r.h - REL_H) < 1.f);
  player_shot_esconder();
  player_toast_ex("Dolby Vision didn't start. Using HDR10.", 5000u, "aj_info", 1);   // como app.c ao recuar do Dolby Vision
  assentar(); assert(plrilha_rect(&r) && fabsf(r.h - REL_H) < 1.f);
  capturar("F2Cwo", "Player, chamada real de player_toast com OSD oculto");
  player_shot_toast(agora, NULL, NULL, 0, PLR_ASP_ORIGINAL);
  assentar(); assert(plrilha_rect(&r) && fabsf(r.h - REL_H) < 1.f);
  capturar("zej5X", "Player, ciclo de proporção e pontos do renderer de produção");
  agora += 60000u;
  assentar(); assert(!plrilha_rect(&r));
  capturar("bnBCR", "Player, OSD oculto e toast vencido");
  capturar("u1hqG", "Player, mesma pose de tela cheia de bnBCR");
}

static void logRect(const char *nome, unsigned ms, GfxRect r) {
  fprintf(motion, "%s t=%u ms rect=%.2f,%.2f %.2fx%.2f\n", nome, ms, r.x, r.y, r.w, r.h);
}

static int desfez;
// O contexto é uma CÓPIA feita pela ilha no registro (ilhaacao.h): a ação
// usa a cópia e o harness confere no contador global que rodou uma vez só.
static void desfazer(const void *ctx) {
  assert(ctx && *(const int *)ctx == 0);
  ++desfez;
}

static void atividadeEVoos(void) {
  cena(clara); atividade = AT_FILEIRAS;
  assentar(); capturar("J7lfYx", "Ilha");
  abrirOk(); capturar("sumw7", "Ilha");
  atividade = AT_PRONTA; assentar(); capturar("WrR8i", "Ilha");
  teclaModal(SDLK_RETURN); assert(!ilha_modal_aberto());
  cena(clara); atividade = AT_SYNC;
  assentar(); capturar("PEeZO", "Ilha");

  cena(clara); assentar();
  IlhaAcao feito = {.icone = "aj_bookmark", .frase = "Saved to Nuvio list", .titulo = "Dune: Part Two",
                    .thumb = posterDuna, .tipo = ILHA_ACENTO, .voar = 1, .desfazer = desfazer, .ctx = &desfez, .ctxN = sizeof desfez};
  // Representa a ação no cartaz. A partir do aviso, a produção anima a capa.
  ilhaacao_feita(&feito);
  passo(16); capturar("motion-acao-000", "Movimento");
  for (int i = 0; i < 4; i++) passo(60);
  for (int i = 0; i < 3; i++) passo(60);
  // A pílula assenta a largura na mola da Ilha (~430 ms); a captura de
  // paridade vai aqui, com a frase e o "(OK) opens" inteiros, o slot do
  // ícone preenchido e a capa ainda no voo (78 % do percurso).
  capturar("vJ3a8", "Ilha, capa em voo");
  capturar("motion-acao-436", "Movimento");
  assentar(); abrirOk(); capturar("KwGrm", "Ilha");
  teclaModal(SDLK_RETURN);
  char chave[80]; int b = ilha_aviso_pediu(chave, sizeof chave);
  assert(b == 1 && !strcmp(chave, ILHA_ACAO_CHAVE));
  ilhaacao_botao(b); ilhaacao_botao(b); assert(desfez == 1);
  fprintf(motion, "ação feita: voo e Undo único verificados\n");

  cena(azul);
  feito.voar = 0; feito.desfazer = NULL; feito.thumb = poster; feito.frase = "Removed from Continue watching";
  ilhaacao_feita(&feito); assentar(); abrirOk();
  capturar("bNd7Y", "Ilha, Done de uma ação sem Undo");
  teclaModal(SDLK_RIGHT); assert(!ilha_pediu(NULL, NULL));
  teclaModal(SDLK_RETURN);
  assert(ilha_aviso_pediu(chave, sizeof chave) == 1);

  cena(clara); IlhaCartao vivo = cartao(ILHA_VIVO, 0);
  ilha_cartao(ILHA_VIVO, &vivo); assentar();
  assert(ilha_minimizar(NULL)); passo(16);
  assert(ilha_minimizando()); capturar("motion-player-000", "Movimento");
  for (int i = 0; i < 3; i++) passo(80);
  assert(ilha_minimizando()); capturar("O6QgDN", "Ilha, quadro em voo");
  for (int i = 0; i < 4; i++) passo(80);
  assert(!ilha_minimizando()); capturar("motion-player-560", "Movimento");
  logRect("voo jogador, pouso", 560, rect());
  assentar(); capturar("R0rZi", "Ilha");
}

static float luminanciaPixel(int x, int y) {
  unsigned char rgba[4];
  glReadPixels(x, SHOT_H - 1 - y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
  float cor[3] = {rgba[0] / 255.f, rgba[1] / 255.f, rgba[2] / 255.f};
  const float preto[3] = {0.f, 0.f, 0.f};
  return .05f * (corviva_contraste(cor, preto) - 1.f);
}

static void materialERegras(void) {
  cena(clara); ajustes_definir_vidro(0);
  assentar(); ilha_relogio_focar(1); passo(84); capturar("CioVG", "Ilha");
  cena(azul); ajustes_definir_vidro(0);
  IlhaCartao vivo = cartao(ILHA_VIVO, 0), proximo = cartao(ILHA_ESTREIA, 0);
  ilha_cartao(ILHA_VIVO, &vivo); assentar(); abrirOk(); capturar("dquB3", "Ilha");

  for (int vidro = 0; vidro <= 1; vidro++) {
    cena(NULL); contexto = BRANCO; ajustes_definir_vidro(vidro);
    ilha_relogio_focar(1); assentar(); GfxRect r = rect();
    int x = (int)(r.x + r.w / 2);
    float aro = luminanciaPixel(x, (int)r.y - 6);
    float dentro = luminanciaPixel(x, (int)r.y - 2);
    float fora = luminanciaPixel(x, (int)r.y - 8);
    float fundo = luminanciaPixel(x, (int)r.y + 10);
    float contraste = 1.05f / (fundo + .05f);
    assert(contraste >= 4.5f);
    assert((aro + .05f) / (dentro + .05f) >= 3.f && (aro + .05f) / (fora + .05f) >= 3.f);
    float acento[3]; ajustes_acento(&acento[0], &acento[1], &acento[2]);
    unsigned tinta = ajustes_tinta_sobre_acento() << 8;
    float ink[3] = {GFX_TOK_RGB(tinta)};
    assert(corviva_contraste(acento, ink) >= 4.5f);
    fprintf(motion, "contraste vidro=%d texto=%.2f foco interno=%.2f externo=%.2f texto no acento=%.2f\n",
      vidro, contraste, (aro + .05f) / (dentro + .05f), (aro + .05f) / (fora + .05f), corviva_contraste(acento, ink));
  }

  cena(azul);
  ilha_cartao(ILHA_VIVO, &vivo); ilha_cartao(ILHA_ESTREIA, &proximo);
  passo(16); Uint32 inicio = agora;
  assentar(); passo(inicio + 5999u - agora);
  ilha_relogio_focar(1); ilha_ok_armar();
  passo(16); passo(6001); capturar("motion-ok-atravessa-6s", "Movimento");
  assert(!ilha_modal_aberto() && ilha_ok_soltar() == ILHA_OK_CONSUMIDO);
  IlhaCartao lido;
  assert(ilha_retomar_focado(&lido) && !strcmp(lido.chave, vivo.chave));
  fprintf(motion, "OK armado aos 5999 ms e solto após mais de 6 s: cartão VIVO preservado\n");
  ilha_modal_fechar(1);
  passo(16); passo(ILHA_ALTERNA_MS); assentar();
  capturar("motion-cartao-alternado", "Movimento");
  abrirOk(); assert(!ilha_retomar_focado(&lido));
  teclaModal(SDLK_RETURN);
  int qual = -1;
  assert(ilha_pediu(NULL, &qual) == ILHA_PEDIU_TOCAR && qual == ILHA_ESTREIA);
  fprintf(motion, "alternância livre após 6000 ms: ESTREIA confirmou o botão Watch\n");

  cena(azul); ajustes_definir_vidro(0);
  anim_politica_reduzida = 1;
  ilha_cartao(ILHA_VIVO, &vivo);
  assert(ilha_minimizar(NULL) && !ilha_minimizando());
  assentar();
  assert(fabsf(rect().h - REL_H) < .1f);
  ilha_ok_armar(); assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO && ilha_modal_aberto());
  passo(16); passo(48);   // no reduzido o conteudo velho apaga em 48 ms antes da folha
  GfxRect alvo = rect(); assert(alvo.w >= 639.f);   // o cartao do player minimizado (F11-29)
  int cx = (int)(alvo.x + alvo.w - 24.f), cy = (int)(alvo.y + 24.f);
  float l0 = luminanciaPixel(cx, cy);
  logRect("reduzido abrir", 0, alvo); capturar("motion-reduzido-000", "Movimento");
  passo(60); float l60 = luminanciaPixel(cx, cy);
  logRect("reduzido abrir", 60, rect()); capturar("motion-reduzido-060", "Movimento");
  passo(60); float l120 = luminanciaPixel(cx, cy);
  assert(fabsf(rect().w - alvo.w) < .1f && fabsf(rect().h - alvo.h) < .1f);
  assert(l0 > l60 && l60 > l120);
  logRect("reduzido abrir", NV_MOTION_FADE_REDUCED_MS, rect()); capturar("motion-reduzido-120", "Movimento");
  fprintf(motion, "reduzido: luminância medida 0/60/120 ms %.4f %.4f %.4f\n", l0, l60, l120);
  teclaModal(SDLK_ESCAPE); passo(16);
  // no reduzido a folha some parada e a capsula volta de uma vez, dentro da fusao
  for (int q = 16; q < NV_MOTION_FADE_REDUCED_MS && fabsf(rect().h - alvo.h) < .1f; q += 16) passo(16);
  assert(fabsf(rect().h - REL_H) < .1f);
  capturar("motion-reduzido-fecha-000", "Movimento");
  passo(60); passo(60);
  logRect("reduzido fechar", NV_MOTION_FADE_REDUCED_MS, rect()); capturar("motion-reduzido-fecha-120", "Movimento");
  anim_politica_reduzida = 0;
}

static void carregarArte(const char *url) {
  for (int i = 0; i < 250; i++) {
    tex_novo_quadro(); tex_bombear(16);
    if (tex_obter(url)) return;
    SDL_Delay(8);
  }
  fprintf(stderr, "arte local ausente: %s\n", url);
  abort();
}

int main(int argc, char **argv) {
  assert(argc == 2);
  setvbuf(stdout, NULL, _IOLBF, 0);
  saida = argv[1];
  artes_iniciar();
  char caminho[512];
  assert(snprintf(caminho, sizeof caminho, "%s/motion.log", saida) < (int)sizeof caminho);
  motion = fopen(caminho, "w"); assert(motion);
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  // collapseSidebar 1 = "Fixa": a rail de ícones fica na tela em repouso,
  // como na referência j7XW5r do lote (rail ao lado da pílula do relógio).
  assert(dados_gravar("ajustes.txt", "idioma 1\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\ncollapseSidebar 1\n"));
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t#4831A1\tMaya\t\t\t0\n2\t1\t0\t0\t#1E88E5\tJake\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();
  ajustes_dir(dados);
  layout_modo_definir(0);
  assert(layout_tv_ativo() && ajustes_idioma() == 1);
  app_shot_sessao_pronta();   // roteador real da ilha: logado, perfil, Home pronta
  layout_tela_definir(SHOT_W, SHOT_H);
  shot = fluxo00_shot_iniciar("Ilha TV");
  gfx_escala_ui_definir(1.f); gfx_escala_txt_definir(1.f);
  gfx_icones_dir("deploy/app/art");
  assert(gfx_snap_iniciar(SHOT_W, SHOT_H));
  assert(menu_iniciar());
  const char *const artes[] = {clara, azul, escura, nevoa, social, estreia, poster, posterDuna, posterSocial, arteEnquete};
  for (size_t i = 0; i < sizeof artes / sizeof artes[0]; i++) carregarArte(artes[i]);
  semearCatalogo();
  for (size_t i = 0; i < sizeof catalogo / sizeof catalogo[0]; i++) carregarArte(catalogo[i].poster);
  for (size_t i = 0; i < 4; i++) {
    const char *l = (const char *const[]){logoAzul, logoEstreia, logoSocial, logoClara}[i];
    if (*l) carregarArte(l);
  }
  // NV_SO="cartoes,avisos" roda so os grupos citados.
  const char *so = getenv("NV_SO");
#define GRUPO(f) do { if (!so || !*so || strstr(so, #f)) f(); } while (0)
  GRUPO(cartoes); GRUPO(avisos); GRUPO(sequencias); GRUPO(atividadeEVoos); GRUPO(track4);
  GRUPO(contextos); GRUPO(materialERegras); GRUPO(playerCapsula);
  fclose(motion);
  fluxo00_shot_fechar(shot);
  puts("fluxo01_ilha_shot: ok");
  return 0;
}
