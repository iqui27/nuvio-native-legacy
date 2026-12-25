// Fluxo 07 · Lote 4 · G-17 (i3TEGs) e G-18 (Q48C6), en, 1920x1080.
#include "fluxo00_shot_common.h"
#include "ajustes.h"
#include "caca.h"
#include "catalogo.h"
#include "companion.h"
#include "conquistasdados.h"
#include "dados.h"
#include "diario.h"
#include "diarioperfil.h"
#include "ilha.h"
#include "logoapp.h"
#include "menu.h"
#include "perfil.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "recomenda.h"
#include "sessao.h"
#include "socialvis.h"
#include "trava.h"
#include <time.h>

// 28 de novembro de 2026, 20:14 UTC.
#define RELOGIO_FIXO ((time_t)1795896840)
time_t time(time_t *t) {
  if (t) *t = RELOGIO_FIXO;
  return RELOGIO_FIXO;
}

extern void perfis_teste_definir(const char *const *, const int *, int, int);
extern const char *menu_teste_foco_chave(void);

static Fluxo00Shot shot;
static Uint32 agora = 1000u;
static const char *saida;
static int vidro;
static CatItem itens[4];

static const char *focoMenu(void) {
  const char *chave = menu_teste_foco_chave();
  if (!strcmp(chave, "menu:switch-profile")) return "menu:trocar-perfil";
  if (!strcmp(chave, "menu:profile")) return "menu:perfil";
  if (!strcmp(chave, "menu:settings")) return "menu:ajustes";
  if (!strcmp(chave, "menu:account")) return "menu:conta";
  if (!strcmp(chave, "menu:row")) return "menu:linha";
  return chave;
}

static void perfisConta(void) {
  const char *nomes[] = { "Ana", "Bruno", "Clara", "Kids" };
  const char *cores[] = { "#7C5CFF", "#EF5350", "#00BFA5", "#FFA726" };
  const int pins[] = { 0, 1, 0, 0 };
  assert(dados_gravar("sessao.txt",
    "eyJhbGciOiJub25lIn0.eyJzdWIiOiJudXZpby1jb250YS0xIiwiZXhwIjoyNTAwMDAwMDAwfQ.sig\n"
    "ref-token-1\n0\n"));
  sessao_iniciar();
  assert(sessao_logada());
  perfis_teste_definir(nomes, pins, 4, 4);
  for (int i = 0; i < 4; i++) {
    ContaPerfil *p = (ContaPerfil *)perfis_item(i);
    snprintf(p->corHex, sizeof p->corHex, "%s", cores[i]);
  }
  assert(perfil_infantil_definir(4, 1));
  diario_dono(sessao_usuario());
  diario_iniciar();
}

static void registrar(const char *id, int dia, int hora, int episodio) {
  DiarioEntrada d = {0};
  snprintf(d.id, sizeof d.id, "%s", id);
  d.tipo = episodio ? DIARIO_SERIE : DIARIO_FILME;
  d.temporada = episodio ? (episodio - 1) / 8 + 1 : 0;
  d.episodio = episodio ? (episodio - 1) % 8 + 1 : 0;
  d.quando = RELOGIO_FIXO - (28 - dia) * 86400 - (20 - hora) * 3600;
  d.hora = -1;
  d.nota10 = 9;
  d.durSeg = episodio ? 2700 : 7200;
  d.origem = DIARIO_ORIG_PLAYER;
  assert(diario_adicionar(0, &d) == 1);
}

