// NUVIO SENSE ABERTO DA PAUSA (Fluxo 08 S-13..S-18, S-26..S-28), pelo caminho
// do app: o player pausado sobe o Painel de Pausa, OK na linha do Sense abre o
// overlay e as teclas andam por app_evento. Tudo com dados de mentira.
//   NUVIO_DADOS=dir vazio NUVIO_SHOT_ASSETS=dir <bin> <pasta> [cena]
#define login_concluido pausaLogin
#define perfilsel_concluido pausaEscolha
#include "../src/app.c"
#undef login_concluido
#undef perfilsel_concluido
#include "fluxo00_shot_common.h"
#include "avisos.h"
#include "pausacom.h"
#include "neste.h"
#include "intro.h"
#include "parental.h"
#include "anim.h"
#include "farolanel.h"
#include "streamfit.h"
#include "redemarca.h"
#include "iptvfontes.h"
#include "diagnostico.h"
#include "sensepausa.h"
#include "senseacao.h"

int pausaLogin(void) { return 1; }
int pausaEscolha(void) { return 1; }
void pausacom_shot(const char *imdb, int temporada, int episodio, const PcComentario *c, int n);
void neste_shot(const char *imdb, int temp, int ep, const NesteElenco *el);
void senseui_shot_hora(const char *hhmm);
void senseui_shot_inicial(const char *inicial);
const char *senseui_shot_foco_id(void);
const char *senseui_shot_rotulo_focado(void);
int senseui_shot_n_alvos(void);
void player_shot_engasgos(Uint32 agora, int n);

static Fluxo00Shot shot;
static const char *saida;
static GLuint texQuadro;
static char hero[1024], logo[1024];
static Uint32 agoraT = 200000u;
static int segurar = 1;   // ate o OK no Sense: a maquina lenta nao pode cair na tela ambiente

static Uint32 relogioFarol(void) { return SDL_GetTicks(); }

static int semDesenho;    // a espera so atualiza: desenhar 1080p em software leva segundos
static void quadro(float dt) {
  SDL_PumpEvents();
  agoraT = SDL_GetTicks();
  fluxo00_shot_quadro(shot, agoraT);
  if (segurar) pausao_segurar_ambiente(agoraT);
  app_atualizar(dt, agoraT);
  if (semDesenho) return;
  ponteiro_quadro(agoraT);
  /* o quadro parado do video, por baixo de tudo */
  gfx_tex_aspect_atual = 16.0f / 9.0f;
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect((GfxRect){ 0, 0, SHOT_W, SHOT_H }, texQuadro, GFX_CARD, 0, 0, 0, 0.0f, 1, 1, 1, 1);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
  app_desenhar(agoraT);
  ponteiro_desenhar();
}
static void espera(Uint32 ms) {
  // Pelo relogio e pelo tempo somado dos quadros: na maquina de teste um quadro
  // leva mais que um passo da animacao.
  Uint32 t0 = SDL_GetTicks(), ant = t0;
  float soma = 0.0f;
  int k = 0;
  do {
    semDesenho = k++ % 6 != 0;
    Uint32 t = SDL_GetTicks();
    float dt = (float)(t - ant) / 1000.0f;
    ant = t;
    if (dt > 0.05f) dt = 0.05f;
    soma += dt;
    quadro(dt);
    SDL_Delay(4);
  } while (SDL_GetTicks() - t0 < ms || soma * 1000.0f < (float)ms);
  semDesenho = 0;
  for (k = 0; k < 3; k++) quadro(0.016f);
}
static void foto(const char *id) {
  char c[1024];
  snprintf(c, sizeof c, "%s/%s.png", saida, id);
  fluxo00_shot_png(shot, c);
  printf("FOTO %s sense=%d pausa=%d foco=%s rotulo=%s\n", id, senseui_aberto(), pausao_visivel(),
         senseui_aberto() ? senseui_shot_foco_id() : "-", senseui_aberto() ? senseui_shot_rotulo_focado() : "-");
  fflush(stdout);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = k;
  app_evento(&e);
  e.type = SDL_KEYUP;
  app_evento(&e);
  quadro(0.016f);
}
static GLuint carregarTex(const char *p) {
  SDL_Surface *a = IMG_Load(p), *s;
  GLuint t = 0;
  assert(a);
  s = SDL_ConvertSurfaceFormat(a, SDL_PIXELFORMAT_RGBA32, 0);
  SDL_FreeSurface(a);
  glGenTextures(1, &t);
  glBindTexture(GL_TEXTURE_2D, t);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, s->w, s->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
  SDL_FreeSurface(s);
  return t;
}

