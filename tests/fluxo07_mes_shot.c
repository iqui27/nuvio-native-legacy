// Fluxo 07 · Perfil, Sobre voce, Mapa, Amigos e Diario novos (g7w1uz, TxX0j).
// Reaproveita a conta da Ana de fluxo07_lote4_hub_shot.c com o mes da prancha:
// 9 filmes e 23 episodios em 15 dias. Confere tambem o caminho do D-pad.
#define main hub_main
#include "fluxo07_lote4_hub_shot.c"
#undef main
#include "diarioui.h"
#include <unistd.h>
#include "amigoperfil.h"
#include "pessoas.h"
#include "grupoui.h"
#include "grupo.h"
#include "travaui.h"
#include "companionui.h"

#include "conquistas.h"

static int noDiario, naConq, naOutra;   // naOutra: 1 amigo, 2 pessoas, 3 grupo, 4 trava, 5 celular

static void q2(void) {
  agora += 32;
  perfil_teste_definir_agora_ms(agora, RELOGIO_FIXO);
  fluxo00_shot_quadro(shot, agora);
  anim_quadro_id++;
  anim_dt_quadro = .032f;
  if (naOutra == 1) { amigoperfil_atualizar(.032f, agora); amigoperfil_desenhar(agora); }
  else if (naOutra == 2) { pessoas_atualizar(.032f, agora); pessoas_desenhar(agora); }
  else if (naOutra == 3) { grupoui_atualizar(.032f, agora); grupoui_desenhar(agora); }
  else if (naOutra == 4) { travaui_atualizar(.032f, agora); travaui_desenhar(agora); }
  else if (naOutra == 5) { companionui_atualizar(.032f, agora); companionui_desenhar(agora); }
  else if (naConq) { conquistas_atualizar(.032f, agora); conquistas_desenhar(agora); }
  else if (noDiario) { diarioui_atualizar(.032f, agora); diarioui_desenhar(agora); }
  else { perfil_atualizar(.032f, agora); perfil_desenhar(agora); }
  ilha_relogio_visivel(1);
  ilha_posicionar(2);
  ilha_coberta(naOutra == 4 && travaui_cobre_ilha());
  ilha_desenhar(agora);
}

static void foto_(const char *nome, int quadros) {
  char c[1024];
  for (int i = 0; i < quadros; i++) { q2(); SDL_Delay(3); }
  assert(snprintf(c, sizeof c, "%s/%s-%s.png", saida, nome, vidro ? "glass" : "solid") < (int)sizeof c);
  fluxo00_shot_png(shot, c);
  printf("%s foco=%s\n", nome, naConq ? conquistas_foco_chave() : noDiario ? diarioui_foco_chave() : perfil_foco_chave());
}

static void tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  if (naOutra == 1) amigoperfil_evento(&e);
  else if (naOutra == 2) pessoas_evento(&e);
  else if (naOutra == 3) { grupoui_evento_sdl(&e); e.type = SDL_KEYUP; grupoui_evento_sdl(&e); }
  else if (naOutra == 4) travaui_evento(&e);
  else if (naOutra == 5) companionui_evento(&e);
  else if (naConq) { conquistas_evento(&e); e.type = SDL_KEYUP; conquistas_evento(&e); SDL_Delay(k == SDLK_ESCAPE ? 260 : 0); }
  else if (noDiario) diarioui_evento(&e); else perfil_evento(&e);
  q2();
}

static void espera(const char *chave) {
  const char *f = naConq ? conquistas_foco_chave() : noDiario ? diarioui_foco_chave() : perfil_foco_chave();
  if (strcmp(f, chave)) { fprintf(stderr, "foco %s, esperado %s\n", f, chave); abort(); }
}

