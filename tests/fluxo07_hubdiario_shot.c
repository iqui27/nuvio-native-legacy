// Provas de T-01, T-02/T4, T9 e T10. A semente do mural também alimenta os testes
// de S-05, com a mesma identidade e as mesmas artes do catálogo local.
#ifndef F07_HUBDIARIO_FIXTURE
#include <time.h>
#define time f07_hd_time
#define main fluxo07_lote1_original
#include "fluxo07_lote1_shot.c"
#undef main
#undef time
#include "fluxo07_visual.h"
#include "f07_motion.h"
#include "conquistas.h"
#include "companionui.h"
#endif

#include "diarionomes.h"

typedef struct {
  const char *slug, *nome;
  int ano, dia, minutos, t, e, nota;
  unsigned flags;
} HDObra;

static const HDObra hd_obras[] = {
  { "severance", "Severance", 2022, 28, 0, 2, 8, 9, 0 },
  { "dune-part-two", "Dune: Part Two", 2024, 27, 166, 0, 0, 0, 0 },
  { "the-bear", "The Bear", 2022, 25, 0, 3, 2, 0, 0 },
  { "past-lives", "Past Lives", 2023, 24, 0, 0, 0, 9, DIARIO_F_CORACAO },
  { "andor", "Andor", 2022, 22, 0, 1, 9, 0, 0 },
  { "oppenheimer", "Oppenheimer", 2023, 20, 0, 0, 0, 0, DIARIO_F_JUNTOS },
  { "blade-runner-2049", "Blade Runner 2049", 2017, 19, 0, 0, 0, 0, DIARIO_F_DORMIU },
  { "arrival", "Arrival", 2016, 17, 0, 0, 0, 10, 0 },
  { "interstellar", "Interstellar", 2014, 16, 169, 0, 0, 0, 0 },
  { "nope", "Nope", 2022, 15, 130, 0, 0, 0, 0 },
  { "the-batman", "The Batman", 2022, 14, 176, 0, 0, 0, 0 },
  { "talk-to-me", "Talk to Me", 2023, 13, 95, 0, 0, 0, 0 },
#ifdef F07_HUBDIARIO_FIXTURE
  // S-05 e S-33 exibem apenas a página 1. Filmes e episódios anteriores
  // reproduzem o acervo de 9 filmes e 32 episódios desses dois roteiros.
  { "severance", "Severance", 2022, 12, 0, 2, 7, 0, 0 },
  { "the-bear", "The Bear", 2022, 11, 0, 3, 1, 0, 0 },
  { "andor", "Andor", 2022, 10, 0, 1, 8, 0, 0 },
  { "severance", "Severance", 2022, 9, 0, 2, 6, 0, 0 },
#else
  { "pulp-fiction", "Pulp Fiction", 1994, 12, 154, 0, 0, 0, 0 },
  { "barbarian", "Barbarian", 2022, 11, 102, 0, 0, 0, 0 },
  { "smile", "Smile", 2022, 10, 119, 0, 0, 0, 0 },
  { "kill-bill-vol-1", "Kill Bill: Vol. 1", 2003, 9, 111, 0, 0, 0, 0 },
#endif
};

static void hd_arte(char *dst, size_t cap, const HDObra *obra, const char *tipo) {
  const char *base = getenv("NV_F07_ARTE");
  assert(base && *base);
  int n = snprintf(dst, cap, "%s/f01/%s-%s.jpg", base, obra->slug, tipo);
  assert(n > 0 && (size_t)n < cap);
  FILE *f = fopen(dst, "rb");
  assert(f);
  fclose(f);
}

// t03-v2.json · seedDiario41. ID do registro sem o sufixo de temporada e
// episódio, que a própria diarioui_foco_chave() acrescenta para as séries.
static void hd_semear_diario(void) {
  static const char *const ids[] = { "tt11280740", "tt14452776", "tt9253284" };
  CatItem *cat = calloc(3, sizeof *cat);
  int series = 0;
  assert(cat);
  diario_esquecer();
  diario_dono("f07-t03-v2");
  diario_iniciar();
  for (int i = 0; i < 16; i++) {
    const HDObra *obra = &hd_obras[i];
    char arte[512], cartaz[512];
    char tipo = obra->t ? DIARIO_SERIE : DIARIO_FILME;
    hd_arte(arte, sizeof arte, obra, "hero");
    hd_arte(cartaz, sizeof cartaz, obra, "poster");
    addDiario(obra->slug, tipo, obra->t, obra->e, dataUtc(2026, 11, obra->dia, 19, 0),
              obra->nota, obra->flags, i == 0 ? (1u << 0) | (1u << 9) : 0,
              (obra->flags & DIARIO_F_JUNTOS) ? 2 : 0, 0, obra->minutos * 60,
              DIARIO_ORIG_PLAYER, 0, obra->nome, obra->ano, arte);
    diario_nome_definir_tipo(obra->slug, tipo, obra->nome, obra->ano, cartaz);
    if (i < 8 && tipo == DIARIO_SERIE) {
      CatItem *c = &cat[series];
      snprintf(c->imdb, sizeof c->imdb, "%s", ids[series++]);
      snprintf(c->tipo, sizeof c->tipo, "series");
      snprintf(c->titulo, sizeof c->titulo, "%s", obra->nome);
      snprintf(c->meta, sizeof c->meta, "%d", obra->ano);
      snprintf(c->poster, sizeof c->poster, "%s", cartaz);
      snprintf(c->backdrop, sizeof c->backdrop, "%s", arte);
    }
  }
  assert(series == 3);
  cat_definir_tudo(cat, series, NULL, 0);
  free(cat);
  for (int i = 17; i <= 41; i++) {
    char id[24], nome[24];
    snprintf(id, sizeof id, "seed-%d", i);
    snprintf(nome, sizeof nome, "Seed %d", i);
    int flags = i <= 18 ? DIARIO_F_DORMIU : i <= 22 ? DIARIO_F_JUNTOS : 0;
    // Páginas 3 a 6. As datas aproximadas preservam a ordem sem
    // alimentar Ritmo. As primeiras duas páginas têm datas próprias.
    static const int dias[] = { 7, 7, 6, 6, 6, 3, 2, 2 };
    int dia = i < 25 ? dias[i - 17] : 1;
    int hora = 21 - (i < 25 ? i - 17 : i - 25);
    if (i >= 25) flags |= DIARIO_F_DATA_APROX;
    addDiario(id, DIARIO_SERIE, 0, 0, dataUtc(2026, 11, dia, hora, 0),
              i < 26 ? 8 : 0, flags, 0, (flags & DIARIO_F_JUNTOS) ? 2 : 0,
              0, 0, DIARIO_ORIG_PLAYER, 0, nome, 2026, "");
  }
  assert(diario_n(0) == 41);
  diarioui_relogio_teste = dataUtc(2026, 11, 30, 20, 14);
}

#ifndef F07_HUBDIARIO_FIXTURE

#define HD_PORTA "porta:diario"
#define HD_PRIMEIRO "diario:severance:2:8"
#define HD_SEGUNDO "diario:dune-part-two"
#define HD_PAG2 "diario:interstellar"

enum HDTeste { PORTA, CARGA, DADOS, ATUALIZOU, STALE, DESLIGOU, FALHA, FOCO, PAGINA };
static PerfilDados hd_novembro;
static Fluxo00Shot hd_tela;
static const char *hd_saida;
static Uint32 hd_agora;
static long long hd_epoch = RELOGIO_FIXO;
static int hd_vidro, hd_reduzido;
static int hd_marcos, hd_video;
static int hd_copias, hd_passadas;

// R9.7: no intervalo sem conteúdo, a conta sintética cede o lugar ao
// Diário local vazio. O acervo original deve continuar intacto na volta.
static Uint32 hd_desligar_em;
static int hd_desligado;

static void hd_conta(int primeira) {
  gravarSessaoTeste();
  assert(dados_gravar("perfis.txt",
    "1\t0\t1\t0\t#795DFF\tAna\t\t\t0\n"
    "2\t0\t0\t0\t#EC4E53\tBruno\t\t\t0\n"
    "3\t0\t0\t0\t#00BAA3\tCaio\t\t\t0\n"));
  perfis_carregar_ativo();
  trakt_definir("nvteste-token", "nvteste-cliente");
  if (primeira) {
    hd_semear_diario();
    // A Jornada Modern Essentials precisa de uma obra vista fora do mês das provas.
    addDiario("tt6751668", DIARIO_FILME, 0, 0, dataUtc(2026, 6, 1, 19, 0), 0, 0, 0, 0,
              0, 7920, DIARIO_ORIG_PLAYER, 0, "Parasite", 2019, "deploy/app/art/poster/11.jpg");
  } else {
    diario_esquecer();
    diario_dono("f07-t03-v2");
    diario_iniciar();
    caca_perfil_trocado();
  }
  assert(diario_n(0) == 42);
  semearJornadasTravasECelulares();
  static const TravaPerfil perfis[] = {
    { 1, 1, 0, 0, "Ana", "", "#7C5CFF" },
    { 2, 0, 0, 0, "Bruno", "", "#E0565B" },
    { 3, 0, 0, 0, "Caio", "", "#00A88F" }
  };
  trava_definir_perfis(perfis, 3, 1);
  hd_desligado = 0;
  assert(perfil_servico_atual() == 3);
}