static void diarioAna(void) {
  const char *dir = getenv("NV_F07_ARTE");
  assert(dir && dir[0]);
  static const struct { const char *id, *tipo, *titulo, *arte; int ano; } obras[] = {
    { "tt11280740", "series", "Severance", "severance", 2022 },
    { "tt15239678", "movie", "Dune: Part Two", "dune-part-two", 2024 },
    { "tt14452776", "series", "The Bear", "the-bear", 2022 },
    { "tt13238346", "movie", "Past Lives", "past-lives", 2023 }
  };
  for (int i = 0; i < 4; i++) {
    CatItem *c = &itens[i];
    snprintf(c->imdb, sizeof c->imdb, "%s", obras[i].id);
    snprintf(c->tipo, sizeof c->tipo, "%s", obras[i].tipo);
    snprintf(c->titulo, sizeof c->titulo, "%s", obras[i].titulo);
    snprintf(c->meta, sizeof c->meta, "%d", obras[i].ano);
    // O pacote f01 deste lote só traz cartazes. A vitrine recorta a mesma arte.
    int n = snprintf(c->poster, sizeof c->poster, "%s/%s-poster.jpg", dir, obras[i].arte);
    assert(n > 0 && n < (int)sizeof c->poster && n < (int)sizeof c->backdrop);
    memcpy(c->backdrop, c->poster, n + 1);
    FILE *f = fopen(c->poster, "rb");
    assert(f && fclose(f) == 0);
    diario_nome_definir(c->imdb, c->titulo, obras[i].ano, c->poster);
  }
  cat_definir_tudo(itens, 4, NULL, 0);

  // 41 registros em 12 dias. Os três títulos mais recentes alimentam as prévias.
  static const char *const filmes[] = {
    "tt0482571", "tt30144839", "tt0186151", "tt23724682", "tt33612209",
    "tt14173636", "tt1392214", "tt11097384", "tt29713093", "tt3659388",
    "tt12042730", "tt5050634", "tt31050594", "tt33046197", "tt15727212"
  };
  for (int i = 0; i < 15; i++) {
    registrar(filmes[i], i / 2 + 1, 9 + (i % 2) * 2, 0);
    registrar(obras[0].id, i / 2 + 1, 17 + i % 2, i + 1);
  }
  for (int i = 1; i <= 6; i++) registrar(obras[2].id, i, 14, i);
  registrar(obras[1].id, 8, 14, 0);
  registrar(obras[3].id, 25, 19, 0);
  registrar(obras[2].id, 26, 19, 7);
  registrar(obras[1].id, 27, 19, 0);
  registrar(obras[0].id, 28, 18, 16);
  assert(diario_n(0) == 41 && diario_n(4) == 3);
}

static void socialAna(void) {
  const char *nomes[] = { "Bruno", "Clara", "Daniel", "Eva" };
  SvEvento eventos[4] = {0};
  for (int i = 0; i < 4; i++) {
    SvEvento *e = &eventos[i];
    snprintf(e->pessoaId, sizeof e->pessoaId, "nuvio:%s", nomes[i]);
    snprintf(e->pessoaNome, sizeof e->pessoaNome, "%s", nomes[i]);
    e->fonte = SV_FONTE_NUVIO;
    e->acao = SV_FIM;
    snprintf(e->imdb, sizeof e->imdb, "tt13238346");
    snprintf(e->tipo, sizeof e->tipo, "movie");
    snprintf(e->titulo, sizeof e->titulo, "Past Lives");
    e->quando = RELOGIO_FIXO - (i + 1) * 3600;
  }
  socialvis_definir_feed(eventos, 4);
  assert(socialvis_n_amigos() == 4);
  char recs[2048];
  int n = snprintf(recs, sizeof recs, "# nuvio recomendacoes v2\n"
    "7\t1795895940\t0\t2\tmovie\t2023\tnuvio:Bruno\tBruno\ttt13238346\t%s\t\t93\t\tPast Lives\n"
    "6\t1795887840\t0\t2\tmovie\t2024\tnuvio:Clara\tClara\ttt15239678\t%s\t\t95\t\tDune: Part Two\n",
    itens[3].poster, itens[1].poster);
  assert(n > 0 && n < (int)sizeof recs && dados_gravar("recomendacoes.txt", recs));
  recomenda_iniciar();
  assert(recomenda_n_novas() == 2);
  const TravaPerfil perfis[] = {
    { 1, 1, 0, 0, "Ana", "", "#7C5CFF" }, { 2, 0, 1, 0, "Bruno", "", "#EF5350" },
    { 3, 0, 0, 0, "Clara", "", "#00BFA5" }
  };
  const int ab[] = {1, 2}, ac[] = {1, 3};
  trava_definir_conta(sessao_usuario());
  trava_definir_perfis(perfis, 3, 1);
  assert(trava_criar(itens[0].imdb, itens[0].titulo, itens[0].poster, TRAVA_SEPARADOS, 0, ab, 2) >= 0);
  assert(trava_criar(itens[2].imdb, itens[2].titulo, itens[2].poster, TRAVA_JUNTOS, 0, ac, 2) >= 0);
  assert(trava_n() == 2);
  CompDispositivo disps[] = {
    { .celId = "cel-1", .nome = "iPhone", .perfilDono = 1, .online = 1, .visivel = 1, .vistoEm = RELOGIO_FIXO },
    { .celId = "cel-2", .nome = "Pixel", .perfilDono = 1, .visivel = 1, .vistoEm = RELOGIO_FIXO - 7200 }
  };
  CompMotor *motor = companion_teste_motor();
  comp_motor_aplicar_lista_rest(motor, disps, 2);
  motor->conectados = 1;
  assert(companion_dispositivos(disps, 2) == 2 && companion_conectado_n() == 1);
}