static const struct { const char *id, *tit, *arte; int serie; } OBRA[] = {
  { "tt0120737", "The Fellowship of the Ring", "lotr-fellowship", 0 }, { "tt11280740", "Severance", "severance", 1 },
  { "tt0110912", "Pulp Fiction", "pulp-fiction", 0 }, { "tt0816692", "Interstellar", "interstellar", 0 },
  { "tt9253284", "Andor", "andor", 1 }, { "tt10954984", "Nope", "nope", 0 }, { "tt2543164", "Arrival", "arrival", 0 },
  { "tt1856101", "Blade Runner 2049", "blade-runner-2049", 0 }, { "tt14452776", "The Bear", "the-bear", 1 },
  { "tt15398776", "Oppenheimer", "oppenheimer", 0 }, { "tt13238346", "Past Lives", "past-lives", 0 },
  { "tt15239678", "Dune: Part Two", "dune-part-two", 0 }
};
static const struct { int dia, obra, eps; } MES[] = {
  { 3, 0, 0 }, { 6, 1, 2 }, { 7, 2, 0 }, { 8, 3, 0 }, { 11, 1, 3 }, { 13, 4, 3 }, { 14, 5, 0 }, { 14, 1, 2 }, { 17, 6, 0 },
  { 19, 7, 0 }, { 19, 8, 2 }, { 20, 9, 0 }, { 22, 4, 3 }, { 24, 10, 0 }, { 25, 8, 4 }, { 27, 11, 0 }, { 28, 1, 4 }
};

static void mesDaPrancha(void) {
  static CatItem cat[12];
  const char *dir = getenv("NV_F07_ARTE");
  char p[600];
  for (int i = 0; i < 12; i++) {
    snprintf(cat[i].imdb, sizeof cat[i].imdb, "%s", OBRA[i].id);
    snprintf(cat[i].tipo, sizeof cat[i].tipo, "%s", OBRA[i].serie ? "series" : "movie");
    snprintf(cat[i].titulo, sizeof cat[i].titulo, "%s", OBRA[i].tit);
    snprintf(cat[i].poster, sizeof cat[i].poster, "%s/%s-poster.jpg", dir, OBRA[i].arte);
    snprintf(p, sizeof p, "%s/%s-hero.jpg", dir, OBRA[i].arte);
    if (!access(p, R_OK)) snprintf(cat[i].backdrop, sizeof cat[i].backdrop, "%.500s", p);
    diario_nome_definir(OBRA[i].id, OBRA[i].tit, (const int[]){ 2001, 2022, 1994, 2014, 2022, 2022, 2016, 2017, 2022, 2023, 2023, 2024 }[i], cat[i].poster);
  }
  cat_definir_tudo(cat, 12, NULL, 0);
  int ep[12] = { 0 };
  for (size_t i = 0; i < sizeof MES / sizeof *MES; i++) {
    int o = MES[i].obra;
    for (int k = 0; k < (MES[i].eps ? MES[i].eps : 1); k++) {
      DiarioEntrada d = { 0 };
      snprintf(d.id, sizeof d.id, "%s", OBRA[o].id);
      d.tipo = OBRA[o].serie ? DIARIO_SERIE : DIARIO_FILME;
      d.temporada = OBRA[o].serie ? 1 : 0;
      d.episodio = OBRA[o].serie ? ++ep[o] : 0;
      d.quando = RELOGIO_FIXO - (28 - MES[i].dia) * 86400 - 14400 + k * 3600 + (long long)(i % 3) * 600;
      d.hora = (short)(((MES[i].dia + 0) % 7) * 24 + 16 + k);
      d.nota10 = o == 8 || o == 3 ? 0 : 9;
      d.durSeg = OBRA[o].serie ? 2940 : 9960;
      d.cor = 0x3355AAu + 0x100u * (unsigned)i * 7;
      d.origem = DIARIO_ORIG_PLAYER;
      if (o == 11) d.tags = 1u << DIARIO_TAG_VISUAL | 1u << DIARIO_TAG_TRILHA;
      if (o == 8 && MES[i].dia == 19 && k == 1) { d.flags = DIARIO_F_DORMIU; d.dormiuSeg = 2040; d.nota10 = 0; }
      if (o == 8) { d.comPerfis = 2; d.flags |= DIARIO_F_JUNTOS; }
      assert(diario_adicionar(0, &d) == 1);
    }
  }
}