static void hd_conta_local(void) {
  limparEstadoPerfilUI();
  sessao_sair();
  trakt_esquecer();
  diario_esquecer();
  diario_dono("hd-sem-historico");
  diario_iniciar();
  caca_perfil_trocado();
  assert(perfil_servico_atual() == 0 && diario_n(0) == 0 && caca_n() == 0);
  hd_desligado = 1;
  hd_desligar_em = 0;
}

static void hd_fixture(void) {
  static const char *const amigos[] = { "Bruno", "Caio", "Duda", "Eva" };
  static const char *const detalhes[] = { "3 seasons · 18 episodes", "Movie · watched twice",
                                          "Series · 7 episodes", "Movie · rated 9" };
  static SvEvento ev[4];
  caca_iniciar();
  companion_iniciar();
  salvos_iniciar();
  hd_conta(1);
  for (int i = 0; i < 4; i++) {
    snprintf(ev[i].pessoaId, sizeof ev[i].pessoaId, "nuvio:%d", i + 1);
    snprintf(ev[i].pessoaNome, sizeof ev[i].pessoaNome, "%s", amigos[i]);
    snprintf(ev[i].imdb, sizeof ev[i].imdb, "tt11280740");
    snprintf(ev[i].tipo, sizeof ev[i].tipo, "series");
    snprintf(ev[i].titulo, sizeof ev[i].titulo, "Severance");
    ev[i].fonte = SV_FONTE_NUVIO;
    ev[i].acao = SV_FIM;
    ev[i].reacao = SV_REAC_NADA;
    ev[i].quando = RELOGIO_FIXO - 3600 * (i + 1);
  }
  socialvis_definir_feed(ev, 4);
  assert(socialvis_n_amigos() == 4);
  // A consulta mensal de T9 é um snapshot de serviço. A lista do Diário é local.
  hd_novembro = (PerfilDados){
    .ano = 2026, .mes = 11, .nome = "Ana", .minutos = 14 * 60,
    .filmes = 9, .episodios = 23, .diasAtivosMes = 12, .nDestaques = 4,
    .ultimaSync = RELOGIO_FIXO - 3 * 3600
  };
  for (int i = 0; i < 4; i++) {
    PerfilDestaque *d = &hd_novembro.destaques[i];
    snprintf(d->id, sizeof d->id, "%s", hd_obras[i].slug);
    snprintf(d->titulo, sizeof d->titulo, "%s", hd_obras[i].nome);
    snprintf(d->detalhe, sizeof d->detalhe, "%s", detalhes[i]);
    hd_arte(d->backdrop, sizeof d->backdrop, &hd_obras[i], "hero");
    hd_arte(d->poster, sizeof d->poster, &hd_obras[i], "poster");
  }
}

static void hd_relogio(void) {
  perfil_teste_definir_agora_ms(hd_agora, hd_epoch);
}

static void hd_atualizar(int ms) {
  assert(ms >= 0 && ms <= 100);
  hd_agora += (Uint32)ms;
  hd_relogio();
  if (hd_desligar_em && hd_agora >= hd_desligar_em) hd_conta_local();
  perfil_atualizar(ms / 1000.f, hd_agora);
  if (perfil_pediu_diario()) {
    int ano, mes;
    perfil_mes_selecionado(&ano, &mes);
    assert(ano == 2026 && mes == 11 && !diarioui_aberto());
    diarioui_abrir_mes(ano, mes);
    perfil_fechar();
    if (perfil_t01_ativo()) diarioui_entrada_pronta();
    assert(!perfil_pediu_diario());
    assert(diarioui_teste_n() == 41);
    // As 16 chaves obrigatórias de t03-v2 já incluem 13 filmes.
    assert(diarioui_teste_filtro_contagem(1) == 13);
    assert(diarioui_teste_filtro_contagem(2) == 28);
    assert(diarioui_teste_filtro_contagem(3) == 12);
    assert(diarioui_teste_filtro_contagem(4) == 3);
    assert(diarioui_teste_filtro_contagem(5) == 5);
  }
  SDL_Event guardado;
  if (perfil_t01_fila_tomar(diarioui_aberto(), &guardado)) diarioui_evento(&guardado);
  if (diarioui_aberto()) diarioui_atualizar(ms / 1000.f, hd_agora);
}

static void hd_avancar(int ms) {
  assert(ms >= 0);
  while (ms > 17) { hd_atualizar(17); ms -= 17; }
  hd_atualizar(ms);
}

static void hd_tecla(SDL_Keycode k) {
  if (diarioui_aberto()) {
    if (k == SDLK_RETURN && perfil_t01_descarta_ok()) return;
    teclaDiario(k);
    if (diarioui_quer_sair()) {
      perfil_t01_voltar();
      diarioui_fechar();
      perfil_abrir();
      perfil_focar_chave(HD_PORTA);
    }
  } else teclaPerfil(k);
}

static const char *hd_foco(void) {
  return diarioui_aberto() ? diarioui_foco_chave() : perfil_foco_chave();
}

static void hd_reiniciar(void) {
  if (diarioui_aberto()) diarioui_fechar();
  perfil_encerrar();
  hd_desligar_em = 0;
  if (hd_desligado) hd_conta(0);
  hd_agora += 1000;
  hd_relogio();
  assert(perfil_iniciar());
  perfil_abrir();
  perfil_definir_dados(&hd_novembro);
  hd_avancar(1300);
  assert(!strcmp(hd_foco(), HD_PORTA));
}

static void hd_abrir(void) {
  hd_tecla(SDLK_RETURN);
  hd_avancar(500);
  assert(diarioui_aberto() && !perfil_t01_ativo() && !strcmp(hd_foco(), HD_PRIMEIRO));
}

static void hd_resposta(int sucesso, PerfilEstado erro) {
  unsigned g = perfil_geracao_t9();
  int p = perfis_ativo(), srv = perfil_servico_atual();
  if (sucesso) perfil_definir_dados_pedido(&hd_novembro, p, srv, 2026, 11, g);
  else perfil_definir_estado_pedido(erro, NULL, p, srv, 2026, 11, g);
  if (!sucesso && erro == PERFIL_ESTADO_DESCONECTADO)
    hd_desligar_em = hd_agora + (hd_reduzido ? 60 : 120);
}

static void hd_pedido(void) {
  if (hd_desligado) hd_conta(0);
  perfil_definir_dados(NULL);
  perfil_definir_carregando(1);
  assert(perfil_estado() == PERFIL_ESTADO_CARREGANDO);
}

static void hd_desenhar(const char *nome);

static void hd_preparar(enum HDTeste caso) {
  hd_reiniciar();
  switch (caso) {
    case PORTA:
      if (hd_tela.fbo) hd_desenhar("hub antes de T-01");
      hd_tecla(SDLK_RETURN);
      break;
    case CARGA: hd_pedido(); break;
    case DADOS:
    case FALHA:
      hd_pedido();
      hd_avancar(1500);
      assert(perfil_teste_t9_esqueleto() >= .55f);
      hd_resposta(caso == DADOS, PERFIL_ESTADO_INDISPONIVEL);
      assert(perfil_estado() == (caso == DADOS ? PERFIL_ESTADO_PRONTO : PERFIL_ESTADO_INDISPONIVEL));
      break;
    case ATUALIZOU:
      perfil_definir_carregando(1);
      assert(perfil_estado() == PERFIL_ESTADO_ATUALIZANDO);
      hd_avancar(300);
      assert(perfil_teste_t9_esqueleto() == 0.f);
      hd_resposta(1, PERFIL_ESTADO_PRONTO);
      break;
    case STALE:
      hd_resposta(0, PERFIL_ESTADO_INDISPONIVEL);
      assert(perfil_estado() == PERFIL_ESTADO_STALE);
      break;
    case DESLIGOU:
      hd_resposta(0, PERFIL_ESTADO_DESCONECTADO);
      assert(perfil_estado() == PERFIL_ESTADO_DESCONECTADO);
      break;
    case FOCO: hd_abrir(); break;
    case PAGINA: hd_abrir(); hd_tecla(SDLK_PAGEDOWN); break;
  }
  hd_atualizar(0);
}

static void hd_desenhar_coberto(const char *nome, int coberta) {
  int completos = 0;
  for (int i = 0; i < 120 && completos < 2; i++) {
    f07v_begin(hd_tela, hd_agora);
    if (diarioui_aberto()) {
      if (perfil_t01_ativo()) perfil_t01_desenhar(hd_agora, diarioui_desenhar_conteudo);
      else diarioui_desenhar(hd_agora);
    } else perfil_desenhar(hd_agora);
    if (perfil_t01_ativo()) {
      hd_copias += gfx_modal_blur_capturas;
      hd_passadas += gfx_modal_blur_passadas;
      if (gfx_modal_blur_capturas) assert(gfx_modal_blur_w == 480 && gfx_modal_blur_h == 270);
    }
    ilha_relogio_visivel(1);
    ilha_posicionar(ILHA_POS_PERFIL);
    ilha_coberta(coberta);
    ilha_desenhar(hd_agora);
    glFlush();
    completos = f07v_ready(nome) ? completos + 1 : 0;
  }
  assert(completos == 2);
}