static VideoSimulacao *simulado;
// Os 30 s de antes da pausa, com tres paradas para carregar: o que a amostra do
// Sense teria visto com o filme andando.
static void historicoTocando(void) {
  static const signed char nivel[30] = { 90, 88, 86, 80, 60, 40, 20, 0, 20, 40, 70, 85, 80, 60, 35, 0, 20, 45, 80, 85,
                                         60, 50, 22, 0, 18, 22, 45, 48, 20, 15 };
  Uint32 t = SDL_GetTicks() - 31000u;
  VideoStats s;
  simulado->tocando = 1;
  for (int i = 0; i < 30; i++) {
    video_stats_vazio(&s);
    s.quadrosPerdidos = 0; s.quadros = 36000; s.bufferPct = nivel[i];
    video_simular_estatisticas(&s);
    simulado->bufferandoMs = nivel[i] ? 0 : 900;
    video_simular(simulado);
    senseacao_diag_amostrar(t + 1000u * (Uint32)i);
  }
  simulado->tocando = 0; simulado->bufferandoMs = 0;
  video_simular(simulado);
}

// `sev`: o episodio da prancha S-26 (Severance, em ingles); senao o S-13.
static void titulo(int sev, int engasgos) {
  static const char *nomes[4] = { "Adam Scott", "Britt Lower", "Zach Cherry", "John Turturro" };
  static const char *papeis[4] = { "Mark S.", "Helly R.", "Dylan G.", "Irving B." };
  CatItem c;
  CatEp eps[5];
  PcComentario pc[6];
  NesteElenco ne;
  int ep = sev ? 4 : 1;
  double dur = sev ? 3430.0 : 4440.0, pos = sev ? 1122.0 : 1500.0;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, sev ? "tt11280740" : "tt12637874");
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, sev ? "Severance" : "Fallout");
  snprintf(c.meta, sizeof c.meta, sev ? "2022 · Drama · 16" : "2024 · Drama · 18");
  c.temporada = 1; c.episodio = ep;
  snprintf(c.nomeEpisodio, sizeof c.nomeEpisodio, sev ? "The You You Are" : "The End");
  for (int i = 0; sev && i < 4; i++) {
    snprintf(c.elenco[i].nome, sizeof c.elenco[i].nome, "%s", nomes[i]);
    snprintf(c.elenco[i].papel, sizeof c.elenco[i].papel, "%s", papeis[i]);
  }
  c.nElenco = sev ? 4 : 0;
  snprintf(c.backdrop, sizeof c.backdrop, "%s", hero);
  if (sev) snprintf(c.logo, sizeof c.logo, "%s", logo);
  cat_definir(&c, 1);
  memset(eps, 0, sizeof eps);
  for (int i = 0; i < 5; i++) {
    eps[i].temporada = 1; eps[i].episodio = i + 1;
    snprintf(eps[i].duracao, sizeof eps[i].duracao, sev ? "57 min" : "74 min");
    snprintf(eps[i].nome, sizeof eps[i].nome, "Episode %d", i + 1);
    snprintf(eps[i].data, sizeof eps[i].data, sev ? "2022" : "2024");
  }
  snprintf(eps[ep - 1].nome, sizeof eps[0].nome, "%s", c.nomeEpisodio);
  if (sev) {
    snprintf(eps[3].sinopse, sizeof eps[3].sinopse, "Mark\xe2\x80\x99s outie learns more about Petey. Helly\xe2\x80\x99s rebellion gets louder, and a wellness session leaves Irving shaken.");
    eps[3].notaImdb = 86; eps[3].nota = 84;
  }
  cat_definir_episodios(0, eps, 5);
  if (sev) {
    memset(pc, 0, sizeof pc);
    for (int i = 0; i < 6; i++) {
      snprintf(pc[i].texto, sizeof pc[i].texto, "The waffle party line had me rewinding twice. Best episode of the season so far, and the ending lands.");
      snprintf(pc[i].autor, sizeof pc[i].autor, "marcus.l");
      snprintf(pc[i].lingua, sizeof pc[i].lingua, "en");
      pc[i].nota = 9; pc[i].curtidas = 214;
    }
    pausacom_shot(c.imdb, 1, 4, pc, 6);
    memset(&ne, 0, sizeof ne);
    ne.n = 1;
    snprintf(ne.p[0].nome, sizeof ne.p[0].nome, "Yul Vazquez");
    neste_shot(c.imdb, 1, 4, &ne);
  }
  player_abrir(0, NULL);
  player_definir_episodio(1, ep);
  player_erro_fonte();
  player_limpar_erro_fonte();
  { static VideoSimulacao v;
    simulado = &v;
    v.largura = 3840; v.altura = 2160; v.aceita = 1; v.pronto = 1; v.tocando = 0;
    v.duracao = dur; v.pos = pos; v.bufferFim = pos + 40.0;
    video_simular(&v); }
  { VideoStats s;
    video_stats_vazio(&s);
    s.quadrosPerdidos = 0; s.quadros = 36000;
    video_simular_estatisticas(&s); }
  player_shot_tocou("https://cdn-a.example.net/f/episodio.mkv", pos, dur);
  player_shot_video(1);
  player_shot_quadro_cru(1);
  intro_shot_definir(NULL, 0);
  parental_shot(NULL, NULL, 0);
  player_shot_engasgos(SDL_GetTicks(), engasgos);
  player_shot_estado(SDL_GetTicks(), (float)pos, (float)dur, 0, 0, 0, 0);
  player_shot_esconder();
}

