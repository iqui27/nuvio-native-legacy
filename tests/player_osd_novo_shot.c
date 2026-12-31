// OSD novo da TV (player_osd_novo.inc) desenhado pelo player de verdade.
//   bash tests/player_osd_novo_shot.sh <dir>
#include "../src/seekr.h"
#include "../src/idiomacod.h"
#include "../src/perfis.h"
#include "../src/dados.h"
#include <SDL2/SDL_image.h>
#ifndef GL_UNPACK_ROW_LENGTH
#define GL_UNPACK_ROW_LENGTH 0x0CF2   /* GLES2 headers (Linux): Mesa takes it */
#endif
static GLuint artes[12];
void nav21_offline(void);
static int estadoFix(void) { return SEEKR_PRONTO; }
static int chaveFix(void) { return 1; }
static void pedirFix(const char *id, int t, int e, long d) { (void)id; (void)t; (void)e; (void)d; }
// The strip: the frame at the scrub point and one either side.
static int quadrosFix(double pos, int n, GLuint *t, double *cue) {
  int i;
  for (i = 0; i < n; i++) {
    double c = n == 1 ? pos : pos + (i - 1) * 10.0;
    t[i] = artes[(n == 1 ? 1 : i + 0) % 12 + 8 > 11 ? 11 : (n == 1 ? 9 : 8 + i)];
    if (cue) cue[i] = c;
  }
  return 1;
}
static int velhoFix(void) { return 0; }
// Chapter i shows art i; the last one is "not made yet" (a plain tile).
static int nCapFix = 0;
static int capQuadrosFix(const int *idx, int n, GLuint *t) {
  int i;
  for (i = 0; i < n; i++) t[i] = idx[i] == nCapFix - 1 ? 0 : artes[idx[i] % 8];
  return 1;
}
static int capitulosLig(void) { return 7; }
#define seekr_estado estadoFix
#define seekr_tem_chave chaveFix
#define seekr_pedir pedirFix
#define seekr_quadros quadrosFix
#define seekr_quadro_velho velhoFix
#define seekr_capitulo_quadros capQuadrosFix
#define ajustes_capitulos capitulosLig
// O halo do cursor e os eventos usam o mesmo relógio da captura.
static Uint32 tempoPlayer(void);
#define SDL_GetTicks tempoPlayer
#include "../src/player.c"
#undef SDL_GetTicks
#undef seekr_estado
#undef seekr_tem_chave
#undef seekr_pedir
#undef seekr_quadros
#undef seekr_quadro_velho
#undef seekr_capitulo_quadros
#undef ajustes_capitulos
#ifndef __APPLE__
// Linux (Mesa): the app's own context, GLES 2.0, not the macOS 2.1 one the
// glass fixture asks for.
static int attrShot(SDL_GLattr a, int v) {
  if (a == SDL_GL_CONTEXT_MAJOR_VERSION) { SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); v = 2; }
  if (a == SDL_GL_CONTEXT_MINOR_VERSION) v = 0;
  return SDL_GL_SetAttribute(a, v);
}
#define SDL_GL_SetAttribute attrShot
// GLES reads back RGBA only: read that and pack it to the RGB the fixture saves.
static void lerRGB(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, void *p) {
  unsigned char *q = malloc((size_t)w * h * 4), *o = p; size_t i;
  (void)f;
  glReadPixels(x, y, w, h, GL_RGBA, t, q);
  for (i = 0; i < (size_t)w * h; i++) { o[i * 3] = q[i * 4]; o[i * 3 + 1] = q[i * 4 + 1]; o[i * 3 + 2] = q[i * 4 + 2]; }
  free(q);
}
#define glReadPixels lerRGB
#endif
#define main iniciarFixtureGlass
#include "player_glass_shot.c"
#undef main
#undef SDL_GL_SetAttribute
#undef glReadPixels

static Uint32 tempoPlayer(void) { return relogio; }