static void hd_desenhar(const char *nome) {
  hd_desenhar_coberto(nome, 0);
}

static void hd_conferir(enum HDTeste caso, int ms) {
  const int marco = hd_reduzido ? 60 : 120;
  const char *esperado = HD_PORTA;
  if (caso == PORTA) {
    float u, p = perfil_teste_t01_progresso(&u);
    float t = hd_reduzido ? f07_c01(ms / 120.f) : f07_curva_B(ms / 500.f);
    assert(fabsf(t - p) < .001f);
    assert(fabsf(u - (hd_reduzido ? t : f07_jan((float)ms, 120, 280))) < .001f);
    if (hd_reduzido || ms > 120) esperado = HD_PRIMEIRO;
  }
  if (caso == FOCO) esperado = ms > 0 ? HD_SEGUNDO : HD_PRIMEIRO;
  if (caso == PAGINA) {
    float grade, ed;
    int pg = diarioui_teste_pagina_visivel(&grade, &ed);
    assert(pg == (ms >= marco));
    if (ms == marco) assert(grade < .001f && ed < .001f);
    if (ms > 0 && ms < marco) assert(grade > 0 && grade < 1 && fabsf(grade - ed) < .001f);
    esperado = ms >= marco ? HD_PAG2 : HD_PRIMEIRO;
  }
  if (caso == DESLIGOU) {
    assert(hd_desligado == (ms >= marco));
    assert(diario_n(0) == (ms >= marco ? 0 : 42));
  }
  if (caso == FALHA && ms >= marco) esperado = "perfil:tentar";
  if (caso == DADOS) assert((perfil_teste_t9_esqueleto() > 0.f) == (ms < (hd_reduzido ? 60 : 80)));
  assert(!strcmp(hd_foco(), esperado));
  assert(ajustes_animacoes_reduzidas() == hd_reduzido && ajustes_vidro() == hd_vidro);
}

typedef struct { enum HDTeste caso; int ms, vidro, red; const char *id; } HDPose;

static const HDPose hd_poses[] = {
  { PORTA, 0, 1, 0, "BDkrL" }, { PORTA, 160, 1, 0, "F1P1gN" },
  { PORTA, 320, 1, 0, "CDQ5e" }, { PORTA, 500, 1, 0, "mhFC1" },
  { PORTA, 60, 1, 1, "n67ot2" }, { PORTA, 320, 0, 0, "IcRvh" },
  { CARGA, 100, 1, 0, "MZgHD" },
  { DADOS, 0, 1, 0, "FJXX1" }, { DADOS, 40, 1, 0, "BIsD7" },
  { DADOS, 100, 1, 0, "PYYAS" }, { DADOS, 240, 1, 0, "deWlx" },
  { ATUALIZOU, 80, 1, 0, "W0oKYB" }, { STALE, 20, 1, 0, "cfNjH" },
  { DESLIGOU, 80, 1, 0, "OaMUa" }, { DESLIGOU, 135, 1, 0, "D2X3j" },
  { DADOS, 90, 1, 1, "sOMov" }, { DADOS, 100, 0, 0, "QiU3a" },
  { FOCO, 0, 1, 0, "UOd9w" }, { FOCO, 40, 1, 0, "QrFvy" },
  { FOCO, 75, 1, 0, "OynCn" }, { FOCO, 160, 1, 0, "nb3Fi" },
  { PAGINA, 80, 1, 0, "EJjkT" }, { PAGINA, 120, 1, 0, "XPcMZ" },
  { PAGINA, 150, 1, 0, "c0tpX" }, { PAGINA, 320, 1, 0, "RDfIb" },
  { FOCO, 30, 1, 1, "dbupA" }, { FOCO, 90, 1, 1, "ApUwr" },
  { PAGINA, 60, 1, 1, "B9vwjA" }, { PAGINA, 150, 0, 0, "uWYrH" }
};

static void hd_foto(enum HDTeste teste, int ms, const char *nome) {
  hd_preparar(teste);
  if (teste == PORTA && ms > 0) hd_desenhar("T-01 em 0 ms");
  if (teste == FOCO && ms > 0) hd_tecla(SDLK_RIGHT);
  hd_avancar(ms);
  hd_conferir(teste, ms);
  hd_desenhar(nome);
  if (teste == FALHA) {
    // Interior de Tentar, fora de texto e ícone. Em M o botão já usa
    // todo o acento, mesmo com mensagem ainda invisível.
    unsigned char px[4];
    float cor[3];
    ajustes_acento(&cor[0], &cor[1], &cor[2]);
    glBindFramebuffer(GL_FRAMEBUFFER, hd_tela.fbo);
    glReadPixels(113, SHOT_H - 1 - 491, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, px);
    assert(glGetError() == GL_NO_ERROR);
    int bate = 1;
    for (int c = 0; c < 3; c++) if (fabsf(px[c] - cor[c] * 255.f) > 2.f) bate = 0;
    assert(bate == (ms >= (hd_reduzido ? 60 : 120)));
  }
  f07v_save(hd_tela, hd_saida, hd_vidro, nome, hd_foco(), ms);
}

// R10.1–8. Os registros têm identidade completa (série + temporada + episódio).
static void hd_teste_r10(void) {
  const int m = hd_reduzido ? 60 : 120;
  const int fim = hd_reduzido ? 120 : 320;
  const char *alvos[] = { HD_SEGUNDO, "diario:the-bear:3:2", "diario:past-lives", "diario:andor:1:9" };
  // Sair de Detalhes devolve a placa e a chave ao mesmo slot. Uma
  // próxima ação ou seta nunca pode operar sobre a capa vizinha.
  hd_preparar(FOCO);
  hd_tecla(SDLK_RIGHT);
  hd_avancar(160);
  hd_tecla(SDLK_RETURN);
  assert(!strcmp(hd_foco(), "diario:acao:nota"));
  hd_tecla(SDLK_RIGHT);
  hd_tecla(SDLK_RIGHT);
  assert(!strcmp(hd_foco(), "diario:acao:detalhes"));
  char id[96], tipo;
  hd_tecla(SDLK_RETURN);
  assert(diarioui_pediu_titulo(id, sizeof id, &tipo));
  assert(!strcmp(id, "dune-part-two") && tipo == DIARIO_FILME);
  hd_tecla(SDLK_RIGHT);
  int slot;
  diarioui_teste_zona(&slot);
  assert(slot == 1 && !strcmp(hd_foco(), HD_SEGUNDO));
  hd_tecla(SDLK_RIGHT);
  assert(!strcmp(hd_foco(), alvos[1]));

  // OK e a próxima direção podem chegar antes da atualização do quadro.
  // O OK antigo não deve escolher um filtro nem acionar outra obra.
  hd_preparar(FOCO);
  hd_tecla(SDLK_RIGHT);
  hd_tecla(SDLK_RETURN);
  assert(!strcmp(hd_foco(), HD_SEGUNDO));
  hd_avancar(30);
  hd_tecla(SDLK_UP);
  hd_avancar(160);
  assert(!strcmp(hd_foco(), "diario:filtro:tudo"));
  hd_preparar(FOCO);
  hd_tecla(SDLK_RIGHT);
  hd_avancar(30);
  hd_tecla(SDLK_RETURN);
  hd_tecla(SDLK_RIGHT);
  hd_avancar(160);
  assert(!strcmp(hd_foco(), alvos[1]));

  hd_preparar(FOCO);
  for (int i = 0; i < 4; i++) {
    hd_tecla(SDLK_RIGHT);
    assert(!strcmp(hd_foco(), alvos[i])); // no próprio KEYDOWN
    hd_avancar(125);
  }
  hd_avancar(160);
  assert(!strcmp(hd_foco(), alvos[3]));
  hd_preparar(PAGINA);
  hd_avancar(m / 2);
  float antes, depois;
  assert(diarioui_teste_pagina_visivel(&antes, NULL) == 0);
  hd_tecla(SDLK_PAGEDOWN);
  assert(diarioui_teste_pagina_visivel(&depois, NULL) == 0 && fabsf(antes - depois) < .001f);
  hd_avancar(m / 2 - 1);
  assert(!strcmp(hd_foco(), HD_PRIMEIRO));
  hd_atualizar(1);
  assert(diarioui_teste_pagina_visivel(&depois, NULL) == 2 && depois <= .001f);
  assert(!strcmp(hd_foco(), "diario:seed-17"));
  hd_avancar(fim - m);
  hd_tecla(SDLK_PAGEUP);
  hd_avancar(fim);
  assert(!strcmp(hd_foco(), HD_PAG2));
  hd_tecla(SDLK_PAGEUP);
  hd_avancar(m - 1);
  assert(!strcmp(hd_foco(), HD_PAG2));
  hd_atualizar(1);
  assert(!strcmp(hd_foco(), HD_PRIMEIRO));
  hd_avancar(fim - m);
  hd_tecla(SDLK_UP);
  hd_tecla(SDLK_PAGEDOWN);
  hd_avancar(fim);
  assert(!strcmp(hd_foco(), "diario:filtro:tudo"));
  hd_tecla(SDLK_DOWN);
  assert(!strcmp(hd_foco(), HD_PAG2));
  for (int i = 0; i < 3; i++) { hd_tecla(SDLK_PAGEDOWN); hd_avancar(fim); }
  hd_tecla(SDLK_DOWN);
  for (int i = 0; i < 3; i++) hd_tecla(SDLK_RIGHT);
  hd_avancar(160);
  assert(!strcmp(hd_foco(), "diario:seed-40"));
  hd_tecla(SDLK_PAGEDOWN);
  hd_avancar(m - 1);
  assert(!strcmp(hd_foco(), "diario:seed-40"));
  hd_atualizar(1);
  assert(!strcmp(hd_foco(), "diario:seed-41"));
  hd_avancar(fim - m);
  hd_tecla(SDLK_PAGEDOWN);
  assert(!strcmp(hd_foco(), "diario:seed-41"));
  hd_preparar(FOCO);
  hd_tecla(SDLK_RIGHT);
  hd_avancar(160);
  hd_tecla(SDLK_LEFT);
  hd_avancar(30);
  hd_tecla(SDLK_LEFT);
  hd_avancar(30);
  assert(!strcmp(hd_foco(), HD_PRIMEIRO));
  hd_avancar(17);
  assert(!strcmp(hd_foco(), "diario:acao:nota"));
  hd_avancar(23);
  hd_tecla(SDLK_RETURN);
  assert(!strncmp(hd_foco(), "nota:", 5));
  hd_preparar(PAGINA);
  hd_avancar(m / 2);
  hd_tecla(SDLK_ESCAPE);   // Back antes de M desfaz a saída
  hd_avancar(fim);
  assert(diarioui_aberto() && !strcmp(hd_foco(), HD_PRIMEIRO));
  hd_tecla(SDLK_PAGEDOWN);
  hd_avancar(m + 17);
  hd_tecla(SDLK_ESCAPE);   // após M é uma nova transferência
  hd_avancar(fim);
  assert(diarioui_aberto() && !strcmp(hd_foco(), HD_PRIMEIRO));
}