static void jornadaAna(void) {
  assert(dados_gravar("caca-l-trilha_f07.txt",
    "v1 1795896840\n"
    "693134\ttt15239678\t20240228\t0\t-\tDune: Part Two\n"
    "329865\ttt2543164\t20161111\t0\t-\tArrival\n"
    "335984\ttt1856101\t20171006\t0\t-\tBlade Runner 2049\n"));
  caca_iniciar();
  assert(caca_criar(CACA_TRILHA, 0, "f07", "Sci-Fi", "") == 0);
  CacaInfo info;
  for (int i = 0; i < 200; i++) {
    caca_passo(agora + i, 0);
    if (caca_info(0, &info) && info.estado == CACA_PRONTA) break;
    SDL_Delay(5);
  }
  assert(caca_n() == 1 && caca_info(0, &info) && info.vistos == 1 && info.total == 3);
  CqEstado cq;
  cqd_atualizar_local();
  cqd_carregar(&cq);
  int ganhos = 0;
  for (int i = 0; i < cq.n; i++) if (cq.e[i].nivel >= 1) ganhos++;
  for (int i = ganhos; i < 7; i++) {
    char chave[32];
    snprintf(chave, sizeof chave, "dir:%d", 1000 + i);
    assert(cqregra_registrar(&cq, chave, CQ_FAM_DIRETOR, "Director", 1, 1, 5, RELOGIO_FIXO) == 1);
  }
  cqregra_marcar_avisados(&cq);
  assert(cqd_gravar(&cq));
}

static void quadro(void) {
  agora += 32;
  perfil_teste_definir_agora_ms(agora, RELOGIO_FIXO);
  fluxo00_shot_quadro(shot, agora);
  perfil_atualizar(0.032f, agora);
  menu_atualizar(0.032f, agora);
  perfil_desenhar(agora);
  if (menu_aberto() || menu_sobre()) menu_desenhar(agora);
  ilha_relogio_visivel(1);
  ilha_posicionar(2);
  ilha_coberta(0);
  ilha_desenhar(agora);
}

static void teclaMenu(Uint32 tipo, SDL_Keycode k, int repete) {
  SDL_Event e = { .type = tipo };
  e.key.keysym.sym = k;
  e.key.repeat = (Uint8)repete;
  menu_evento(&e);
}

static void capturar(const char *nome, const char *esperado, int ativo) {
  char caminho[1024];
  for (int i = 0; i < 30; i++) quadro();
  assert(perfil_aberto() && sessao_logada() && perfis_ativo() == ativo);
  assert(perfil_infantil_ativo() == (ativo == 4));
  assert(menu_aberto() == (ativo == 1));
  assert(!strcmp(perfil_foco_chave(), ativo == 4 ? "infantil:proximo" : "porta:diario"));
  const char *chave = menu_aberto() ? focoMenu() : perfil_foco_chave();
  assert(!strcmp(chave, esperado));
  assert(ajustes_idioma_ingles() && ajustes_vidro() == vidro);
  char *aj = dados_ler("ajustes.txt");
  assert(aj && strstr(aj, "tamanhoUiLocal 0\n") && ajustes_tamanho_ui() == 1.0f);
  assert(strstr(aj, "escalaTextoLocal 2\n") && ajustes_escala_texto() == 1.0f);
  assert(strstr(aj, vidro ? "vidroLocal 0\n" : "vidroLocal 1\n"));
  assert(snprintf(caminho, sizeof caminho, "%s/ajustes-hub.txt", saida) < (int)sizeof caminho);
  FILE *f = fopen(caminho, "w");
  assert(f && fputs(aj, f) >= 0 && fclose(f) == 0);
  free(aj);
  assert(snprintf(caminho, sizeof caminho, "%s/after-g-%s.png", saida, nome) < (int)sizeof caminho);
  fluxo00_shot_png(shot, caminho);
  printf("G-%s locale=en foco=%s material=%s tamanhoUiLocal=0 UI=%.0f%% escalaTextoLocal=2 Texto=%.0f%% "
         "effectsLevel=%s blur=%dx%d perfil=%s registros=%d\n",
         nome, chave, vidro ? "vidro" : "solido", 100 * ajustes_tamanho_ui(), 100 * ajustes_escala_texto(),
         gfx_efeitos_minimos() ? "minimos" : gfx_efeitos_leves() ? "leves" : "completos",
         gfx_modal_blur_w, gfx_modal_blur_h, perfis_item_ativo()->nome, diario_n(0));
}

static void perfil_teste_tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  perfil_evento(&e);
}