// A gravação é opcional. Entrega um em cada dois quadros do FBO ao
// codificador, sem gravar imagens intermediárias nem capturar a tela do Mac.
static FILE *videoPercurso;
static void gravarPercurso(void) {
  static unsigned quadro;
  static unsigned char *pixels;
  if (quadro++ % 2) return;
  conferirMaterialPlayer();
  size_t bytes = (size_t)LW * LH * 4;
  if (!pixels) { pixels = malloc(bytes); assert(pixels); }
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glReadPixels(0, 0, LW, LH, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  if (fwrite(pixels, 1, bytes, videoPercurso) != bytes) abort();
}

static GLuint carregar(const char *p) {
  SDL_Surface *sf = IMG_Load(p), *t; GLuint tex = 0;
  if (!sf) return 0;
  t = SDL_ConvertSurfaceFormat(sf, SDL_PIXELFORMAT_ABGR8888, 0); SDL_FreeSurface(sf);
  if (!t) return 0;
  if (getenv("NUVIO_SHOT_COESAO") && !strcmp(p, serie.backdrop) && ajustes_cor_viva()) {
    CorvivaPaleta paleta;
    if (corviva_extrair(t->pixels, t->w, t->h, t->pitch, &paleta)) {
      corviva_anotar(p, &paleta);
      corviva_definir(p, 1);
      corviva_quadro(1.f / 60, ajustes_cor_viva(), ajustes_cor_logo(), 1);
    }
  }
  glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, t->pitch / 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, t->w, t->h, 0, GL_RGBA, GL_UNSIGNED_BYTE, t->pixels);
  glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
  SDL_FreeSurface(t);
  return tex;
}
static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  player_evento(&e);
  e.type = SDL_KEYUP; player_evento(&e);
  ultimoInput = relogio;   // the fixture's clock, not SDL's: the OSD stays up
}

static GLuint cenaTex;
static void cenaFundo(void) {
  gfx_rect((GfxRect){ 0, 0, 1920, 1080 }, cenaTex, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, 1);
}
// A mola avança e a cena não. Assim a barra mantém o mesmo cursor e os
// mesmos tempos nas quatro posições, inclusive na comparação por pixels.
static const float instante = 1122.0f;
static void quadrosFoto(int total, int fixar) {
  unsigned faltas = tex_n_falta;
  for (int k = 0; k < total; k++) {
    if (fixar) {
      if (!scrubbing && !capFoco) posSeg = instante;
      ultimoInput = relogio;
    }
    // O ícone que precisou de decode acende em 120 ms de tempo real.
    // Deixe essa transição terminar antes do último quadro da foto.
    if (k == total - 1 && tex_n_falta != faltas) SDL_Delay(130);
    quadros(1);
  }
}
static void foto(const char *n) {
  quadrosFoto(45, 1);
  salvar(n);
}
static void fotoClara(void) {
  // Desenhe a mesma camada de controles sobre cor uniforme, sem que a arte
  // de abertura da simulação pinte a cena por cima do fundo de teste.
  glBindFramebuffer(GL_FRAMEBUFFER, fbo); glViewport(0, 0, LW, LH);
  fundoClaro();
  gfx_hdr_ui = player_ui_hdr();
  osdnVeus(1);
  osdNovoDesenhar(relogio, 1, 1, item());
  plrilha_desenhar(relogio);
  gfx_hdr_ui = 1;
  salvar("22-cena-branca");
}
static void posicao(int esquerda, int acima) {
  assert(ajustes_shot_valor("plrBotoesLadoLocal", esquerda));
  assert(ajustes_shot_valor("plrInfoPosLocal", acima));
  assert(ajustes_player_botoes_esquerda() == esquerda);
  assert(ajustes_player_info_acima() == acima);
}