static void hd_teste_interrupcoes(void) {
  // T-01. Simular a janela entre a emissão da rota e o consumo pelo
  // roteador. A versão reduzida emite no próprio OK, ainda em p = 0.
  static const char *const externas[] = { HD_PORTA, "porta:jornadas" };
  for (int i = 0; i < 2; i++) {
    hd_reiniciar();
    perfil_focar_chave(externas[i]);
    hd_tecla(SDLK_RETURN);
    if (!hd_reduzido) {
      for (int n = 0; n < 2; n++) {
        hd_agora += 62;
        hd_relogio();
        perfil_atualizar(.062f, hd_agora);
      }
    }
    assert(perfil_t01_ativo());
    hd_tecla(SDLK_RIGHT);
    assert(!strcmp(hd_foco(), externas[i]));
    hd_tecla(SDLK_ESCAPE);
    assert(!perfil_pediu_diario() && !perfil_pediu_caca());
    SDL_Event fila;
    assert(!perfil_t01_fila_tomar(1, &fila));
    hd_avancar(500);
    assert(!diarioui_aberto() && !perfil_t01_visivel() && !strcmp(hd_foco(), externas[i]));
  }

  // Mudar de porta no retorno não pode prender o foco no retrato.
  hd_reiniciar();
  perfil_focar_chave("porta:travas");
  hd_tecla(SDLK_RETURN);
  hd_avancar(500);
  assert(perfil_travas_abertas());
  hd_tecla(SDLK_ESCAPE);
  hd_avancar(17);
  hd_tecla(SDLK_RIGHT);
  assert(!perfil_t01_visivel() && !strcmp(hd_foco(), "porta:celulares"));
  hd_tecla(SDLK_RETURN);
  assert(perfil_t01_ativo());
  hd_tecla(SDLK_ESCAPE);
  assert(!perfil_celulares_abertos() && !perfil_t01_visivel());
  assert(!strcmp(hd_foco(), "porta:celulares"));
}

static void hd_teste_porta(void) {
  hd_teste_interrupcoes();
  hd_preparar(PORTA);
  if (!hd_reduzido) {
    hd_avancar(50);
    hd_tecla(SDLK_DOWN);
    hd_tecla(SDLK_RIGHT);
    hd_avancar(70);
    assert(!diarioui_aberto() && !strcmp(hd_foco(), HD_PORTA));
    hd_atualizar(1);
    assert(diarioui_aberto() && !strcmp(hd_foco(), HD_SEGUNDO));
    hd_avancar(178);
    hd_tecla(SDLK_RETURN);
    assert(!strcmp(hd_foco(), HD_SEGUNDO));
  } else assert(diarioui_aberto() && !strcmp(hd_foco(), HD_PRIMEIRO));
  hd_preparar(PORTA);
  hd_avancar(hd_reduzido ? 36 : 150);
  float p0 = perfil_teste_t01_progresso(NULL);
  hd_tecla(SDLK_ESCAPE);
  assert(!strcmp(hd_foco(), HD_PORTA));
  assert(fabsf(perfil_teste_t01_progresso(NULL) - p0) < .001f);
  hd_avancar(17);
  float p1 = perfil_teste_t01_progresso(NULL);
  assert(p1 > 0.f && p1 < p0);
  hd_tecla(SDLK_RETURN);
  hd_atualizar(0);
  assert(fabsf(perfil_teste_t01_progresso(NULL) - p1) < .001f);
  hd_avancar(500);
  assert(!strcmp(hd_foco(), HD_PRIMEIRO) && !perfil_t01_ativo());
  hd_tecla(SDLK_ESCAPE);
  hd_avancar(500);
  assert(!perfil_t01_visivel() && !strcmp(hd_foco(), HD_PORTA));
}

// O cartão em trânsito não pode entrar no retrato congelado. O mesmo
// retrato atende à abertura e a um Back antes do primeiro quadro com u > 0.
static void hd_prova_porta(const char *porta, const char *fase, int ms) {
  assert(perfil_t01_ativo() && !strcmp(hd_foco(), porta));
  char nome[96];
  snprintf(nome, sizeof nome, "prova-porta-%s-%s-%03d.png", porta + 6, fase, ms);
  hd_desenhar(nome);
  if (hd_marcos) f07v_save(hd_tela, hd_saida, hd_vidro, nome, hd_foco(), ms);
}

// Ao devolver o foco à porta, o conteúdo que estava na tela continua
// visível no primeiro quadro da volta. Não basta a superfície vazia.
static int hd_titulo_social(int porta, float p) {
  enum { W = 390, H = 76 };
  float f = hd_reduzido ? 0.f : 1.f - p;
  int x0 = 88 + (int)lroundf((96 + porta * 438 - 48) * f);
  int y0 = 48 + (int)lroundf((800 - 48) * f);
  assert(x0 >= 0 && x0 + W <= SHOT_W && y0 >= 0 && y0 + H <= SHOT_H);
  static unsigned char imagem[H][W][4];
  glBindFramebuffer(GL_FRAMEBUFFER, hd_tela.fbo);
  glReadPixels(x0, SHOT_H - y0 - H, W, H, GL_RGBA, GL_UNSIGNED_BYTE, imagem);
  assert(glGetError() == GL_NO_ERROR);
  int claros = 0;
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++)
      if (imagem[y][x][0] > 180 && imagem[y][x][1] > 180 && imagem[y][x][2] > 180) claros++;
  return claros;
}