// As telas que faltavam: grupo inteiro, trava, celular, resenhas e cristais desligados.
static void novas(void) {
  static const char *const NOME[] = { "Bruno", "Clara" };
  for (int volta = 0; volta < 3; volta++) {        // 0 unanime, 1 empate, 2 ninguem
    naOutra = 3;
    grupoui_teste_esquecer();
    grupoui_abrir();
    GrupoMotor *m = grupoui_teste_motor_mut();
    grupo_motor_definir_codigo(m, "328278");
    m->conectado = 1;
    for (int i = 0; i < 2; i++) assert(grupo_motor_adicionar_membro(m, NOME[i], NOME[i], "", "Phone", !i) == i + 1);
    m->membros[2].online = volta > 0;
    if (!volta) {
      foto_("grupo", 80); tecla(SDLK_UP); foto_("grupo-foco", 40); tecla(SDLK_UP); foto_("grupo-filtro", 30);
      tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); foto_("grupo-sugerir", 60);
      tecla(SDLK_ESCAPE); for (int i = 0; i < 30; i++) q2(); tecla(SDLK_LEFT);
    }
    int n = m->nPilha;
    tecla(SDLK_RETURN); for (int i = 0; i < 40; i++) q2();
    if (!volta) { foto_("grupo-votar", 60); tecla(SDLK_RIGHT); foto_("grupo-muito", 30); tecla(SDLK_LEFT); }
    for (int k = 0; k < n; k++)
      for (int p = 1; p < 3; p++) grupo_motor_registrar_voto_membro(m, p, k, volta == 2 || k > (volta ? 1 : 0) ? GR_VOTO_PASSO : GR_VOTO_TOPO);
    for (int k = 0; k < n; k++) {
      if (volta && !(volta == 1 && k < 2)) { tecla(SDLK_LEFT); }
      tecla(SDLK_RETURN);
      for (int j = 0; j < 40; j++) q2();
      if (!volta && k == n - 1 && m->fase == GR_VOTANDO) foto_("grupo-espera", 30);
    }
    if (m->fase == GR_VOTANDO) { tecla(SDLK_RETURN); for (int j = 0; j < 40; j++) q2(); }
    foto_(volta == 0 ? "grupo-fim" : volta == 1 ? "grupo-empate" : "grupo-ninguem", 60);
    if (!volta) { tecla(SDLK_DOWN); foto_("grupo-quase", 40); }
  }
  grupoui_fechar_imediato();

  naOutra = 4;
  assert(travaui_abrir(cat_item(4), 4));
  foto_("trava-nova", 80); tecla(SDLK_RETURN); tecla(SDLK_RIGHT); foto_("trava-nova-2", 40);
  tecla(SDLK_DOWN); tecla(SDLK_LEFT); foto_("trava-modo", 40);
  tecla(SDLK_DOWN); foto_("trava-travar", 40); tecla(SDLK_RETURN); for (int i = 0; i < 40; i++) q2();
  assert(travaui_abrir(cat_item(1), 1));
  foto_("trava-gerenciar", 60);
  travaui_shot_foco(4, 0);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); foto_("trava-desfazer", 50);
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); for (int i = 0; i < 40; i++) q2();
  trava_posicao("tt11280740", 1, 1, 4, 0); trava_posicao("tt11280740", 2, 1, 2, 0);
  printf("espera %d\n", travaui_abrir_espera_ep(1, 1, 5));
  foto_("trava-nasce", 4); foto_("trava-pergunta", 60); tecla(SDLK_DOWN); foto_("trava-pergunta-2", 30);
  travaui_shot_pin("1234", 4); foto_("pin-sem-rede", 50);
  travaui_shot_pin("12", 1); foto_("pin", 50);
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); for (int i = 0; i < 40; i++) q2();

  naOutra = 5;
  { CompConfirmacao c = { 0 };
    snprintf(c.celId, sizeof c.celId, "cel-9"); snprintf(c.celNome, sizeof c.celNome, "Pixel 8"); c.escopoCasa = 0;
    companionui_abrir_confirmacao(&c); foto_("celular-permitir", 60);
    companionui_fechar_imediato(); }

  naOutra = 1;
  { static SvPerfil b;
    static const struct { const char *id, *t; int nota; } R[] = {
      { "tt15239678", "The second half begs for a big screen. The desert sound is the best of the year.", 9 },
      { "tt13238346", "Silences that say everything.", 10 } };
    assert(socialvis_perfil("nuvio:Bruno", &b));
    b.estado = SV_PERFIL_OK; b.compartilha = 1; b.nResenhas = 2;
    for (int i = 0; i < 2; i++) {
      SvResenha *v = &b.resenhas[i];
      memset(v, 0, sizeof *v);
      snprintf(v->pessoaId, sizeof v->pessoaId, "nuvio:Bruno"); snprintf(v->imdb, sizeof v->imdb, "%s", R[i].id);
      snprintf(v->midia, sizeof v->midia, "movie"); snprintf(v->texto, sizeof v->texto, "%s", R[i].t);
      v->nota10 = R[i].nota; v->atualizado = RELOGIO_FIXO - (i + 1) * 86400;
    }
    socialvis_definir_perfil_extra("nuvio:Bruno", &b);
    socialvis_demo_local = 1;
    amigoperfil_abrir("nuvio:Bruno"); for (int i = 0; i < 30; i++) q2();
    tecla(SDLK_RIGHT); int col; for (int i = 0; i < 6 && amigoperfil_teste_foco(&col) != 2; i++) tecla(SDLK_DOWN);
    tecla(SDLK_RETURN); foto_("resenha", 80); tecla(SDLK_DOWN); foto_("resenha-troca", 5); foto_("resenha-2", 60); }

  naOutra = 0; naConq = 1;
  ajustes_definir_conquistas(0); conquistas_abrir_grade(); foto_("cristais-desligados", 60);
  tecla(SDLK_RETURN); assert(ajustes_conquistas()); foto_("cristais-ligados", 60);
  naConq = 0;
}

