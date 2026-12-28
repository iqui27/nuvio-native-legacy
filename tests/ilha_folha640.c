// A FOLHA DE 640 DA ILHA NA TV (docs/ui-direto/ILHA-FOLHA-640.md), no app inteiro:
//   1. toda folha tem 640, presa ao relogio, e a altura segue o conteudo;
//   2. so `centro` leva a folha ao meio da tela;
//   3. a acao feita oferece Desfazer, Detalhes e Fechar, nesta ordem, e Detalhes
//      entrega o titulo uma vez; na pagina dele e no player o botao some;
//   4. o botao que a folha mostra em foco e o que ela responde.
//   bash tests/ilha_folha640.sh
#define main fluxo01_main
#include "fluxo01_ilha_shot.c"
#undef main
#include "diarionuvem.h"
#include "idioma.h"
#include "ilhasinais.h"
#include "modal21.h"

static int desfez;
static void desfazerN(const void *c) { (void)c; desfez++; }
static GfxRect medir(void) {
  GfxRect r = {0};
  assert(ilha_modal_aberto());
  assert(ilha_rect(&r.x, &r.y, &r.w, &r.h));
  return r;
}
static void presa(GfxRect r) {
  assert(fabsf(r.w - MODAL21_FOLHA_W) < 1.f);
  assert(fabsf(r.x + r.w - (SHOT_W - REL_MARGEM_D)) < 1.f);
  assert(fabsf(r.y - MODAL21_FOLHA_TOPO) < 1.f);
  assert(r.h > 150.f && r.y + r.h < SHOT_H - 40.f);
}
static GfxRect abrir(const IlhaModal *m) {
  cena(azul);
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "folha", .tipo = ILHA_ACENTO, .texto = "Aviso", .ms = 60000u, .modal = m});
  assentar();
  abrirOk();
  return medir();
}
static void fechar(void) { ilha_modal_fechar(1); assentar(); }

static void medidas(void) {
  IlhaModal m = {.nBotoes = 1};
  snprintf(m.kicker, sizeof m.kicker, "Aviso"); snprintf(m.titulo, sizeof m.titulo, "Título");
  snprintf(m.icone, sizeof m.icone, "aj_cloud"); snprintf(m.botao[0], sizeof m.botao[0], "Fechar");
  GfxRect a = abrir(&m); presa(a); fechar();
  // cada dado a mais so aumenta a altura; sem ele, a parte some
  float antes = a.h;
  m.vistos = 3; m.total = 11;
  GfxRect b = abrir(&m); presa(b); fechar(); assert(b.h > antes + 10.f); antes = b.h;
  snprintf(m.faltaTitulo, sizeof m.faltaTitulo, "Duna");
  b = abrir(&m); presa(b); fechar(); assert(b.h > antes + 20.f); antes = b.h;
  snprintf(m.pessoas[0].nome, sizeof m.pessoas[0].nome, "Maya");
  b = abrir(&m); presa(b); fechar(); assert(b.h > antes + 20.f);
  m.centro = 1;
  b = abrir(&m); fechar();
  assert(fabsf(b.w - MODAL21_FOLHA_W) < 1.f && fabsf(b.x + b.w * .5f - SHOT_W * .5f) < 1.f);
  assert(fabsf(b.y + b.h * .5f - SHOT_H * .5f) < 1.5f);
  puts("folha 1: 640, presa ao relogio, altura pelo conteudo; centro so quando pedido");
}

// A 60 quadros: cresce da capsula, sem voltar atras nem saltar, com a borda direita parada.
static void movimento(void) {
  IlhaModal m = {.nBotoes = 1};
  snprintf(m.kicker, sizeof m.kicker, "Aviso"); snprintf(m.titulo, sizeof m.titulo, "Título");
  snprintf(m.botao[0], sizeof m.botao[0], "Fechar");
  cena(azul);
  ilha_avisar_ex(&(IlhaAvisoEx){.chave = "folha", .tipo = ILHA_ACENTO, .texto = "Aviso", .ms = 60000u, .modal = &m});
  assentar();
  GfxRect a = {0}, r;
  assert(ilha_rect(&a.x, &a.y, &a.w, &a.h));
  float w = a.w, h = a.h, maior = 0;
  int quadros = 0;
  ilha_relogio_focar(1); ilha_ok_armar(); assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO); ilha_relogio_focar(0);
  for (int i = 0; i < 90; i++) {
    passo(i % 3 ? 17 : 16);
    assert(ilha_rect(&r.x, &r.y, &r.w, &r.h));
    assert(r.w > w - 1.5f && r.h > h - 1.5f);
    assert(fabsf(r.x + r.w - (SHOT_W - REL_MARGEM_D)) < 3.f);
    if (r.h - h > .5f) quadros++;
    maior = fmaxf(maior, r.h - h);
    w = r.w; h = r.h;
  }
  printf("  abertura: %.0fx%.0f -> %.0fx%.0f em %d quadros, maior passo %.0f%%\n", a.w, a.h, w, h, quadros, 100.f * maior / (h - a.h));
  assert(fabsf(w - MODAL21_FOLHA_W) < 1.5f && quadros >= 8 && maior < .25f * (h - a.h));
  fechar();
  puts("folha 1b: a abertura cresce do relogio, sem salto");
}