// A lista de fontes do episodio: 4K HDR de 38 GB (a que toca) e um 1080p menor.
static void fontes(void) {
  static Stream l[2];
  memset(l, 0, sizeof l);
  for (int i = 0; i < 2; i++) {
    snprintf(l[i].provedor, sizeof l[i].provedor, "AIOStreams");
    snprintf(l[i].url, sizeof l[i].url, "https://cdn-%c.example.net/f/episodio.mkv", 'a' + i);
    l[i].altura = i ? 1080 : 2160;
    l[i].tamanhoMB = i ? 4100 : 36240;
    l[i].tamanhoBytes = i ? 4300000000ull : 38000000000ull;
    snprintf(l[i].rotulo, sizeof l[i].rotulo, i ? "1080p WEB-DL" : "4K HDR WEB-DL");
    if (!i) snprintf(l[i].descricao, sizeof l[i].descricao, "Fallout S01E01 25 Mb/s");
    l[i].badges = i ? 0 : badges_bit("v-hdr10");
    l[i].mp4 = 1;
  }
  stream_definir_lista(l, 2);
  stream_definir_atual(0);
}
// 8 Mb/s medidos no servidor da fonte, com tres paradas nos ultimos 2 minutos.
static void rede(int kbps) {
  int v[8];
  redemarca_observar(7, 1);
  streamfit_rede(redemarca_atual());
  for (int i = 0; i < 8; i++) v[i] = kbps;
  streamfit_diagnostico(redemarca_atual(), "https://cdn-a.example.net/f/episodio.mkv", v, 8, streamfit_agora_ms());
}