static void hd_teste_quatro_portas(void) {
  static const char *const portas[] = { HD_PORTA, "porta:jornadas", "porta:travas", "porta:celulares" };
  for (int i = 0; i < 4; i++) {
    const char *chave = portas[i];
    hd_reiniciar();
    perfil_focar_chave(chave);
    hd_avancar(500);
    assert(!strcmp(hd_foco(), chave));
    hd_desenhar("Hub em repouso");
    unsigned antes = perfil_teste_t01_capturas();
    hd_copias = hd_passadas = 0;
    hd_tecla(SDLK_RETURN);
    hd_atualizar(0);
    hd_desenhar("Primeiro quadro da porta");
    assert(perfil_teste_t01_capturas() == antes + 1);
    if (!hd_reduzido) {
      hd_avancar(50);
      hd_prova_porta(chave, "entrada", 50);
      hd_avancar(50);
      float partida = perfil_teste_t01_progresso(NULL);
      hd_tecla(SDLK_ESCAPE);
      hd_avancar(33);
      hd_prova_porta(chave, "volta", 33);
      assert(perfil_teste_t01_progresso(NULL) < partida);
      hd_avancar(500);
      assert(!perfil_t01_visivel() && !diarioui_aberto() && !perfil_pediu_caca());
      assert(!perfil_travas_abertas() && !perfil_celulares_abertos());
      assert(!strcmp(hd_foco(), chave));
    }
    assert(perfil_teste_t01_capturas() == antes + 1);
    assert(hd_copias <= (hd_vidro && !hd_reduzido ? 1 : 0) && hd_passadas == hd_copias * 2);
    printf("P5 %s %s %s capturas=1 copias=%d passadas=%d\n", chave,
           hd_vidro ? "vidro" : "solido", hd_reduzido ? "reduzido" : "normal", hd_copias, hd_passadas);

    // Chegue à página e volte pelo proprietário do evento. Celulares,
    // aberto por último, usa o motor local de uma TV nunca pareada.
    if (!hd_reduzido) {
      hd_tecla(SDLK_RETURN);
      hd_avancar(121);
    }
    if (i == 0) assert(diarioui_aberto());
    if (i == 1) {
      assert(perfil_pediu_caca());
      conquistas_abrir_do_perfil();
      const char *foco = conquistas_foco_chave();
      assert(conquistas_aberto() && foco && *foco);
    }
    if (i == 2) assert(perfil_travas_abertas());
    if (i == 3) assert(perfil_celulares_abertos() && companionui_aberta());
    hd_avancar(500);
    assert(!perfil_t01_ativo() && perfil_t01_visivel());
    int titulo = 0;
    if (i >= 2) {
      hd_desenhar("Página social antes do Back");
      titulo = hd_titulo_social(i, 1.f);
      assert(titulo > 100);
    }
    if (i == 1) {
      SDL_Event e = { .type = SDL_KEYDOWN };
      e.key.keysym.sym = SDLK_ESCAPE;
      conquistas_evento(&e);
      e.type = SDL_KEYUP;
      conquistas_evento(&e);
      assert(!conquistas_aberto());
    } else hd_tecla(SDLK_ESCAPE);
    hd_atualizar(0);
    if (i == 3) assert(!perfil_celulares_abertos() && !companionui_aberta());
    assert(perfil_t01_ativo() && !strcmp(hd_foco(), chave));
    if (i >= 2) {
      const char *fase = hd_reduzido ? "retorno-reduzido" : "retorno-normal";
      hd_prova_porta(chave, fase, 0);
      int primeiro = hd_titulo_social(i, 1.f);
      assert(primeiro >= titulo * 9 / 10 && primeiro <= titulo * 11 / 10);
      hd_avancar(17);
      hd_prova_porta(chave, fase, 17);
      // Mesmo título no recorte da página, ainda opaco no P5 normal.
      float p = perfil_teste_t01_progresso(NULL);
      int viajando = hd_titulo_social(i, p);
      assert(viajando >= titulo * 65 / 100 && viajando <= titulo * 11 / 10);
      hd_avancar(483);

      // Interrompe também depois de M, com conteúdo dos dois lados.
      // OK durante a volta mantém posição, conteúdo e a captura do Hub.
      assert(!perfil_t01_visivel() && !strcmp(hd_foco(), chave));
      antes = perfil_teste_t01_capturas();
      hd_tecla(SDLK_RETURN);
      hd_atualizar(0);
      hd_desenhar("Entrada social");
      int meio = hd_reduzido ? 60 : 160;
      hd_avancar(meio);
      assert(i == 2 ? perfil_travas_abertas() : perfil_celulares_abertos());
      hd_desenhar("Cabeçalho social durante a entrada");
      float inicio = perfil_teste_t01_progresso(NULL);
      if (!hd_reduzido) assert(hd_titulo_social(i, inicio) >= titulo * 65 / 100);
      hd_tecla(SDLK_ESCAPE);
      assert(!perfil_travas_abertas() && !perfil_celulares_abertos() && !companionui_aberta());
      assert(perfil_teste_t01_progresso(NULL) == inicio);
      hd_prova_porta(chave, hd_reduzido ? "inversao-reduzida" : "inversao-normal", meio);
      hd_avancar(4);
      float naVolta = perfil_teste_t01_progresso(NULL);
      assert(naVolta < inicio);
      hd_tecla(SDLK_RETURN);
      assert(perfil_teste_t01_progresso(NULL) == naVolta);
      assert(i == 2 ? perfil_travas_abertas() : perfil_celulares_abertos());
      hd_desenhar("Retoma a página no quadro do OK");
      assert(perfil_teste_t01_capturas() == antes + 1);
      hd_avancar(500);
      assert(!perfil_t01_ativo() && perfil_t01_visivel());
      hd_tecla(SDLK_ESCAPE);
      hd_avancar(500);
    } else hd_avancar(500);
    assert(!perfil_t01_visivel() && !strcmp(hd_foco(), chave));
  }
}

static void hd_teste_limiar(void) {
  const int latencias[] = { 199, 200, 201, 201, 150 };
  for (int i = 0; i < 5; i++) {
    hd_preparar(CARGA);
    int antes = latencias[i] < 183 ? latencias[i] - 17 : 183;
    hd_avancar(antes);
    if (i == 3) hd_avancar(17);  // o timer ganhou um quadro antes da resposta
    hd_agora += (Uint32)(i == 3 ? 17 : latencias[i] - antes);
    hd_relogio();
    hd_resposta(1, PERFIL_ESTADO_PRONTO);
    hd_atualizar(0);
    assert((perfil_teste_t9_esqueleto() > 0.f) == (i == 3));
    assert(!strcmp(hd_foco(), HD_PORTA));
  }
  hd_preparar(CARGA);
  unsigned g = perfil_geracao_t9();
  hd_avancar(190);
  perfil_focar_chave("perfil:mes");
  hd_tecla(SDLK_LEFT);
  perfil_definir_carregando(1);
  hd_avancar(110);
  perfil_definir_dados_pedido(&hd_novembro, perfis_ativo(), perfil_servico_atual(), 2026, 11, g);
  assert(!strcmp(hd_foco(), "perfil:mes") && !perfil_teste_t9_esqueleto());
  int ano, mes;
  perfil_mes_selecionado(&ano, &mes);
  assert(ano == 2026 && mes == 10 && perfil_geracao_t9() != g);
  hd_reiniciar();
  perfil_definir_carregando(1);
  hd_avancar(1500);
  assert(!perfil_teste_t9_esqueleto() && perfil_estado() == PERFIL_ESTADO_ATUALIZANDO);
  hd_resposta(1, PERFIL_ESTADO_PRONTO);
  hd_avancar(hd_reduzido ? 120 : 160);
  assert(!perfil_teste_t9_esqueleto() && !strcmp(hd_foco(), HD_PORTA));
}

// A conta de teste sem histórico local força a primeira carga do serviço.
// A data de dezembro permite testar novembro → dezembro pelo seletor real.
static void hd_teste_meses(void) {
  static const struct { int troca, mes, resposta; } casos[] = {
    { 400, 10, 1900 }, { 300, 12, 1500 }, { 190, 12, 600 }, { 210, 12, 600 }
  };
  hd_epoch = dataUtc(2026, 12, 4, 20, 14);
  int p = perfis_ativo(), srv = perfil_servico_atual();
  int m = hd_reduzido ? 60 : 120;
  for (size_t i = 0; i < sizeof casos / sizeof *casos; i++) {
    int troca = casos[i].troca, alvo = casos[i].mes, fim = casos[i].resposta;
    hd_reiniciar();
    perfil_definir_dados(NULL);
    perfil_focar_chave("perfil:mes");
    hd_tecla(SDLK_LEFT);
    perfil_definir_carregando(1);
    unsigned geracao = perfil_geracao_t9();
    int ano, mes;
    perfil_mes_selecionado(&ano, &mes);
    assert(ano == 2026 && mes == 11 && perfil_estado() == PERFIL_ESTADO_CARREGANDO);
    hd_avancar(troca);
    float alfa = perfil_teste_t9_esqueleto();
    assert((alfa > 0.f) == (troca >= 200));
    hd_tecla(alvo == 12 ? SDLK_RIGHT : SDLK_LEFT);
    perfil_definir_carregando(1);
    perfil_mes_selecionado(&ano, &mes);
    assert(ano == 2026 && mes == alvo && perfil_geracao_t9() != geracao);
    assert(perfil_estado() == PERFIL_ESTADO_CARREGANDO && !strcmp(hd_foco(), "perfil:mes"));
    assert(fabsf(perfil_teste_t9_esqueleto() - alfa) < .001f);
    hd_avancar(183);
    assert((perfil_teste_t9_esqueleto() > 0.f) == (troca >= 200));
    hd_avancar(17);
    float pulso = f07_t9_pulso(troca >= 200 ? (float)troca : 0.f, hd_reduzido);
    assert(fabsf(perfil_teste_t9_esqueleto() - pulso) < .001f);
    int atraso = troca == 400 ? 1500 : troca == 300 ? 900 : 550;
    hd_avancar(atraso - troca - 200);
    perfil_definir_dados_pedido(&hd_novembro, p, srv, 2026, 11, geracao);
    assert(perfil_estado() == PERFIL_ESTADO_CARREGANDO && perfil_teste_t9_esqueleto() > 0.f);
    hd_avancar(fim - atraso);
    PerfilDados destino = hd_novembro;
    destino.mes = alvo;
    perfil_definir_dados_pedido(&destino, p, srv, 2026, alvo, perfil_geracao_t9());
    assert(perfil_teste_t9_esqueleto() > 0.f);
    hd_avancar(2 * m);
    assert(perfil_estado() == PERFIL_ESTADO_PRONTO && !perfil_teste_t9_esqueleto());
    assert(!strcmp(hd_foco(), "perfil:mes"));
  }

  // R9.14. Com cache somente de outubro, a falha de dezembro leva a
  // Indisponível e transfere o foco em M. Não há dados velhos desse mês.
  hd_reiniciar();
  perfil_definir_dados(NULL);
  PerfilDados outubro = hd_novembro;
  outubro.mes = 10;
  perfil_definir_dados(&outubro);
  perfil_focar_chave("perfil:mes");
  hd_tecla(SDLK_RIGHT);
  hd_tecla(SDLK_RIGHT);
  perfil_focar_chave(HD_PORTA);
  perfil_definir_carregando(1);
  hd_avancar(1500);
  assert(perfil_estado() == PERFIL_ESTADO_CARREGANDO && perfil_teste_t9_esqueleto() > 0.f);
  perfil_definir_estado_pedido(PERFIL_ESTADO_INDISPONIVEL, NULL, p, srv, 2026, 12, perfil_geracao_t9());
  hd_avancar(m - 17);
  assert(perfil_estado() == PERFIL_ESTADO_INDISPONIVEL && !strcmp(hd_foco(), HD_PORTA));
  hd_avancar(17);
  assert(!strcmp(hd_foco(), "perfil:tentar"));
  hd_avancar(m);
  assert(!strcmp(hd_foco(), "perfil:tentar") && !perfil_teste_t9_esqueleto());
  hd_tecla(SDLK_DOWN);
  assert(!strcmp(hd_foco(), "perfil:tentar"));  // H-11 não tem porta abaixo
  (void)perfil_pediu_atualizar();
  hd_tecla(SDLK_RETURN);
  assert(perfil_pediu_atualizar() && !perfil_pediu_atualizar());
  perfil_definir_carregando(1);
  assert(!strcmp(hd_foco(), HD_PORTA));
  hd_epoch = RELOGIO_FIXO;
}