static void kidsFilmes(void) {
  static const struct { const char *id, *titulo, *arte; } f[] = {
    { "tt0120737", "The Fellowship of the Ring", "lotr-fellowship" },
    { "tt0816692", "Interstellar", "interstellar" }, { "tt2543164", "Arrival", "arrival" } };
  const char *dir = getenv("NV_F07_ARTE");
  static CatItem cat[3];
  for (int i = 0; i < 3; i++) {
    snprintf(cat[i].imdb, sizeof cat[i].imdb, "%s", f[i].id);
    snprintf(cat[i].tipo, sizeof cat[i].tipo, "movie");
    snprintf(cat[i].titulo, sizeof cat[i].titulo, "%s", f[i].titulo);
    snprintf(cat[i].poster, sizeof cat[i].poster, "%s/%s-poster.jpg", dir, f[i].arte);
    snprintf(cat[i].backdrop, sizeof cat[i].backdrop, "%s/%s-hero.jpg", dir, i ? f[i].arte : "arrival");
    diario_nome_definir(f[i].id, f[i].titulo, 2014, cat[i].poster);
  }
  cat_definir_tudo(cat, 3, NULL, 0);
  for (int i = 0; i < 3; i++) registrar(f[i].id, 10 + 6 * i, 17, 0);
  assert(dados_gravar("caca-l-trilha_kids.txt",
    "v1 1795896840\n120\ttt0120737\t20011219\t0\t-\tThe Fellowship of the Ring\n"
    "121\ttt0167261\t20021218\t0\t-\tThe Two Towers\n122\ttt0167260\t20031217\t0\t-\tThe Return of the King\n"));
  caca_iniciar();
  assert(caca_criar(CACA_TRILHA, 0, "kids", "The Lord of the Rings", "") == 0);
  CacaInfo info = {0};
  for (int i = 0; i < 200 && info.estado != CACA_PRONTA; i++) { caca_passo(agora + i, 0); caca_info(0, &info); SDL_Delay(5); }
  assert(info.vistos == 1 && info.total == 3);
}

static void g17(void) {
  PerfilDados d;
  assert(perfil_infantil_ativo() && !strcmp(perfis_item_ativo()->nome, "Kids"));
  assert(!diario_perfil_dados_mes(0, 2026, 11, &d, RELOGIO_FIXO));
  assert(diario_n(0) == 0 && d.plays == 0 && d.nDestaques == 0);
  socialvis_demo(0);
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(agora, RELOGIO_FIXO);
  perfil_abrir();
  perfil_definir_dados(&d);
  assert(perfil_estado() == PERFIL_ESTADO_PRONTO);
  capturar("17-i3TEGs", "infantil:proximo", 4);
  // Os tres botoes, so com o D-pad; Direita para no ultimo.
  perfil_teste_tecla(SDLK_RIGHT); assert(!strcmp(perfil_foco_chave(), "infantil:cristais"));
  perfil_teste_tecla(SDLK_RIGHT); perfil_teste_tecla(SDLK_RIGHT);
  assert(!strcmp(perfil_foco_chave(), "infantil:diario"));
  perfil_teste_tecla(SDLK_RETURN); assert(perfil_pediu_diario());
  perfil_teste_tecla(SDLK_LEFT); perfil_teste_tecla(SDLK_RETURN);
  assert(perfil_pediu_conquistas() && !perfil_pediu_diario());
  perfil_fechar();
  // Com tres filmes no mes e uma jornada a um passo do proximo cristal.
  kidsFilmes();
  assert(diario_perfil_dados_mes(0, 2026, 11, &d, RELOGIO_FIXO) && d.filmes == 3);
  perfil_abrir();
  perfil_definir_dados(&d);
  CatItem cena;
  assert(cat_copiar_por_id(d.destaques[0].id, NULL, &cena) && cena.backdrop[0]);
  for (int i = 0; i < 300 && !tex_obter_hero(cena.backdrop); i++) { quadro(); SDL_Delay(4); }
  for (int i = 0; i < 30; i++) quadro();
  capturar("17-kids", "infantil:proximo", 4);
  perfil_fechar();
  perfil_encerrar();
}