// O pior trecho com paradas: a barra da rede guarda a parada e a velocidade.
static void paradas(int n) {
  for (int i = 0; i < n; i++) farol_ev(FM_PLAYER, FE_PARADO, 1, 4000, 0, NULL);
}
static void contaAoVivo(void) {
  assert(iptv_conta_adicionar(IPTV_M3U) >= 0);
  iptv_conta_ativar(1);
}
static void addonDeMentira(void) {
  AddonRemoto a = { "AIOStreams", "http://127.0.0.1:8799/manifest.json", 1 };
  addons_definir_lista(&a, 1);
}
// O7-04: a fonte respondeu em 0,4 s e o primeiro quadro nunca chegou.
static void naoAbriu(void) {
  static VideoSimulacao v;
  VideoStats s;
  titulo(0, 0);
  fontes(); rede(38000);
  memset(&v, 0, sizeof v);
  v.aceita = 1; v.iniciando = 1;
  simulado = &v; video_simular(&v);
  video_stats_vazio(&s); s.primeiroByteMs = 400;
  video_simular_estatisticas(&s);
  segurar = 0;
  espera(1500);
  senseui_abrir_frase("Por que o vídeo não abre?");
  espera(2500); foto("V0kx8c");
}
static void subirPausa(void) {
  for (int i = 0; i < 40 && !pausao_visivel(); i++) espera(500);
  espera(1200);
  tecla(SDLK_UP);
  if (pausao_foco_zona() != 1) tecla(SDLK_UP);
  espera(700);
  printf("PAUSA visivel=%d zona=%d\n", pausao_visivel(), pausao_foco_zona());
  fflush(stdout);
}
static void abrirSense(void) {   // OK na linha do Sense; daqui em diante so o app segura a pausa
  segurar = 0;
  tecla(SDLK_RETURN);
  assert(senseui_aberto());
}
// Move a seta como o main.c faz; repete no fim porque ela dorme parada.
static void apontar(int x, int y) {
  SDL_Event e = { .type = SDL_MOUSEMOTION };
  for (int k = 0; k < 2; k++) {
    e.motion.x = x - 6 + 6 * k; e.motion.y = y; e.motion.xrel = 6;
    ponteiro_evento(&e, app_evento);
    if (!k) espera(500);
  }
  for (int k = 0; k < 3; k++) quadro(0.05f);
}
static void focar(const char *id) {   // anda pela direita, tecla a tecla
  for (int i = 0; i < 12 && strcmp(senseui_shot_foco_id(), id); i++) { tecla(SDLK_DOWN); espera(120); }
  if (strcmp(senseui_shot_foco_id(), id)) for (int i = 0; i < 12 && strcmp(senseui_shot_foco_id(), id); i++) { tecla(SDLK_UP); espera(120); }
  espera(700);
}
static void velocidade(void) {
  focar("sp-velocidade");
  printf("ADDONS n=%d ativo=%d sondado=%d fonte=%d\n", addons_n(), addons_ativo(0), addons_sondado(0), addons_fornece(0, ADD_STREAM));
  tecla(SDLK_RETURN);
  DiagVazaoPausa v;
  int tirou = 0;
  {
    for (int i = 0; i < 1400; i++) {
      semDesenho = i > 0; quadro(0.033f); semDesenho = 0;
      diagnostico_vazao_pausa_ler(&v);
      if (!tirou && v.estado == DIAG_VP_MEDINDO && v.segundo >= 5 && v.segundo <= 7 && v.kbps > 0) { for (int q = 0; q < 10; q++) { semDesenho = q < 8; quadro(0.05f); } foto("JeojL"); tirou = 1; }
      if (v.estado != DIAG_VP_MEDINDO) break;
      SDL_Delay(20);
    } }
  assert(tirou);
  espera(1200);
  foto("TCipR");
  tecla(SDLK_RETURN);
  espera(900);
  foto("volta-velocidade");
}
static void voltaCompleta(void) {
  foto("pausa");
  abrirSense();
  for (int i = 0; i < 6 && getenv("MOTION"); i++) { char n[40]; snprintf(n, sizeof n, "entrada-%02d", i); quadro(0.040f); foto(n); }
  espera(1300);
  foto("D5g54z");
  focar("sp-objetivo");
  foto("resumo-objetivo");
  tecla(SDLK_RETURN);
  espera(900);
  foto("objetivo-entra");
  tecla(SDLK_DOWN);
  espera(700);
  foto("kUzPP");
  tecla(SDLK_RETURN);
  espera(400);
  foto("objetivo-trocado");
  tecla(SDLK_ESCAPE);
  espera(900);
  foto("volta-objetivo");
  focar("sp-objetivo"); tecla(SDLK_RETURN); espera(300); tecla(SDLK_UP); tecla(SDLK_RETURN); tecla(SDLK_ESCAPE); espera(400);
  velocidade();
  focar("sp-relatorio");
  tecla(SDLK_RETURN);
  espera(900);
  foto("relatorio-enviando");
  avisos_teste_envio(2, 0, 200, "7K2Q4M", 180000, 900);
  espera(1200);
  foto("ExU0k");
  tecla(SDLK_RETURN);
  espera(900);
  foto("volta-relatorio");
  tecla(SDLK_RETURN);
  espera(200);
  avisos_teste_envio(3, AVISOS_ENVIO_OFFLINE, 0, "", 0, 0);
  espera(900);
  foto("relatorio-falhou");
  avisos_teste_envio(1, 0, 0, "", 0, 0);   /* a rede voltou: o app reenvia sozinho e a tela acompanha */
  espera(1400);
  avisos_teste_envio(2, 0, 200, "7K2Q4M", 180000, 900);
  espera(700);
  foto("relatorio-reenviado");
  assert(!strcmp(senseui_shot_rotulo_focado(), "Pronto"));
  tecla(SDLK_ESCAPE);
  espera(700);
  tecla(SDLK_ESCAPE);
  espera(900);
  foto("volta-pausa");
  assert(!senseui_aberto() && pausao_visivel() && pausao_foco_zona() == 1 && !pausao_ambiente_ativo());
}