// Um relógio de 60 Hz por clipe. Eventos entre quadros são entregues no
// instante exato e ficam carimbados no quadro imediatamente seguinte.
enum { HD_PRONTO = -1, HD_RECARGA = -2, HD_SEM_CACHE = -3, HD_INDISPONIVEL = -4, HD_OFF = -5 };
typedef struct { int ms; SDL_Keycode tecla; const char *nome; } HDEvento;

static void hd_evento_video(SDL_Keycode tecla) {
  switch (tecla) {
    case HD_PRONTO: hd_resposta(1, PERFIL_ESTADO_PRONTO); break;
    case HD_RECARGA: perfil_definir_carregando(1); break;
    case HD_SEM_CACHE: hd_pedido(); break;
    case HD_INDISPONIVEL: hd_resposta(0, PERFIL_ESTADO_INDISPONIVEL); break;
    case HD_OFF: hd_resposta(0, PERFIL_ESTADO_DESCONECTADO); break;
    default: hd_tecla(tecla); break;
  }
  hd_atualizar(0);
}

static void hd_clipe(const char *cena, const HDEvento *ev, int fim, const char *chaveFinal) {
  int t = 0;
  char slug[64];
  snprintf(slug, sizeof slug, "%s-%s-%s", cena, hd_vidro ? "vidro" : "solido",
           hd_reduzido ? "reduzido" : "normal");
  hd_desenhar(slug);
  for (int quadro = 0; ; quadro++) {
    int ms = (quadro * 1000 + 30) / 60;
    char entrada[96] = "";
    while (ev->nome && ev->ms <= ms) {
      if (t < ev->ms) hd_avancar(ev->ms - t);
      hd_evento_video(ev->tecla);
      snprintf(entrada, sizeof entrada, "%d ms %s", ev->ms, ev->nome);
      t = ev->ms;
      ev++;
    }
    if (t < ms) hd_avancar(ms - t);
    t = ms;
    hd_desenhar(slug);
    f07v_video(hd_tela, hd_saida, slug, ms, entrada, hd_foco());
    if (ms >= fim) break;
  }
  f07v_video_end();
  assert(!ev->nome && !strcmp(hd_foco(), chaveFinal));
}

static void hd_clipes(void) {
  int volta = 1200 + (hd_reduzido ? 36 : 150);
  HDEvento porta[] = {
    {0, SDLK_RETURN, "OK"}, {50, SDLK_RETURN, "OK antes de 300 ms"},
    {650, SDLK_ESCAPE, "Back"}, {1200, SDLK_RETURN, "OK"},
    {volta, SDLK_ESCAPE, "Back a 30%"}, {volta + 17, SDLK_RETURN, "OK durante a volta"},
    {0, 0, NULL}
  };
  hd_reiniciar();
  hd_clipe("t01", porta, 1983, HD_PRIMEIRO);
  HDEvento carga[] = {
    {0, HD_SEM_CACHE, "Pedido sem cache"}, {1500, HD_PRONTO, "Resposta"},
    {1800, HD_RECARGA, "Atualizar"}, {2100, HD_PRONTO, "Resposta"},
    {2300, HD_INDISPONIVEL, "Falha com cache"}, {2500, HD_OFF, "Desconectar"},
    {2800, HD_SEM_CACHE, "Pedido sem cache"}, {4300, HD_INDISPONIVEL, "Falha sem cache"},
    {0, 0, NULL}
  };
  hd_reiniciar();
  hd_clipe("t9", carga, 4600, "perfil:tentar");
  HDEvento mural[] = {
    {0, SDLK_RIGHT, "Direita"}, {200, SDLK_LEFT, "Esquerda"},
    {400, SDLK_PAGEDOWN, "PgDn"}, {800, SDLK_PAGEUP, "PgUp"},
    {1200, SDLK_RIGHT, "Direita"}, {1325, SDLK_RIGHT, "Direita"},
    {1450, SDLK_RIGHT, "Direita"}, {1575, SDLK_RIGHT, "Direita"},
    {0, 0, NULL}
  };
  hd_preparar(FOCO);
  hd_clipe("t10", mural, 1800, "diario:andor:1:9");
}

// T-02/T4. A Ilha conta a partir do primeiro desenho da abertura.
// Todos os eventos, inclusive os que caem entre dois quadros de vídeo,
// usam o relógio da cena. O foco só é lido depois de ilha_desenhar.
typedef struct {
  int ms, quadro, abertura;
  char slug[64], entrada[128];
} HDT4;

static void hd_simular_cofre(int ligado) {
  diarioui_teste_sync_sim_ex(1, 1, ligado, "Connected", 1, 0, 0, NULL, 0, 0, 0, 0, 0, 0);
}

static int hd_t4_marco(void) { return hd_reduzido ? 120 : 320; }

static void hd_t4_quadro(int delta, int coberta) {
  hd_avancar(delta);
  hd_desenhar_coberto("D-12", coberta);
  assert(diarioui_aberto() && !strcmp(hd_foco(), HD_PRIMEIRO));
}

static const char *hd_t4_foco(void) {
  if (!ilha_modal_aberto()) return hd_foco();
  return ilha_modal_teste_foco() == 0 ? "ilha:guardar" : "sem alvo";
}

static void hd_t4_marcar(HDT4 *c, const char *s) {
  size_t n = strlen(c->entrada);
  int k = snprintf(c->entrada + n, sizeof c->entrada - n, "%s%d ms %s", n ? " + " : "", c->ms, s);
  assert(k > 0 && (size_t)k < sizeof c->entrada - n);
}

// Emite somente os quadros anteriores ao próximo evento. Uma tecla
// exatamente no limite de um quadro já aparece nele.
static void hd_t4_ate(HDT4 *c, int ate) {
  assert(c->ms <= ate);
  while (c->ms < ate) {
    int amostra = (c->quadro * 1000 + 30) / 60;
    int t = amostra < ate ? amostra : ate;
    assert(t >= c->ms);
    if (t > c->ms) hd_t4_quadro(t - c->ms, 0);
    c->ms = t;
    int guardar = ilha_modal_aberto() && t - c->abertura >= hd_t4_marco();
    assert(ilha_modal_teste_foco() == (guardar ? 0 : -1));
    if (t == ate) break;
    if (hd_video) f07v_video(hd_tela, hd_saida, c->slug, t, c->entrada, hd_t4_foco());
    c->entrada[0] = 0;
    c->quadro++;
  }
}

static void hd_t4_avisar(void) {
  assert(!ilha_modal_visivel() && !ilha_tem("diario-cofre"));
  // Outra primeira visita da conta sintética, sem enviar a preferência.
  diario_nuvem_definir_local(0, DIARIO_NUVEM_NAO_PERGUNTADO);
  assert(!diarionuvem_ligado() && !diario_nuvem_consent_pendente(0));
  diarionuvem_mostrar_pergunta();
}