int main(int argc, char **argv) {
  PerfilDados d;
  assert(argc == 2);
  saida = argv[1];
  vidro = getenv("NV_F07_SOLIDO") == NULL;
  assert(!setenv("TZ", "UTC", 1));
  tzset();
  const char *dados = getenv("NUVIO_DADOS"), *lingua = getenv("NV_F07_IDIOMA");
  assert(dados && dados[0]);
  dados_iniciar(dados);
  char conf[512], pasta[4096];
  snprintf(conf, sizeof conf, "idioma %s\nidiomaAutoLocal 0\nperformanceAutoVersaoLocal 1\n"
           "tamanhoUiLocal 0\nescalaTextoVersaoLocal 2\nescalaTextoLocal 2\nvidroLocal %d\n"
           "vidroFoscoLocal 1\nvidroQualidadeLocal 2\nperfilFundoLocal 0\n"
           "menuTopoLocal 0\nhomeLayoutLocal 0\nmenuPerfilLocal 0\nsocialLocal 0\n", lingua ? lingua : "1", !vidro);
  assert(dados_gravar("aparencia-20.txt", "1\n") && dados_gravar("perfilfundo-20.txt", "1\n") && dados_gravar("ajustes.txt", conf));
  ajustes_dir(dados);
  shot = fluxo00_shot_iniciar("fluxo07-mes");
  assert(realpath("deploy/app/art", pasta));
  gfx_icones_dir(pasta);
  logoapp_iniciar(pasta);
  assert(companion_iniciar() && menu_iniciar());
  perfisConta();
  perfis_definir_ativo(1);
  assert(perfil_iniciar());

  // Mes vazio: hoje aceso, duas acoes e tres cartoes.
  perfil_teste_definir_agora_ms(agora, RELOGIO_FIXO);
  perfil_abrir();
  foto_("perfil-vazio", 40);
  espera("perfil:escolher");
  perfil_fechar();

  for (int i = 0; i < 4; i++) {        // as obras que socialAna e jornadaAna usam
    static const char *const T[4][3] = { { "tt11280740", "Severance", "severance" }, { "tt15239678", "Dune: Part Two", "dune-part-two" },
                                         { "tt14452776", "The Bear", "the-bear" }, { "tt13238346", "Past Lives", "past-lives" } };
    snprintf(itens[i].imdb, sizeof itens[i].imdb, "%s", T[i][0]);
    snprintf(itens[i].titulo, sizeof itens[i].titulo, "%s", T[i][1]);
    snprintf(itens[i].poster, sizeof itens[i].poster, "%s/%s-poster.jpg", getenv("NV_F07_ARTE"), T[i][2]);
  }
  mesDaPrancha();
  socialAna();
  { const char *dir = getenv("NV_F07_ARTE");
    char l[2000];
    snprintf(l, sizeof l, "v1 1795896840\n120\ttt0120737\t20011219\t0\t%s/lotr-fellowship-poster.jpg\tThe Fellowship of the Ring\n"
             "121\ttt0167261\t20021218\t0\t%s/lotr-two-towers-poster.jpg\tThe Two Towers\n122\ttt0167260\t20031217\t0\t%s/lotr-return-of-the-king-poster.jpg\tThe Return of the King\n", dir, dir, dir);
    assert(dados_gravar("caca-l-trilha_lotr.txt", l)); }
  caca_iniciar();
  assert(caca_criar(CACA_TRILHA, 0, "lotr", "The Lord of the Rings", "") == 0);
  { CacaInfo info = { 0 };
    for (int i = 0; i < 200 && info.estado != CACA_PRONTA; i++) { caca_passo(agora + i, 0); caca_info(0, &info); SDL_Delay(5); }
    assert(info.vistos == 1 && info.total == 3); }
  cqd_atualizar_local();
  assert(diario_perfil_dados_mes(0, 2026, 11, &d, RELOGIO_FIXO) && d.filmes == 9 && d.episodios == 23 && d.diasAtivosMes == 15);
  perfil_abrir();
  perfil_definir_dados(&d);
  for (int i = 0; i < 3; i++) q2();
  foto_("perfil-entrada", 1);
  foto_("perfil", 80);
  espera("porta:diario");
  tecla(SDLK_DOWN); espera("porta:jornadas"); foto_("perfil-jornada", 20);
  tecla(SDLK_RIGHT); espera("perfil:cristais"); tecla(SDLK_RIGHT); espera("perfil:pessoa");
  tecla(SDLK_UP); espera("porta:diario"); tecla(SDLK_UP); espera("perfil:mes"); foto_("perfil-mes", 20);
  tecla(SDLK_UP); espera("perfil:sobre"); tecla(SDLK_RIGHT); espera("perfil:amigos"); foto_("perfil-topo", 20);
  tecla(SDLK_RETURN); espera("amigo:0"); foto_("amigos", 60);
  tecla(SDLK_ESCAPE); espera("perfil:amigos");
  tecla(SDLK_LEFT); tecla(SDLK_RETURN); espera("sobre:horarios"); foto_("sobre", 60);
  while (strcmp(perfil_foco_chave(), "sobre:mapa")) tecla(SDLK_DOWN);
  foto_("sobre-mapa", 20);
  tecla(SDLK_RETURN); foto_("mapa", 60);
  for (int i = 0; i < 7; i++) tecla(SDLK_LEFT);
  foto_("mapa-vazio", 40);
  tecla(SDLK_ESCAPE); tecla(SDLK_ESCAPE); espera("perfil:sobre");
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); espera("porta:travas"); tecla(SDLK_RETURN); foto_("travas", 80);
  tecla(SDLK_RIGHT); foto_("travas-2", 60); tecla(SDLK_UP); foto_("travas-botao", 30);
  tecla(SDLK_ESCAPE); espera("porta:travas");
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  { CompDispositivo v[] = { { .celId = "cel-1", .nome = "Pixel 8", .perfilDono = 1, .escopoCasa = 1, .online = 1, .visivel = 1, .vistoEm = RELOGIO_FIXO },
                            { .celId = "cel-2", .nome = "iPhone", .perfilDono = 1, .visivel = 1, .vistoEm = RELOGIO_FIXO - 3 * 86400 } };
    comp_motor_aplicar_lista_rest(companion_teste_motor(), v, 2);
    companion_teste_motor()->conectados = 1; }
  foto_("celulares", 60); tecla(SDLK_RIGHT); foto_("celulares-2", 40);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RETURN); foto_("celulares-qr", 60);
  tecla(SDLK_ESCAPE); for (int i = 0; i < 30; i++) q2(); tecla(SDLK_ESCAPE); for (int i = 0; i < 20; i++) q2();
  espera("porta:celulares"); tecla(SDLK_LEFT); tecla(SDLK_LEFT); tecla(SDLK_LEFT); espera("perfil:sobre");
  perfil_definir_estado(PERFIL_ESTADO_INDISPONIVEL, "");
  foto_("perfil-velho", 30);
  perfil_definir_dados(&d);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); espera("porta:diario");
  tecla(SDLK_RETURN); assert(perfil_pediu_diario());

  // O Diario parte da fita do Perfil: o primeiro quadro tem os cartazes de la.
  noDiario = 1;
  diarioui_abrir_mes(2026, 11);
  diarioui_do_perfil();
  foto_("diario-viagem-0", 1); foto_("diario-viagem-1", 4);
  foto_("diario", 80);
  assert(diarioui_teste_fita_n() == 17 && diarioui_teste_fita_sel() == 16);
  tecla(SDLK_LEFT); foto_("diario-dune", 80);
  espera("diario:tt15239678");
  tecla(SDLK_UP); espera("diario:acao:ver"); tecla(SDLK_RIGHT); foto_("diario-botoes", 20);
  tecla(SDLK_RETURN); espera("nota:9"); foto_("nota-viagem", 3); foto_("nota", 60);
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); foto_("nota-tags", 20);
  DiarioEntrada e;
  assert(diario_entrada(0, diario_n(0) - 5, &e) && !strcmp(e.id, "tt15239678") && e.tags == (1u << 0 | 1u << 1 | 1u << 2));
  tecla(SDLK_ESCAPE); foto_("diario-volta", 40);
  tecla(SDLK_UP); foto_("diario-filtros", 1); tecla(SDLK_RIGHT); espera("diario:filtro:filmes"); foto_("diario-filmes", 60);
  tecla(SDLK_LEFT); tecla(SDLK_DOWN);
  while (diarioui_teste_fita_sel() > 10) tecla(SDLK_LEFT);
  tecla(SDLK_UP); foto_("diario-sono", 60);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); espera("diario:acao:acoes");
  tecla(SDLK_RETURN); espera("acao:episodio"); foto_("acoes", 60);   // dois episodios no dia: escolhe qual antes
  tecla(SDLK_DOWN); espera("acao:retomar");
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); espera("acao:data"); foto_("acoes-data", 20);
  tecla(SDLK_ESCAPE); for (int i = 0; i < 40; i++) q2();
  tecla(SDLK_UP);
  while (strcmp(diarioui_foco_chave(), "diario:cofre")) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); foto_("sync", 60);
  tecla(SDLK_ESCAPE); for (int i = 0; i < 30; i++) q2();
  tecla(SDLK_UP); espera("diario:mes"); foto_("diario-mes", 20);
  tecla(SDLK_RETURN); foto_("dias", 60); tecla(SDLK_ESCAPE); for (int i = 0; i < 40; i++) q2();
  tecla(SDLK_LEFT); foto_("diario-vazio", 60);

  // Cristais, todas as jornadas, pessoas e nenhuma jornada.
  naConq = 1;
  conquistas_arte_dir(pasta);
  conquistas_abrir_grade();
  foto_("cristais", 80);
  for (int i = 0; i < 18 && strcmp(conquistas_foco_chave(), "cristal:premios:0"); i++) tecla(SDLK_RIGHT);
  foto_("cristais-oscar", 60);
  tecla(SDLK_ESCAPE); assert(!conquistas_aberto());
  conquistas_abrir_jornadas(0); foto_("jornada", 60);
  tecla(SDLK_DOWN);
  while (strcmp(conquistas_foco_chave(), "jornada:nova")) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); foto_("todas", 120);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); foto_("todas-baixo", 60);
  tecla(SDLK_ESCAPE); espera("jornada:trilha:lotr/filme:121");
  tecla(SDLK_ESCAPE); assert(!conquistas_aberto());
  conquistas_abrir_pessoas(); foto_("pessoas", 60);
  tecla(SDLK_UP); tecla(SDLK_RIGHT); foto_("pessoas-tecla", 20);
  tecla(SDLK_RETURN); foto_("pessoas-digitar", 20);
  tecla(SDLK_ESCAPE); 
  while (caca_n()) caca_parar(0);
  conquistas_abrir_jornadas(-1); foto_("comecar", 80);
  naOutra = 1; amigoperfil_abrir("nuvio:Bruno"); foto_("amigo", 80); tecla(SDLK_DOWN); foto_("amigo-foco", 30);
  naOutra = 2; pessoas_abrir(); foto_("pessoas-add", 80);
  for (int i = 0; i < 5; i++) { tecla(SDLK_UP); }
  for (int i = 0; i < 6; i++) { char n[24]; tecla(SDLK_RIGHT); snprintf(n, sizeof n, "pessoas-aba-%d", i + 1); foto_(n, 40);
    if (!i) { tecla(SDLK_DOWN); tecla(SDLK_r); tecla(SDLK_8); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); foto_("pessoas-codigo", 40); tecla(SDLK_UP); tecla(SDLK_UP); } }
  novas();
  companion_encerrar();
  fluxo00_shot_fechar(shot);
  return 0;
}