// Mesmo percurso de um controle, incluindo a soltura de OK que chega à folha.
static void teclaFolha(void (*entregar)(const SDL_Event *), SDL_Keycode k) {
  SDL_Event e = { .key = { .type = SDL_KEYDOWN, .keysym.sym = k } };
  entregar(&e);
  e.type = SDL_KEYUP;
  entregar(&e);
}
static void verificarFundo(int livre) {
  ponteiro_teste_toque(1);
  assert(ponteiroNoTransporte() == livre);
  ponteiro_teste_toque(0);
}
static void menusTV(void) {
  static const char *provedores[] = {"Aurora", "Órbita", "Horizonte", "Aurora", "Órbita"};
  static Stream st[5];
  simularFaixas();
  player_shot_estado(relogio, instante, 3430, 1, PLR_CC, 1, 0);
  verificarFundo(1);
  if (videoPercurso) quadrosFoto(42, 1);
  tecla(SDLK_DOWN);
  if (videoPercurso) quadrosFoto(42, 1);
  assert(!barraFoco && botao == PLR_CC);
  for (int leg = 1; leg >= 0; --leg) {
    if (!leg) { tecla(SDLK_RIGHT); if (videoPercurso) quadrosFoto(38, 1); }
    int b = leg ? PLR_CC : PLR_AUDIO;
    assert(botao == b);
    tecla(SDLK_RETURN);
    int pedido = player_pediu_faixas();
    assert(pedido == (leg ? 2 : 1));
    faixas_abrir_em(pedido - 1);
    verificarFundo(0);
    foto(leg ? "60-legendas" : "62-audio");
    int antes = leg ? video_legenda_atual() : video_audio_atual();
    teclaFolha(faixas_evento, SDLK_RETURN);
    quadrosFoto(24, 1);
    teclaFolha(faixas_evento, leg ? SDLK_UP : SDLK_DOWN);
    foto(leg ? "61-legendas-escolha" : "63-audio-escolha");
    assert(faixas_aberta());
    assert(antes == (leg ? video_legenda_atual() : video_audio_atual()));
    teclaFolha(faixas_evento, SDLK_ESCAPE);
    quadrosFoto(40, 1);
    assert(faixas_aberta());
    assert(antes == (leg ? video_legenda_atual() : video_audio_atual()));
    teclaFolha(faixas_evento, SDLK_ESCAPE);
    quadrosFoto(40, 1);
    assert(!faixas_aberta() && botao == b && !barraFoco);
    verificarFundo(1);
  }
  tecla(SDLK_LEFT); tecla(SDLK_LEFT); assert(botao == PLR_EPISODIOS);
  if (videoPercurso) quadrosFoto(38, 1);
  tecla(SDLK_RETURN);
  assert(episodios_aberto()); verificarFundo(0);
  foto("64-episodios");
  teclaFolha(episodios_evento, SDLK_DOWN);
  quadrosFoto(6, 1); salvar("64-episodios-meio");
  foto("65-episodio-seguinte");
  { SDL_Event voltar = { .key = { .type = SDL_KEYDOWN, .repeat = 1, .keysym.scancode = NV_SCANCODE_BACK } };
    episodios_evento(&voltar);
    assert(episodios_aberto());
    voltar.key.repeat = 0;
    episodios_evento(&voltar);
  }
  quadrosFoto(40, 1);
  assert(!episodios_aberto() && botao == PLR_EPISODIOS);

  for (int i = 0; i < 5; i++) {
    snprintf(st[i].provedor, sizeof st[i].provedor, "%s", provedores[i]);
    snprintf(st[i].rotulo, sizeof st[i].rotulo, "Severance");
    snprintf(st[i].url, sizeof st[i].url, "https://example.invalid/%d.mkv", i);
    st[i].tamanhoMB = 18400 / (i + 1);
    st[i].altura = i < 3 ? 2160 : 1080;
    st[i].fileIdx = -1;
    st[i].badges = badges_bit(i < 3 ? "r-4k" : "r-1080") | badges_bit(i ? "a-ddp" : "a-atmos")
                   | badges_bit(i ? "v-hdr10" : "v-dv");
  }
  stream_definir_lista(st, 5);
  stream_definir_atual(0);
  tecla(SDLK_LEFT); assert(botao == PLR_FONTES);
  if (videoPercurso) quadrosFoto(38, 1);
  tecla(SDLK_RETURN); assert(player_pediu_fontes());
  stream_folha_contexto("Severance · T1 E4");
  stream_folha_abrir(); verificarFundo(0);
  foto("66-fontes");
  teclaFolha(stream_folha_evento, SDLK_DOWN);
  foto("67-fonte-alternativa");
  teclaFolha(stream_folha_evento, SDLK_ESCAPE); quadrosFoto(40, 1);
  assert(!stream_folha_aberta() && botao == PLR_FONTES);
  playinfo_open(); verificarFundo(0);
  playinfo_close(); verificarFundo(1);
  anim_politica_reduzida = 1;
  tecla(SDLK_RIGHT); quadrosFoto(1, 1);
  assert(botao == PLR_EPISODIOS && osdn.foco[PLR_EPISODIOS].x == 1 && osdn.foco[PLR_FONTES].x == 0);
  salvar("68-movimento-reduzido");
  anim_politica_reduzida = 0;
  player_shot_esconder();
  quadrosFoto(60, 1);
  player_shot_recuperacao(1, relogio, 0);
  quadrosFoto(55, 1);
  assert(recuperacao.ativa && !plrilha_baixa_visivel());
  salvar("70-antes-900ms");
  quadrosFoto(44, 1);
  assert(plrilha_baixa_visivel() && !plrilha_centro_visivel());
  salvar("71-retomando");
  player_shot_recuperacao(0, relogio, 0);
  quadrosFoto(45, 1);
  assert(!plrilha_baixa_visivel() && !visivel);
  salvar("72-retomada");
  player_shot_estado(relogio, instante, 3430, 1, PLR_CC, 1, 0);
}
static void elencoNaPausa(void) {
  const PonteiroAlvo *alvos;
  assert(ajustes_shot_valor("relogioTelaLocal", 1) && !ajustes_relogio_ligado());
  assert(pausao_visivel() && !tocando);
  tecla(SDLK_DOWN);
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); quadros(12);
  assert(!strcmp(pausao_pessoa_focada(), "John Turturro"));
  tecla(SDLK_RETURN);
  assert(nesteAberto && pausao_visivel());
  quadros(48);
  assert(mtv.pes_ == 2 && mtv.cobrePausa == 1);
  ponteiro_teste_toque(1);
  ponteiro_quadro(relogio);
  quadros(1);
  ponteiro_desenhar();
  salvar("55-elenco-sem-relogio");
  int n = ponteiro_teste_lista(&alvos);
  int fundoHit = ponteiro_teste_hit(48, 900), pessoa = -1;
  assert(fundoHit >= 0 && fundoHit < n && alvos[fundoHit].ativar == mtvFora);
  for (int j = 0; j < n; j++) {
    if (alvos[j].ativar == nesteTvAtivar && alvos[j].a == 2) {
      pessoa = ponteiro_teste_hit(alvos[j].x + 40, alvos[j].y + 70);
      break;
    }
  }
  assert(pessoa >= 0 && pessoa < n && alvos[pessoa].ativar == nesteTvAtivar);
  alvos[pessoa].ativar(alvos[pessoa].a, alvos[pessoa].b);
  ponteiro_teste_toque(0);
  assert(pes1.on && !tocando);
  assert(!strcmp(pes1.p.nome, "John Turturro"));
  tecla(SDLK_ESCAPE);
  assert(nesteAberto && !pes1.on);
  mtvFora(0, 0);
  assert(!nesteAberto && pausao_visivel() && !tocando);
  assert(ajustes_shot_valor("relogioTelaLocal", 0));
}
static void creditosTV(void) {
  VideoSimulacao v = { .largura = 3840, .altura = 2160, .pronto = 1, .duracao = 3430, .pos = 3390 };
  SDL_Event e = { .key = { .type = SDL_KEYDOWN, .keysym.sym = SDLK_RIGHT } };
  pausao_fechar();
  assert(ajustes_shot_valor("proximoAutoLocal", 0) && ajustes_proximo_auto());
  pausaPessoa = 0;
  player_shot_estado(relogio, (float)v.pos, (float)v.duracao, 1, PLR_CC, 1, 0);
  player_shot_esconder();
  video_simular(&v);
  player_shot_video(1);
  quadros(36);
  posplay_shot(0, 1, 1, 5, relogio + 8720);
  quadros(45);
  assert(posplay_visivel());
  salvar("80-creditos");
  assert(posplay_evento(&e));
  quadros(45);
  assert(posplay_visivel());
  salvar("81-ficar");
  posplay_fechar();
  player_shot_video(0);
}
int main(int argc, char **argv) {
  static const MkvCap caps[] = {
    { 0, "Cold Open" }, { 191, "The Elevator" }, { 754, "Macrodata Refinement" }, { 1266, "Wellness" },
    { 2001, "The Break Room" }, { 2577, "Chapter 6" }, { 3271, "Credits" } };
  char *init[] = { argv[0], argv[1], "capitulos-init" };
  static const char *nomes[] = {
    "Good News About Hell", "Half Loop", "In Perpetuity", "The You You Are",
    "The Grim Barbarity of Optics and Design", "Hide and Seek", "Defiant Jazz",
    "What's for Dinner?", "The We We Are" };
  enum { nEps = sizeof nomes / sizeof *nomes };
  CatEp eps[nEps];
  const char *lingua = getenv("NUVIO_SHOT_IDIOMA");
  int i;
  assert(argc == 2);
  nav21_offline();
  dados_iniciar("deploy/app/art");
  assert(iniciarFixtureGlass(3, init) == 0);
  perfis_carregar_ativo();
  aplicarMaterialPlayer();
  if (getenv("NUVIO_SHOT_TEMA")) assert(ajustes_shot_valor("selected_theme", atoi(getenv("NUVIO_SHOT_TEMA"))));
  if (getenv("NUVIO_SHOT_HDR_UI")) assert(ajustes_shot_valor("hdrUiLocal", atoi(getenv("NUVIO_SHOT_HDR_UI"))));
  player_shot_quadro_cru(1);
  assert(ajustes_shot_valor("idioma", (lingua ? atoi(lingua) : IDIOMA_PT) + 1));
  { time_t agora = time(NULL); struct tm hora;
    localtime_r(&agora, &hora); hora.tm_hour = 21; hora.tm_min = 20; hora.tm_sec = 0;
    plrilha_shot_hora(mktime(&hora)); }
  for (i = 0; i < 12; i++) {
    char p[1024];
    if (getenv("NUVIO_SHOT_CAPS"))
      snprintf(p, sizeof p, "%s/sev-cap%d.jpg", getenv("NUVIO_SHOT_CAPS"), 1 + i % 6);
    else snprintf(p, sizeof p, "deploy/app/art/%02d.jpg", i + 2);
    artes[i] = carregar(p);
  }
  nCapFix = 7;
  ajustes_shot_valor("seekrLocal", 0);
  ajustes_shot_valor("seekrFitaLocal", 0);
  { const char *b = getenv("CENA"), *lg = getenv("LOGO");
    // O catálogo e o player devem apontar para os mesmos episódios até a pausa.
    snprintf(serie.imdb, sizeof serie.imdb, "tt11280740");
    serie.temporada = 1;
    serie.episodio = 4;
    snprintf(serie.titulo, sizeof serie.titulo, "Severance");
    if (b) snprintf(serie.backdrop, sizeof serie.backdrop, "%s", b);
    cenaTex = carregar(serie.backdrop);
    snprintf(serie.logo, sizeof serie.logo, "%s", lg ? lg : ""); }
  snprintf(serie.meta, sizeof serie.meta, "2022 \xc2\xb7 57 min \xc2\xb7 Drama");
  snprintf(serie.nomeEpisodio, sizeof serie.nomeEpisodio, "%s", nomes[3]);
  snprintf(serie.sinopse, sizeof serie.sinopse, "Mark's outie learns more about Petey. Helly's rebellion gets louder, and a wellness session leaves Irving shaken.");
  { static const char *E[][3] = { { "Adam Scott", "Mark", "adam-scott" }, { "Britt Lower", "Helly", "britt-lower" }, { "John Turturro", "Irving", "john-turturro" }, { "Zach Cherry", "Dylan", "zach-cherry" }, { "Patricia Arquette", "Cobel", "patricia-arquette" } };
    for (i = 0; i < 5; i++) { snprintf(serie.elenco[i].nome, 64, "%s", E[i][0]); snprintf(serie.elenco[i].papel, 64, "%s", E[i][1]);
      if (getenv("ELENCO")) snprintf(serie.elenco[i].foto, 512, "%s/elenco-%s.jpg", getenv("ELENCO"), E[i][2]); }
    serie.nElenco = 5; }
  ajustes_shot_valor("pausaElencoLocal", 0); ajustes_shot_valor("pausaNotasLocal", 0); ajustes_shot_valor("pausaComentariosLocal", 0); ajustes_shot_valor("pausaAmbienteLocal", 0);
  ajustes_player_foco = 1;
  abrir(&serie);
  memset(eps, 0, sizeof eps);
  eps[3].notaImdb = 86; eps[3].nota = 84;
  for (i = 0; i < nEps; i++) {
    eps[i].temporada = 1; eps[i].episodio = i + 1;
    snprintf(eps[i].nome, sizeof eps[i].nome, "%s", nomes[i]);
    if (getenv("NUVIO_SHOT_COESAO") && (i == 3 || i == 4))
      snprintf(eps[i].sinopse, sizeof eps[i].sinopse, "%s", i == 3
               ? "Mark descobre mais sobre Petey. Helly decide ir além, enquanto Irving recebe uma visita inesperada."
               : "Mark e Helly exploram os corredores da Lumon. Irving tenta entender o que aconteceu na sala de descanso.");
    if (getenv("NUVIO_SHOT_CAPS"))
      snprintf(eps[i].thumb, sizeof eps[i].thumb, "%s/sev-cap%d.jpg", getenv("NUVIO_SHOT_CAPS"), 1 + i % 6);
    else if (getenv("THUMB")) snprintf(eps[i].thumb, sizeof eps[i].thumb, "%s", getenv("THUMB"));
  }
  cat_definir_episodios(0, eps, nEps);
  { VideoSimulacao v = { .largura = 3840, .altura = 2160, .dv = 1, .atmos = 1,
                         .nAudio = 1, .nLeg = 1, .bufferFim = 1576,
                         // HDR so conta com video no ar (player_ui_hdr)
                         .aceita = getenv("NUVIO_SHOT_HDR_UI") != NULL };
    faixa(&v.audio[0], "English", "en", "A_TRUEHD");
    faixa(&v.leg[0], "Português (Brasil)", "pt-BR", "S_TEXT/UTF8");
    video_simular(&v); }
  capmkv_aplicar(caps, 7);
  player_shot_estado(relogio, instante, 3430.0f, 1, PLR_CC, 1, 0);
  player_shot_ep(1, 4, nomes[3], serie.meta);
  if (cenaTex) fundo = cenaFundo;
#ifdef NV_SHOT_MENUS
  return capturarFolha(getenv("NUVIO_SHOT_FOLHA"));
#endif
  // Começa com os padrões de uma instalação nova. As quatro combinações
  // mantêm a mesma legenda ativa, para a comparação ser só de posição.
  assert(osdRevela());
  assert(!ajustes_player_botoes_esquerda() && !ajustes_player_info_acima());
  foto("01-barra");
  if (getenv("NUVIO_SHOT_VIDEO") && *getenv("NUVIO_SHOT_VIDEO")) {
    videoPercurso = fdopen(3, "wb");
    assert(videoPercurso);
    extra = gravarPercurso;
    quadrosFoto(60, 1);
    tecla(SDLK_DOWN);
    quadrosFoto(54, 1);
    for (int b = 0; b < 3; b++) { tecla(SDLK_LEFT); quadrosFoto(36, 1); }
    assert(botao == PLR_OPTIONS);
    tecla(SDLK_UP);
    quadrosFoto(36, 1);
    extra = NULL;
  }
  player_shot_foco(PLR_CC, 0); quadros(6); salvar("01-revela-meio");
  foto("03-legendas");
  posicao(0, 1); foto("03-direita-acima");
  posicao(1, 1); foto("03-esquerda-acima");
  posicao(1, 0); foto("03-esquerda-ao-lado");
  player_shot_foco(PLR_CC, 1); foto("01-barra-esquerda");
  posicao(0, 0);
  { static const struct { int b; const char *n; } B[] = {
      { PLR_PROXIMO, "02-proximo" }, { PLR_FONTES, "04-fontes" }, { PLR_EPISODIOS, "05-episodios" },
      { PLR_OPTIONS, "06-opcoes" }, { PLR_AUDIO, "07-audio" } };
    for (i = 0; i < (int)(sizeof B / sizeof *B); i++) {
      player_shot_foco(B[i].b, 0);
      if (i == 0) {
        OsdnLeitura l;
        osdnLeitura(&l, PLR_PROXIMO, 0);
        assert(!l.reservarMini && !l.mini);
        if (eps[4].thumb[0]) {
          // Aguarde a foto local sem avançar a animação de foco.
          osdnLeitura(&l, PLR_PROXIMO, 1);
          assert(l.reservarMini);
          for (int k = 0; !l.mini && k < 100; k++) {
            SDL_Delay(5); tex_novo_quadro(); tex_bombear(8);
            osdnLeitura(&l, PLR_PROXIMO, 1);
          }
          assert(l.reservarMini && l.mini);
        }
        quadros(6); salvar("02-proximo-meio");
      }
      foto(B[i].n);
      assert(!barraFoco && botao == B[i].b);
    } }
  player_shot_ep(1, nEps, nomes[nEps - 1], serie.meta);
  player_shot_foco(PLR_PROXIMO, 0);
  foto("08-fim-temporada");
  assert(botao == PLR_PROXIMO && !transporteHabilitado(PLR_PROXIMO));
  player_shot_ep(1, 4, nomes[3], serie.meta);
  {
    IntroTrecho abertura = { .inicio = 20, .fim = 96, .tipo = INTRO_ABERTURA };
    intro_shot_definir(&abertura, 1);
    player_shot_estado(relogio, 25, 3430, 1, PLR_CC, 1, 0);
    quadros(40); tecla(SDLK_UP); quadros(24);
    assert(skipFoco && trechoPulavel(NULL));
    salvar("09-pular");
    tecla(SDLK_DOWN); intro_shot_definir(NULL, 0);
    player_shot_estado(relogio, 4321, 45231, 1, PLR_AUDIO, 0, 0);
    quadros(40); salvar("10-tempos-longos");
    player_shot_estado(relogio, instante, 3430, 1, PLR_CC, 1, 0);
  }
#ifdef NV_PLAYER_DEBUG
  for (i = 1; i < OSDN_VAR_N; i++) { char n[32]; osdnTesteCiclar(0); snprintf(n, sizeof n, "1%d-botoes", i); foto(n); }
  osdnTesteCiclar(0);
  osdnTesteCiclar(1); foto("20-veu-forte"); osdnTesteCiclar(1); foto("21-veu-leve"); osdnTesteCiclar(1);
#endif
  player_shot_foco(PLR_CC, 0); quadros(45); fotoClara();
  player_shot_foco(PLR_CC, 1); foto("30-barra");
  player_shot_buscando(1); foto("31-busca"); player_shot_buscando(0);
  tecla(SDLK_UP); tecla(SDLK_UP); foto("32-capitulos");
  capFoco = 0; quadros(40);
  if (getenv("NUVIO_SHOT_COESAO")) {
    VideoSimulacao v = { .largura = 3840, .altura = 1606, .aceita = 1, .pronto = 1,
                         .tocando = 1, .pos = instante, .duracao = 3430, .buscaMove = 1 };
    video_simular(&v);
    player_shot_tocou("fixture://episodio.mp4", instante, 3430);
    player_shot_video(1);
    assert(ajustes_perdi() && opcoesComecarHabilitado());
  }
  if (videoPercurso) extra = gravarPercurso;
  player_shot_foco(PLR_OPTIONS, 0); player_shot_opcoes(relogio, 1, 0, 0); foto("40-opcoes");
  assert(player_proximo_episodio() && cat_n_episodios(idxAtual()) == nEps);
  { SDL_Event e = { .key = { .type = SDL_KEYUP, .keysym.sym = SDLK_RETURN } };
    int original = player_aspecto();
    player_evento(&e);
    verificarFundo(0);
    tecla(SDLK_RETURN); assert(aspIlha.ativa && aspectoVideo() == original);
    tecla(SDLK_RIGHT); quadros(4); salvar("41-opcoes-proporcao-meio"); foto("41-opcoes-proporcao");
    verificarFundo(0);
    assert(player_aspecto() == original && aspectoVideo() != original);
    tecla(SDLK_ESCAPE); quadros(40);
    assert(!aspIlha.ativa && player_opcoes_aberta() && aspectoVideo() == original);
  }
  tecla(SDLK_DOWN); tecla(SDLK_RIGHT); foto("42-opcoes-perdi");
  if (getenv("NUVIO_SHOT_COESAO")) assert(opn.id == OP_PERDI);
  tecla(SDLK_DOWN); foto("43-opcoes-neste");
  if (getenv("NUVIO_SHOT_COESAO")) assert(opn.id == OP_NESTE);
  tecla(SDLK_DOWN); foto("44-opcoes-cena");
  if (getenv("NUVIO_SHOT_COESAO")) assert(opn.id == OP_MARCAR);
  tecla(SDLK_DOWN); foto("45-opcoes-linha");
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_RIGHT); foto("46-opcoes-teste");
  player_shot_opcoes(relogio, 0, 0, 0);
  if (getenv("NUVIO_SHOT_COESAO")) { player_shot_video(0); menusTV(); }
  // Pausa: 4 s parado sobe o painel; depois, um foco por vez.
  player_shot_foco(PLR_CC, 1); tocando = 0; pausaPessoa = 1; fundo = cenaTex ? cenaFundo : NULL;
  if (videoPercurso) {
    extra = NULL;
    quadrosFoto(210, 0);   // corte da espera antes de abrir a pausa
    extra = gravarPercurso;
    quadrosFoto(90, 0);
  } else quadrosFoto(300, 0);
  assert(pausao_visivel()); salvar("50-pausa");
  { static const struct { int k; const char *n; } P[] = { { SDLK_RIGHT, "51-pausa-perdi" }, { SDLK_UP, "52-pausa-sense" }, { SDLK_RIGHT, "53-pausa-elenco" }, { SDLK_UP, "54-pausa-comentario" } };
    for (i = 0; i < 4; i++) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = P[i].k; player_evento(&e); quadros(45); salvar(P[i].n); } }
  if (getenv("NUVIO_SHOT_COESAO")) { elencoNaPausa(); creditosTV(); }
  if (videoPercurso) {
    quadros(60);
    if (fclose(videoPercurso)) abort();
    videoPercurso = NULL;
  }
  printf("ok\n");
  return 0;
}