static void g18(void) {
  PerfilDados d;
  perfis_definir_ativo(1);
  assert(!perfil_infantil_ativo() && !strcmp(perfis_item_ativo()->nome, "Ana"));
  diarioAna();
  socialAna();
  jornadaAna();
  assert(diario_perfil_dados_mes(0, 2026, 11, &d, RELOGIO_FIXO));
  assert(d.plays == 41 && d.episodios == 23 && d.filmes == 18 && d.diasAtivosMes == 12);
  assert(d.nDestaques == 4 && !d.destaquesRecentes);
  // A prancha intercala séries e filmes. O Diário retorna a ordem por reproduções.
  assert(!strcmp(d.destaques[0].id, "tt11280740") && !strcmp(d.destaques[1].id, "tt14452776"));
  assert(!strcmp(d.destaques[2].id, "tt15239678") && !strcmp(d.destaques[3].id, "tt13238346"));
  PerfilDestaque urso = d.destaques[1];
  d.destaques[1] = d.destaques[2];
  d.destaques[2] = urso;
  assert(perfil_iniciar());
  perfil_teste_definir_agora_ms(agora, RELOGIO_FIXO);
  perfil_abrir();
  perfil_definir_dados(&d);
  int prontas = 0;
  for (int i = 0; i < 200; i++) {
    quadro();
    prontas = 0;
    for (int j = 0; j < 4; j++) {
      assert(!strcmp(d.destaques[j].poster, itens[j].poster));
      if (tex_obter_larg(itens[j].backdrop, 414.0f)) prontas++;
    }
    if (prontas == 4) break;
    SDL_Delay(4);
  }
  assert(prontas == 4);
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  menu_abrir();
  for (int i = 0; i < MENU_N; i++) teclaMenu(SDL_KEYDOWN, SDLK_DOWN, 0);
  assert(!strcmp(focoMenu(), "menu:conta"));
  teclaMenu(SDL_KEYDOWN, SDLK_RETURN, 0);
  assert(!strcmp(focoMenu(), "menu:trocar-perfil"));
  teclaMenu(SDL_KEYDOWN, SDLK_RETURN, 1);
  teclaMenu(SDL_KEYDOWN, SDLK_RETURN, 0);
  assert(menu_aberto() && !menu_pediu_trocar());
  assert(!strcmp(focoMenu(), "menu:trocar-perfil"));
  teclaMenu(SDL_KEYUP, SDLK_RETURN, 0);
  capturar("18-Q48C6", "menu:trocar-perfil", 1);

  teclaMenu(SDL_KEYDOWN, SDLK_DOWN, 0);
  quadro();
  assert(!strcmp(focoMenu(), "menu:perfil"));
  teclaMenu(SDL_KEYDOWN, SDLK_DOWN, 0);
  quadro();
  assert(!strcmp(focoMenu(), "menu:ajustes"));
  teclaMenu(SDL_KEYDOWN, SDLK_ESCAPE, 0);
  quadro();
  assert(menu_aberto() && !strcmp(focoMenu(), "menu:conta"));
  teclaMenu(SDL_KEYDOWN, SDLK_RETURN, 0);
  teclaMenu(SDL_KEYUP, SDLK_RETURN, 0);
  assert(!strcmp(focoMenu(), "menu:trocar-perfil"));
  teclaMenu(SDL_KEYDOWN, SDLK_RETURN, 0);
  assert(!menu_aberto() && menu_pediu_trocar() && !menu_pediu_trocar());
  menu_abrir();
  teclaMenu(SDL_KEYDOWN, SDLK_ESCAPE, 0);
  assert(!menu_aberto() && menu_destino() == MENU_PERFIL);
  for (int i = 0; i < 20; i++) quadro();
  assert(!strcmp(perfil_foco_chave(), "porta:diario"));
  perfil_fechar();
  perfil_encerrar();
}

int main(int argc, char **argv) {
  assert(argc == 2);
  saida = argv[1];
  vidro = getenv("NV_F07_SOLIDO") == NULL;
  assert(setenv("TZ", "UTC", 1) == 0);
  tzset();
  const char *dados = getenv("NUVIO_DADOS");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  char conf[512];
  snprintf(conf, sizeof conf, "idioma 1\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\n"
           "tamanhoUiLocal 0\nescalaTextoVersaoLocal 2\nescalaTextoLocal 2\nvidroLocal %d\n"
           "vidroFoscoLocal 1\nvidroQualidadeLocal 2\nperfilFundoLocal 0\n"
           "menuTopoLocal 0\nhomeLayoutLocal 0\nmenuPerfilLocal 0\nsocialLocal 0\n", !vidro);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n"));
  assert(dados_gravar("ajustes.txt", conf));
  ajustes_dir(dados);
  shot = fluxo00_shot_iniciar("fluxo07-lote4-hub");
  char pasta[4096];
  assert(realpath("deploy/app/art", pasta));
  gfx_icones_dir(pasta);
  logoapp_iniciar(pasta);
  assert(companion_iniciar());
  assert(menu_iniciar());
  menu_definir_destino(MENU_PERFIL);
  perfisConta();
  g17();
  g18();
  companion_encerrar();
  fluxo00_shot_fechar(shot);
  return 0;
}