static void perguntaDaConta(void) {
  cena(azul); diarionuvem_pedir_desligar(); assentar(); if (!ilha_modal_aberto()) abrirOk();
  GfxRect r = medir();
  assert(fabsf(r.x + r.w * .5f - SHOT_W * .5f) < 1.f);
  fechar();
  puts("folha 2: apagar o diario da conta fica no meio da tela");
}

static void postar(const char *pagina) {
  cena(azul); ilhaacao_abrir_sessao(); ilhaacao_pagina(pagina);
  ilhaacao_feita(&(IlhaAcao){.icone = "aj_check", .frase = "Marcado como assistido", .titulo = "Ruptura", .linha = "2022 · Drama",
    .tipo = ILHA_OK, .desfazer = desfazerN, .abre = ILHAACAO_ABRE_TITULO, .alvo = "tt11280740"});
  assentar(); abrirOk(); presa(medir());
}
static void apertar(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; app_evento(&e); passo(16);
  e.type = SDL_KEYUP; app_evento(&e);
}
static void acaoFeita(void) {
  char alvo[96];
  postar("");
  assert(ilha_modal_teste_foco() == 0);
  apertar(SDLK_RETURN); assentar(); ilhasinais_passo(agora);
  assert(desfez == 1 && !ilhaacao_pediu_abrir(alvo, sizeof alvo));
  postar(""); apertar(SDLK_RIGHT); passo(84); assert(ilha_modal_teste_foco() == 1);
  apertar(SDLK_RETURN); assentar(); ilhasinais_passo(agora);
  assert(ilhaacao_pediu_abrir(alvo, sizeof alvo) == ILHAACAO_ABRE_TITULO && !strcmp(alvo, "tt11280740"));
  assert(!ilhaacao_pediu_abrir(alvo, sizeof alvo) && desfez == 1);
  const char *const fora[] = {"tt11280740", "*"};
  for (int i = 0; i < 2; i++) {   // so Desfazer e Fechar
    postar(fora[i]); apertar(SDLK_RIGHT); passo(84); apertar(SDLK_RIGHT); passo(84);
    assert(ilha_modal_teste_foco() == 1);
    apertar(SDLK_RETURN); assentar(); ilhasinais_passo(agora);
    assert(!ilhaacao_pediu_abrir(alvo, sizeof alvo) && desfez == 1);
  }
  ilhaacao_pagina("");
  puts("folha 3: Desfazer, Detalhes, Fechar; Detalhes entrega uma vez e some na propria pagina e no player");
}

// As folhas que nao passam por IlhaModal seguem a mesma medida.
static void outrasFolhas(void) {
  cena(clara);
  for (int i = 0; i < 52; i++) {   // a carga vive 400 ms: o app a reposta a cada quadro
    ilha_atividade_detalhes(i18n("Carregamento da Home"), i18n("Carregando fileiras…"));
    ilha_atividade_carga(&(IlhaAtvCarga){NULL, 4000u, 4, 6, 11, 0, 1});
    ilha_atividade(i18n("Carregando fileiras…"), -1.f);
    if (i == 24) { ilha_relogio_focar(1); ilha_ok_armar(); assert(ilha_ok_soltar() == ILHA_OK_CONSUMIDO); ilha_relogio_focar(0); }
    passo(84);
  }
  GfxRect r = medir(); presa(r); assert(fabsf(r.h - 319.f) < 1.f); fechar();
  float alt = 0.f;
  for (int i = 0; i < 2; i++) {   // com tres botoes e com um: a altura e a mesma
    const int qual[] = {ILHA_VIVO, ILHA_JUNTOS};
    cena(azul);
    IlhaCartao c = cartao(qual[i], 0);
    ilha_cartao(qual[i], &c); assentar(); abrirOk();
    r = medir(); presa(r); fechar();
    assert(!i || fabsf(r.h - alt) < 1.f); alt = r.h;
  }
  puts("folha 4: carga da Home, Continuar assistindo e Sala na mesma folha");
}

int main(int argc, char **argv) {
  assert(argc == 2);
  setvbuf(stdout, NULL, _IOLBF, 0);
  (void)argv; saida = argv[1];
  artes_iniciar();
  motion = stderr;
  const char *dados = getenv("NUVIO_DADOS"); assert(dados);
  dados_iniciar(dados);
  assert(dados_gravar("aparencia-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", "idioma 0\nescalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"));
  assert(dados_gravar("perfis.txt", "1\t0\t1\t0\t#4831A1\tMaya\t\t\t0\n2\t1\t0\t0\t#1E88E5\tJake\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  perfis_carregar_ativo();
  ajustes_dir(dados);
  layout_modo_definir(0);
  assert(layout_tv_ativo() && ajustes_idioma() == IDIOMA_PT);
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
  medidas(); movimento(); perguntaDaConta(); acaoFeita(); outrasFolhas();
  fluxo00_shot_fechar(shot);
  puts("ilha_folha640: ok");
  return 0;
}