static void hd_t4_abrir(HDT4 *c) {
  assert(ilha_mostrou("diario-cofre") && !ilha_modal_aberto());
  assert(!strcmp(ilha_aviso_vez(), "diario-cofre") && ilha_aviso_abrir());
  c->abertura = c->ms;
  hd_t4_marcar(c, "Abrir pela pílula");
  hd_t4_quadro(0, 0);
  assert(ilha_modal_aberto() && ilha_modal_teste_foco() == -1);
}

static void hd_t4_tecla(HDT4 *c, Uint32 tipo, SDL_Keycode tecla, const char *nome) {
  SDL_Event e = { .type = tipo };
  e.key.keysym.sym = tecla;
  e.key.keysym.scancode = tecla == SDLK_RETURN ? SDL_SCANCODE_RETURN : SDL_SCANCODE_ESCAPE;
  assert(ilha_evento(&e));
  hd_t4_marcar(c, nome);
  hd_t4_quadro(0, 0);
}

static void hd_t4_resposta(int esperada) {
  char chave[64] = "";
  assert(ilha_aviso_pediu(chave, sizeof chave) == esperada);
  assert(!strcmp(chave, "diario-cofre") && !ilha_aviso_pediu(NULL, 0));
  assert(!ilha_modal_aberto() && ilha_modal_visivel() && ilha_modal_teste_foco() == -1);
  if (esperada == 2) {
    diarionuvem_acao(2);
    assert(diario_nuvem_estado(0) == DIARIO_NUVEM_NAO);
  }
  // Guardar é provado na fronteira da UI. O teste não despacha o envio.
  assert(!diarionuvem_ligado() && !diario_nuvem_consent_pendente(0) && diario_n(0) == 42);
}

static GfxRect hd_t4_retangulo(void) {
  GfxRect r;
  assert(ilha_rect(&r.x, &r.y, &r.w, &r.h));
  return r;
}

// Fio do Pencil E2GrNp / tzd90, em (1072,313) com 720×2 px.
// Leia a margem também para distinguir erro de posição de erro de prazo.
static void hd_t4_fio(int ms) {
  enum { X = 1072, Y = 313, W = 720, H = 2, M = 3 };
  unsigned char imagem[H + 2 * M][W + 2 * M][4];
  glBindFramebuffer(GL_FRAMEBUFFER, hd_tela.fbo);
  glReadPixels(X - M, SHOT_H - Y - H - M, W + 2 * M, H + 2 * M,
               GL_RGBA, GL_UNSIGNED_BYTE, imagem);
  assert(glGetError() == GL_NO_ERROR);
  int linhas = 0, esperado = (int)lroundf(W * (1.f - ms / 15000.f));
  for (int y = 0; y < H + 2 * M; y++) {
    int inicio = -1, claros = 0;
    for (int x = 0; x < W + 2 * M; x++) {
      const unsigned char *px = imagem[y][x];
      if (px[0] < 100 || px[1] < 100 || px[2] < 100) continue;
      if (inicio < 0) inicio = x;
      claros++;
    }
    if (!claros) continue;
    printf("T4 fio %d ms x=%d y=%d largura=%d esperada=%d\n",
           ms, X + inicio - M, Y + H - 1 + M - y, claros, esperado);
    assert(abs(inicio - M) <= 2 && abs(claros - esperado) <= 2);
    linhas++;
  }
  assert(linhas == H);
}

// Na linha central, confira as quatro bordas das ações em vez de medir
// o texto. O fundo do Vidro varia com a arte sob a Ilha.
static void hd_t4_botoes(void) {
  enum { X = 1064, Y = 269, W = 284 };
  static const int borda[] = {1072, 1184, 1196, 1340};
  unsigned char faixa[W][4];
  glBindFramebuffer(GL_FRAMEBUFFER, hd_tela.fbo);
  glReadPixels(X, SHOT_H - Y - 1, W, 1, GL_RGBA, GL_UNSIGNED_BYTE, faixa);
  assert(glGetError() == GL_NO_ERROR);
  int x = 0, limiar = faixa[0][0] + 7;
  for (int b = 0; b < 4; ++b) {
    while (x < W && (faixa[x][0] > limiar) == (b & 1)) ++x;
    assert(x < W && abs(X + x - borda[b]) <= 2);
  }
}

static void hd_t4_foto(int ms) {
  if (hd_marcos) {
    char nome[96];
    snprintf(nome, sizeof nome, "prova-t4-%s-%04d.png", hd_reduzido ? "reduzido" : "normal", ms);
    f07v_save(hd_tela, hd_saida, hd_vidro, nome, hd_t4_foco(), ms);
  }
  GfxRect r = hd_t4_retangulo();
  printf("T4 modal %d ms em %.1f,%.1f %.1fx%.1f\n", ms, r.x, r.y, r.w, r.h);
  assert(fabsf(r.w - 840.f) <= 2 && fabsf(r.x + r.w - 1872.f) <= 2 && fabsf(r.y - 31.f) <= 2);
  assert(ilha_modal_aberto() && ilha_modal_teste_foco() == 0);
  hd_t4_botoes();
  hd_t4_fio(ms);
}

static void hd_t4_prazo(void) {
  HDT4 c = {0};
  hd_t4_avisar();
  for (int i = 0; i < 16; i++) hd_t4_quadro(50, 0);
  hd_t4_abrir(&c);
  // A pergunta do Pencil tem 470 dos 720 px restantes.
  for (int i = 0; i < hd_t4_marco(); i += 40) hd_t4_quadro(40, 0);
  hd_t4_quadro(5208 - hd_t4_marco(), 0);
  hd_t4_foto(5208);
  hd_t4_quadro(0, 1);
  hd_t4_quadro(2000, 1);
  hd_t4_quadro(0, 0);
  hd_t4_fio(5208);
  hd_t4_quadro(14999 - 5208, 0);
  assert(ilha_modal_aberto() && ilha_modal_teste_foco() == 0);
  hd_t4_quadro(1, 0);
  assert(!ilha_modal_aberto() && !ilha_aviso_pediu(NULL, 0));
  assert(diario_nuvem_estado(0) == DIARIO_NUVEM_NAO_PERGUNTADO);
  for (int i = 0; i < (hd_reduzido ? 120 : 180); i += 60) hd_t4_quadro(60, 0);
  assert(!ilha_modal_visivel() && !diarionuvem_ligado());
}

static void hd_t4(void) {
  HDT4 c = {0};
  int m = hd_t4_marco(), fechar = hd_reduzido ? 120 : 180;
  snprintf(c.slug, sizeof c.slug, "t4-d12-%s-%s", hd_vidro ? "vidro" : "solido",
           hd_reduzido ? "reduzido" : "normal");
  ilha_abrir_sessao();
  hd_reiniciar();
  hd_abrir();
  hd_simular_cofre(0);
  hd_t4_avisar();
  for (int i = 0; i < 16; i++) hd_t4_quadro(50, 0);
  hd_t4_abrir(&c);

  // Um gesto completo antes do marco também deve ser inócuo.
  hd_t4_ate(&c, 17);
  hd_t4_tecla(&c, SDL_KEYDOWN, SDLK_RETURN, "OK sem foco");
  hd_t4_ate(&c, 33);
  hd_t4_tecla(&c, SDL_KEYUP, SDLK_RETURN, "Soltar sem foco");
  assert(ilha_modal_aberto() && !ilha_aviso_pediu(NULL, 0));
  hd_t4_ate(&c, m - 1);
  hd_t4_tecla(&c, SDL_KEYDOWN, SDLK_RETURN, "OK precoce");
  assert(ilha_modal_teste_foco() == -1 && !ilha_aviso_pediu(NULL, 0));
  hd_t4_ate(&c, m);
  hd_t4_foto(m);
  hd_t4_ate(&c, m + 17);
  hd_t4_tecla(&c, SDL_KEYUP, SDLK_RETURN, "Soltar OK precoce");
  assert(ilha_modal_teste_foco() == 0 && !ilha_aviso_pediu(NULL, 0));
  hd_t4_ate(&c, 600);
  hd_t4_tecla(&c, SDL_KEYDOWN, SDLK_ESCAPE, "Back / Agora não");
  hd_t4_resposta(2);
  hd_t4_ate(&c, 600 + fechar - 1);
  assert(ilha_modal_visivel());
  hd_t4_ate(&c, 600 + fechar);
  assert(!ilha_modal_visivel());

  hd_t4_ate(&c, 900);
  hd_t4_avisar();
  hd_t4_marcar(&c, "Nova pergunta");
  hd_t4_ate(&c, 1700);
  hd_t4_abrir(&c);
  hd_t4_ate(&c, 1700 + m / 2);
  GfxRect antes = hd_t4_retangulo();
  hd_t4_tecla(&c, SDL_KEYDOWN, SDLK_ESCAPE, "Back a meio");
  hd_t4_resposta(2);
  GfxRect depois = hd_t4_retangulo();
  assert(fabsf(antes.x - depois.x) <= 2 && fabsf(antes.y - depois.y) <= 2 &&
         fabsf(antes.w - depois.w) <= 2 && fabsf(antes.h - depois.h) <= 2);
  // T1 reaproveita a fase que produz o valor visual atual.
  F07Folha reversao = { .v = hd_reduzido ? .5f : f07_curva_expo(.5f) };
  f07_folha_ir(&reversao, 0, hd_reduzido);
  int fimVolta = c.ms + (int)ceilf((1.f - reversao.q) * fechar);
  hd_t4_ate(&c, fimVolta - 1);
  assert(ilha_modal_visivel());
  hd_t4_ate(&c, fimVolta);
  assert(!ilha_modal_visivel());

  hd_t4_ate(&c, 2200);
  hd_t4_avisar();
  hd_t4_marcar(&c, "Nova pergunta");
  hd_t4_ate(&c, 3000);
  hd_t4_abrir(&c);
  hd_t4_ate(&c, 3550);
  hd_t4_tecla(&c, SDL_KEYDOWN, SDLK_RETURN, "OK válido");
  assert(ilha_modal_teste_foco() == 0 && !ilha_aviso_pediu(NULL, 0));
  hd_t4_ate(&c, 3600);
  hd_t4_tecla(&c, SDL_KEYUP, SDLK_RETURN, "Soltar OK / Guardar");
  hd_t4_resposta(1);
  hd_t4_ate(&c, 3901);
  assert(!ilha_modal_visivel());
  if (hd_video) f07v_video_end();

  hd_t4_prazo();
  printf("T4 %s marco=%d fecho=%d prazo=15000 pausa=2000 Back=2 Guardar=1\n", c.slug, m, fechar);
  ilha_abrir_sessao();
  hd_simular_cofre(1);
}