int main(int argc, char **argv) {
  const char *dados = getenv("NUVIO_DADOS"), *solido = getenv("SOLIDO"), *assets = getenv("NUVIO_SHOT_ASSETS");
  const char *idioma = getenv("IDIOMA"), *cena = argc > 2 ? argv[2] : "conta";
  char arte[4096], aj[512];
  int sev = !strcmp(cena, "S26");
  assert(argc >= 2 && dados && assets);
  saida = argv[1];
  dados_iniciar(dados);
  snprintf(aj, sizeof aj, "idioma %s\nidiomaAutoLocal 0\nhomeLayoutLocal 2\nescalaTextoLocal 2\nescalaTextoVersaoLocal 1\n"
           "seekrLocal 0\nseekrFitaLocal 0\npausaElencoLocal 0\nnotaEpisodio 3\nchaptersKindsLocal 7\n%s%s",
           idioma ? idioma : sev ? "1" : "0", getenv("ACENTO") ? "focoAcentoLocal 0\n" : "", getenv("REDUZIDO") ? "performanceAutoVersaoLocal 1\nanimacoes 1\n" : "");
  assert(dados_gravar("ajustes.txt", aj));
  assert(dados_gravar("ajustes-p1.txt", "marcarCenaLocal 0\noQuePerdiLocal 0\npausaElencoLocal 0\nnotaEpisodio 3\nchaptersKindsLocal 7\n"));
  assert(dados_gravar("perfis.txt", sev ? "1\t0\t1\t0\t#44308C\tAna\t\t\t0\n" : "1\t0\t1\t0\t#44308C\tMarina\t\t\t0\n"));
  assert(dados_gravar("perfil.txt", "1\n"));
  assert(dados_gravar("gemini.txt", "chave-de-teste\n"));
  assert(dados_gravar("sessao.txt",
    "eyJhbGciOiJub25lIn0.eyJzdWIiOiJudXZpby1jb250YS0xIiwiZXhwIjoyNTAwMDAwMDAwfQ.sig\nref-token-1\n0\n"));
  ajustes_dir(dados);
  ajustes_definir_vidro(!(solido && *solido == '1'));
  sessao_iniciar();
  perfis_carregar_ativo();
  shot = fluxo00_shot_iniciar("sense-pausa");
  assert(realpath("deploy/app/art", arte));
  gfx_icones_dir(arte);
  badges_carregar(arte);
  extras_carregar(arte);
  logoapp_iniciar(arte);
  farolanel_relogio(relogioFarol);
  snprintf(hero, sizeof hero, "%s/severance-hero.jpg", assets);
  snprintf(logo, sizeof logo, "%s/severance-logo.png", assets);
  texQuadro = carregarTex(hero);
  app_shot_sessao_pronta();
  ponteiro_teste_janela(SHOT_W, SHOT_H);
  { struct tm lt; time_t t = time(NULL);
    localtime_r(&t, &lt);
    lt.tm_hour = 21; lt.tm_min = 20; lt.tm_sec = 0;
    plrilha_shot_hora(mktime(&lt)); }
  senseui_shot_hora("21:20");
  if (!sev) senseui_shot_inicial("M");
  if (!strcmp(cena, "conta") || !strcmp(cena, "canais")) contaAoVivo();
  espera(300);
  if (!strcmp(cena, "semvideo")) {   /* O7-06 na home, pelo pedido por frase */
    senseui_abrir_frase("Como está a reprodução nesta TV?");
    espera(2500); foto("wQKcx");
    return 0;
  }
  if (!strcmp(cena, "naoabriu")) { naoAbriu(); return 0; }
  titulo(sev, !strcmp(cena, "liso") ? 0 : 3);
  fontes();
  if (strcmp(cena, "liso")) { rede(8000); paradas(3); } else rede(60000);
  subirPausa();
  addonDeMentira();   /* depois do arranque: a sessao de mentira esquece a lista */
  printf("AJUSTES acento=%d reduzido=%d vidro=%d\n", ajustes_foco_acento(), ajustes_animacoes_reduzidas(), ajustes_vidro());
  assert(ajustes_animacoes_reduzidas() == (getenv("REDUZIDO") != NULL));
  if (sev) { espera(1500); foto("TOWCD"); return 0; }
  if (!strcmp(cena, "conta")) { voltaCompleta(); return 0; }
  if (!strcmp(cena, "pergunta")) historicoTocando();
  abrirSense();
  espera(1500);
  foto(!strcmp(cena, "liso") ? "liso" : !strcmp(cena, "canais") ? "canais-resumo" : idioma ? "AkHZr" : "P1zym");
  if (!strcmp(cena, "ponteiro")) {
    apontar(1040, 397);
    foto("Sn5jb");
    assert(!strcmp(senseui_shot_foco_id(), "sp-voltar"));
    apontar(1400, 700);
    foto("ponteiro-linha");
    assert(!strcmp(senseui_shot_foco_id(), "sp-relatorio"));
    apontar(1400, 492);
    { SDL_Event e = { .type = SDL_MOUSEBUTTONDOWN };
      e.button.button = SDL_BUTTON_LEFT; e.button.x = 1400; e.button.y = 492; e.button.clicks = 1;
      ponteiro_evento(&e, app_evento);
      e.type = SDL_MOUSEBUTTONUP;
      ponteiro_evento(&e, app_evento); }
    espera(900);
    foto("ponteiro-objetivo");
    assert(!strcmp(senseui_shot_foco_id(), "sp-qualidade"));
  }
  if (!strcmp(cena, "velocidade")) velocidade();
  if (!strcmp(cena, "pergunta")) {
    tecla(SDLK_UP); espera(500); foto("campo-foco");
    tecla(SDLK_RETURN); espera(2500); foto("padeP");
    tecla(SDLK_ESCAPE); espera(900); foto("volta-pergunta");
    tecla(SDLK_ESCAPE); espera(900); foto("volta-pausa");
    assert(!senseui_aberto() && pausao_visivel() && pausao_foco_zona() == 1);
  }
  if (!strcmp(cena, "pensando")) {
    /* Cancelar um pedido feito da pausa devolve o resumo; recolhido com Voltar e
       reaberto na linha do Sense, o pedido segue com a frase na pilula */
    tecla(SDLK_UP); tecla(SDLK_RETURN);
    senseacao_shot_definir_estado(SENSE_EST_PENSANDO, NULL);
    espera(600); foto("pensando");
    tecla(SDLK_RETURN); espera(700); foto("cancelado");
    assert(senseui_aberto() && !strcmp(senseui_shot_foco_id(), "sp-voltar"));
    tecla(SDLK_UP); tecla(SDLK_RETURN);
    senseacao_shot_definir_estado(SENSE_EST_PENSANDO, NULL);
    espera(300); tecla(SDLK_ESCAPE); espera(900);
    assert(!senseui_aberto() && pausao_visivel());
    abrirSense(); espera(900); foto("reaberto");
    assert(senseui_pediu_resposta());
    senseacao_shot_definir_estado(SENSE_EST_LIVRE, NULL); quadro(0.016f);
    tecla(SDLK_ESCAPE); espera(700);
    assert(!strcmp(senseui_shot_foco_id(), "sp-voltar"));
  }
  if (!strcmp(cena, "diagnostico") || !strcmp(cena, "canais")) {
    int canais = !strcmp(cena, "canais");
    focar(canais ? "sp-canais" : "sp-diagnostico");
    tecla(SDLK_RETURN); espera(1500); foto(cena);
    printf("TELA %d player=%d\n", (int)tela, player_aberto());
    assert(!senseui_aberto() && !player_aberto() && tela == (canais ? TELA_LIVETV_DIAG : TELA_DIAGNOSTICO));
  }
  return 0;
}