// A mesma primeira pergunta chega por TELA_PERFIL antes de entrar no
// Diário. Inspecione o Hub por si só: a camada da Ilha descartaria a
// lista de alvos da página e poderia esconder uma segunda placa de foco.
static int hd_t4_hub_placa(int porta, int coberto) {
  f07v_begin(hd_tela, hd_agora);
  perfil_desenhar(hd_agora);
  ponteiro_desenhar();
  const int x = 196 + porta * 438, y = 885;  // trecho livre de texto, ícone e capas
  if (coberto) assert(ponteiro_teste_lista(NULL) == 0);
  else assert(ponteiro_teste_hit(x, y) >= 0);
  unsigned char rgb[4];
  glBindFramebuffer(GL_FRAMEBUFFER, hd_tela.fbo);
  glReadPixels(x, SHOT_H - y - 1, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgb);
  assert(glGetError() == GL_NO_ERROR);
  return rgb[0] + rgb[1] + rgb[2];
}

static int hd_t4_hub_quadro(int porta, int delta, const char *fase, int ms, int coberto, int guarda) {
  const char *origem = porta ? "porta:jornadas" : HD_PORTA;
  hd_avancar(delta);
  hd_desenhar("D-12 sobre o Perfil");
  assert(!diarioui_aberto() && !perfil_t01_visivel() && !strcmp(hd_foco(), origem));
  assert(ilha_modal_visivel() == coberto);
  assert(ilha_modal_teste_foco() == (guarda ? 0 : -1));
  if (!porta && fase && hd_marcos) {
    char nome[96];
    snprintf(nome, sizeof nome, "prova-t4-hub-%s-%s-%03d.png",
             hd_reduzido ? "reduzido" : "normal", fase, ms);
    f07v_save(hd_tela, hd_saida, hd_vidro, nome,
              guarda ? "ilha:guardar" : coberto ? "sem alvo" : origem, ms);
  }
  return hd_t4_hub_placa(porta, coberto);
}

static void hd_t4_hub(int porta) {
  int m = hd_t4_marco(), fecho = hd_reduzido ? 120 : 180;
  ilha_abrir_sessao();
  hd_reiniciar();
  diario_nuvem_definir_local(0, DIARIO_NUVEM_NAO_PERGUNTADO);
  assert(sessao_logada() && diario_n(0) == 42 && !diarionuvem_ligado());
  diarionuvem_perguntar_se_preciso();
  // Sem servidor configurado, a build de captura não agenda o aviso.
  // Use a mesma pergunta de produção, sem criar uma sessão de rede.
  if (!diarionuvem_disponivel()) diarionuvem_mostrar_pergunta();
  assert(ilha_tem("diario-cofre"));
  if (porta) hd_tecla(SDLK_RIGHT);
  for (int i = 0; i < 16; i++) {
    hd_avancar(50);
    hd_desenhar("Pílula sobre o Hub");
  }
  assert(ilha_mostrou("diario-cofre") && !strcmp(ilha_aviso_vez(), "diario-cofre"));
  ponteiro_teste_toque(1);
  int ativa = hd_t4_hub_quadro(porta, 0, NULL, 0, 0, 0);
  assert(ilha_aviso_abrir());
  int apagada = hd_t4_hub_quadro(porta, 0, NULL, 0, 1, 0);
  assert(ativa > apagada + 24);
  assert(hd_t4_hub_quadro(porta, m - 1, NULL, m - 1, 1, 0) == apagada);
  assert(hd_t4_hub_quadro(porta, 1, "guardar", m, 1, 1) == apagada);
  SDL_Event back = { .type = SDL_KEYDOWN };
  back.key.keysym.sym = SDLK_ESCAPE;
  back.key.keysym.scancode = SDL_SCANCODE_ESCAPE;
  assert(ilha_evento(&back));
  assert(hd_t4_hub_quadro(porta, 0, NULL, 0, 1, 0) == apagada);
  hd_t4_resposta(2);
  // O roteador já pode enviar teclas ao Perfil com a Ilha em recolhimento.
  hd_tecla(SDLK_RIGHT);
  hd_tecla(SDLK_RETURN);
  assert(hd_t4_hub_quadro(porta, fecho - 1, "saida", fecho - 1, 1, 0) == apagada);
  assert(hd_t4_hub_quadro(porta, 1, "volta", fecho, 0, 0) == ativa);
  hd_tecla(SDLK_RIGHT);
  assert(!strcmp(hd_foco(), porta ? "porta:travas" : "porta:jornadas"));
  ponteiro_teste_toque(0);
  diario_nuvem_definir_local(0, DIARIO_NUVEM_NAO_PERGUNTADO);
  ilha_abrir_sessao();
}

int main(int argc, char **argv) {
  assert(argc == 2 && argv[1][0] == '/');
  hd_saida = argv[1];
  hd_tela = f07v_start("Fluxo 07 - Hub e Diario");
  hd_marcos = getenv("NV_F07_MARCOS") && *getenv("NV_F07_MARCOS");
  hd_video = getenv("NV_F07_VIDEO") && *getenv("NV_F07_VIDEO");
  hd_fixture();
  hd_simular_cofre(1);
  for (hd_vidro = 1; hd_vidro >= 0; hd_vidro--) {
    for (hd_reduzido = 0; hd_reduzido <= 1; hd_reduzido++) {
      f07v_mode(hd_vidro, "en", hd_reduzido);
      hd_teste_limiar();
      hd_teste_porta();
      hd_teste_r10();
      for (size_t i = 0; i < sizeof hd_poses / sizeof *hd_poses; i++) {
        const HDPose *p = &hd_poses[i];
        if (p->vidro != hd_vidro || p->red != hd_reduzido) continue;
        char file[96];
        snprintf(file, sizeof file, "motion-%s.png", p->id);
        hd_foto(p->caso, p->ms, file);
      }
      if (hd_marcos) {
        for (int i = 0; i <= 1; i++) {
          for (int k = -1; k <= 1; k++) {
            char file[96];
            int ms = (hd_reduzido ? 60 : 120) + k * 17;
            snprintf(file, sizeof file, "prova-r%d-%s-%03d.png", 9 + i,
                     hd_reduzido ? "reduzido" : "normal", ms);
            hd_foto(i ? PAGINA : FALHA, ms, file);
          }
        }
      }
      if (hd_video) hd_clipes();
      hd_t4();
    }
  }
  for (hd_vidro = 1; hd_vidro >= 0; hd_vidro--) {
    for (hd_reduzido = 0; hd_reduzido <= 1; hd_reduzido++) {
      f07v_mode(hd_vidro, "en", hd_reduzido);
      hd_teste_quatro_portas();
      hd_t4_hub(0);
      if (hd_vidro && !hd_reduzido) hd_t4_hub(1);
    }
  }
  diarioui_fechar();
  perfil_encerrar();
  diario_esquecer();
  diario_dono("hd-servico-sem-cache");
  diario_iniciar();
  assert(diario_n(0) == 0);
  for (hd_vidro = 1; hd_vidro >= 0; hd_vidro--) {
    for (hd_reduzido = 0; hd_reduzido <= 1; hd_reduzido++) {
      f07v_mode(hd_vidro, "en", hd_reduzido);
      hd_teste_meses();
    }
  }
  perfil_encerrar();
  f07v_end(hd_tela);
  return 0;
}
#endif
