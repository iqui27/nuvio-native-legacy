// CAPTURAS E TECLAS DA SALA NOVA (juntosplateia.inc), sem rede: a sala vem de
// um retrato JSON pelo motor de verdade; os envios caem num falso.
// NAO ENTRA NA SUITE (*_shot.sh).   bash tests/plateia_shot.sh pasta/
#include <assert.h>
#define NV_REC_URL "http://fake.test"
#include "../src/juntos.c"
#include "ajustes.h"
#include "badges.h"
#include "anim.h"
#include "catalogo.h"
#include "dados.h"
#include "dethero.h"
#include "gfx.h"
#include "ilha.h"
#include "plrilha.h"
#include "juntosui.h"
#include "juntosui_priv.h"
#include "movfoco.h"
#include "streams.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#define F(x) do { int ok_ = (x); printf("%s: %s\n", ok_ ? "PASS" : "FALHA", #x); falhas += !ok_; } while (0)
static SDL_Window *win;
static const char *base;
static int falhas;
static double posFalsa = 2460;
static char enviado[8][512]; static int nEnv;
static double posDe(void *u, double *t) { (void)u; if (t) *t = SDL_GetTicks64(); return posFalsa; }
static void nadaI(void *u, int a) { (void)u; (void)a; }
static void nadaD(void *u, double a) { (void)u; (void)a; }
static int um(void *u) { (void)u; return 1; }
static unsigned zero(void *u) { (void)u; return 0; }
static double durDe(void *u) { (void)u; return 3240; }
static int envia(void *u, const char *j) { (void)u; snprintf(enviado[nEnv++ & 7], 512, "%s", j); return 0; }
static const char *ult(void) { return nEnv ? enviado[(nEnv - 1) & 7] : ""; }
// Guarda os pixels crus na pasta temporaria do teste. A compressao PNG fica
// para o fim, sem reter todos os quadros em RAM nem parar as molas a cada PNG.
static FILE *quadrosBrutos;
static struct { char nome[64]; int w, h; } cap[400]; static int nCap;
static void guarda(const char *nome, int meio) {
  if (meio && getenv("PLATEIA_SO_TELAS")) return;
  int w = meio ? 960 : 1920, h = meio ? 540 : 1080, x, y;
  unsigned char *q = malloc(1920 * 1080 * 4), *d = meio ? malloc((size_t)w * h * 4) : q;
  if (!q || !d || nCap >= 400) { fprintf(stderr, "Sem espaco para a captura %s\n", nome); exit(2); }
  glReadPixels(0, 0, 1920, 1080, GL_RGBA, GL_UNSIGNED_BYTE, q);
  if (meio) { for (y = 0; y < h; y++) for (x = 0; x < w; x++) { int c; for (c = 0; c < 3; c++)
        d[(y * w + x) * 4 + c] = (q[(y * 2 * 1920 + x * 2) * 4 + c] + q[(y * 2 * 1920 + x * 2 + 1) * 4 + c] + q[((y * 2 + 1) * 1920 + x * 2) * 4 + c] + q[((y * 2 + 1) * 1920 + x * 2 + 1) * 4 + c]) / 4; }
    free(q); }
  if (fwrite(d, (size_t)w * h * 4, 1, quadrosBrutos) != 1) { perror(nome); exit(2); }
  free(d);
  snprintf(cap[nCap].nome, 64, "%s", nome); cap[nCap].w = w; cap[nCap++].h = h;
}
static void gravaTudo(void) {
  if (fseek(quadrosBrutos, 0, SEEK_SET)) { perror("quadros"); exit(2); }
  for (int k = 0; k < nCap; k++) {
    int w = cap[k].w, h = cap[k].h;
    char c[700];
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
    if (!s) { fprintf(stderr, "%s\n", SDL_GetError()); exit(2); }
    for (int y = h - 1; y >= 0; y--) {
      unsigned char *l = (unsigned char *)s->pixels + y * s->pitch;
      if (fread(l, 4, w, quadrosBrutos) != (size_t)w) { fprintf(stderr, "Captura incompleta: %s\n", cap[k].nome); exit(2); }
      for (int x = 0; x < w; x++) l[x * 4 + 3] = 255;
    }
    snprintf(c, sizeof c, "%s/%s.png", base, cap[k].nome);
    if (IMG_SavePNG(s, c)) { fprintf(stderr, "%s: %s\n", c, IMG_GetError()); falhas++; }
    SDL_FreeSurface(s);
  }
  fclose(quadrosBrutos);
}
static void captura(const char *nome) { guarda(nome, 0); }
static void quadros(int n);
// `n` quadros, um a cada `passo`: a animacao vista de perto.
static void seq(const char *nome, int n, int passo) { char c[64]; for (int k = 0; k < n; k++) { quadros(passo); snprintf(c, sizeof c, "s-%s-%02d", nome, k); guarda(c, 1); } }
static int filme;
static char arte[700];
// Espere o decode local sem consumir o tempo de um aviso ou de uma mola.
// Ainda ha 15 quadros para a entrada das texturas antes da captura.
static void esperarTexturas(void) {
  Uint32 inicio = SDL_GetTicks();
  int pendentes;
  for (;;) {
    tex_estatisticas(NULL, &pendentes, NULL, NULL, NULL);
    if (!pendentes || SDL_GetTicks() - inicio >= 30000u) return;
    tex_bombear(3);
    SDL_Delay(10);
  }
}
static void quadros(int n) {
  // A captura de um estado transitorio nao pode depender do tempo que a GPU
  // ou o disco levam para entregar o quadro anterior. Simula 50 quadros/s.
  static Uint32 agora;
  if (!agora) agora = SDL_GetTicks();
  while (n-- > 0) {
    if (n == 14) esperarTexturas();
    agora += 20;
    agoraPasso = agora;
    GLuint t;
    txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); tex_bombear(3);
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    if (filme && (t = tex_obter_hero(arte))) gfx_arte_cover((GfxRect){ 0, 0, 1920, 1080 }, t, tex_aspecto(arte), 0, 0, 1);
    anim_politica_reduzida = ajustes_animacoes_reduzidas_usuario();
    juntosui_atualizar(agora);
    ilha_desenhar(agora);
    juntosui_veu_falas(); plrilha_desenhar(agora);
    juntosui_desenhar(agora);
    SDL_GL_SwapWindow(win); SDL_Delay(15);
  }
}
static int tecla(SDL_Keycode k) {
  SDL_Event e = {0}; int r;
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; r = juntosui_evento_sdl(&e);
  quadros(5);
  e.type = SDL_KEYUP; juntosui_evento_sdl(&e);
  quadros(1);
  return r;
}
static void evento_(JsEvTipo t, const char *quem, const char *k, const char *txt) {
  JsEvento e = {0}; e.tipo = t; snprintf(e.quem, sizeof e.quem, "%s", quem);
  if (k) snprintf(e.k, sizeof e.k, "%s", k); if (txt) snprintf(e.txt, sizeof e.txt, "%s", txt);
  juntosui_evento(&e);
}
static const char *SALA = "{\"t\":\"sala\",\"seq\":4,\"s\":1,\"tvchat\":1,\"rel\":{\"ep\":\"tt11280740:2:4\",\"estado\":\"lobby\",\"pos0\":0,\"t0\":1,\"autor\":\"nuvio:h\",\"op\":\"criar\"},"
  "\"membros\":[{\"id\":\"nuvio:h\",\"nome\":\"Henrique\",\"av\":\"A23\",\"st\":\"pronto\",\"anf\":true,\"on\":true,\"nivel\":\"A\",\"plat\":\"lg\",\"altura\":2160},"
  "{\"id\":\"nuvio:0\",\"nome\":\"Rafa\",\"av\":\"A30\",\"st\":\"carregando\",\"pct\":42,\"on\":true,\"nivel\":\"A\",\"plat\":\"wgt\"},"
  "{\"id\":\"nuvio:1\",\"nome\":\"Bia\",\"av\":\"A10\",\"st\":\"procurando\",\"on\":true,\"plat\":\"android\"}],\"controle\":\"todos\",\"max\":5,"
  "\"cfg\":{\"ep\":\"tt11280740:2:4\",\"titulo\":\"Severance\",\"poster\":\"\",\"codigo\":\"K7M2QX\",\"espera\":20}}";
static void fotosAmigos(const char *art, int n) {
  for (int i = 0; i < n; i++) {
    char url[512], id[32];
    snprintf(id, sizeof id, "nuvio:%d", i);
    if (i < 2) snprintf(url, sizeof url, "%s/%s.png", art, i ? "A10" : "A30");
    else snprintf(url, sizeof url, "%s/amigo-%d.png", art, (i - 2) % 7);
    FILE *f = fopen(url, "rb");
    if (f) { fclose(f); juntosui_shot_amigo(i, id, url); }
  }
}
int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS"), *art = getenv("PLATEIA_ART"), *amigos[] = { "Rafa", "Bia", "Caio", "Gustavo", "Duda" };
  char aj[700]; FILE *f; int i;
  JsPlayer jp = { .pos = posDe, .tocando = um, .pronto = um, .bufferando_ms = zero, .duracao = durDe, .pausar = nadaI, .buscar = nadaD, .velocidade = nadaI };
  static JsSala s; JsMsg mm;
  base = argc > 1 ? argv[1] : "/tmp";
  setvbuf(stdout, NULL, _IONBF, 0);
  if (!dir || !art) return 2;
  if (snprintf(aj, sizeof aj, "%s/quadros.rgba", dir) >= (int)sizeof aj) return 2;
  quadrosBrutos = fopen(aj, "w+b");
  if (!quadrosBrutos) { perror(aj); return 2; }
  snprintf(aj, sizeof aj, "%s/ajustes.txt", dir);
  f = fopen(aj, "w"); fprintf(f, "idioma 0\nescalaTextoLocal 2\n"); if (getenv("PLATEIA_TEMA")) fprintf(f, "selected_theme %s\n", getenv("PLATEIA_TEMA")); fclose(f);
  if (getenv("PLATEIA_TEMA")) { snprintf(aj, sizeof aj, "%s/aparencia-20.txt", dir); f = fopen(aj, "w"); fprintf(f, "1\n"); fclose(f); dados_iniciar(dir); }
  ajustes_dir(dir); dados_iniciar("deploy/app");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
  win = SDL_CreateWindow("plateia", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win));
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar()); gfx_snap_iniciar(1920, 1080);
  assert(txt_iniciar("deploy/app", 1)); txt_definir_fonte_interface(TXT_FAMILIA_INTER);
  badges_carregar("deploy/app/art"); tex_iniciar(64); gfx_icones_dir("deploy/app/art"); juntosui_arte("deploy/app/art");
  ajustes_definir_vidro(argc > 2 ? 0 : 1);
  snprintf(arte, sizeof arte, "%s/fundo.jpg", art); juntosui_shot_arte(arte);
  jsm_iniciar(&motor, "nuvio:h", "mac", "", 'A', &jp, envia, NULL);
  jsp_ler(SALA, &mm, &s); F(s.chatTv == 1);
  for (i = 0; i < 3; i++) { char n[8]; snprintf(n, sizeof n, "%s", s.m[i].av); snprintf(s.m[i].av, sizeof s.m[i].av, "%s/%s.png", art, n); }
  static CatItem titulo = { .imdb = "tt11280740", .tipo = "series", .titulo = "Severance",
    .genero = "Drama · Mistério", .meta = "2022–2025 · 2 temporadas", .temporada = 2,
    .episodio = 4, .nomeEpisodio = "Vale da aflição", .restanteMin = 27, .progresso = 51 };
  snprintf(titulo.logo, sizeof titulo.logo, "%s/logo.png", art);
  f = fopen(titulo.logo, "rb");
  if (f) fclose(f); else titulo.logo[0] = 0;
  snprintf(titulo.poster, sizeof titulo.poster, "%s", arte);
  snprintf(titulo.backdrop, sizeof titulo.backdrop, "%s", arte);
  snprintf(s.poster, sizeof s.poster, "%s", arte);
  cat_definir(&titulo, 1);
  static const CatEp episodios[] = {{.temporada=2, .episodio=4}, {.temporada=2, .episodio=5}};
  cat_definir_episodios(0, episodios, 2);
  motor.sala = s; motor.temSala = 1; motor.conectado = 1; temMotor = 1; fase = JF_DENTRO;
  snprintf(codigo, sizeof codigo, "K7M2QX"); snprintf(tituloSala, sizeof tituloSala, "Severance");
  juntosui_shot_folha(0, amigos, 5); fotosAmigos(art, 5); juntosui_shot_camada(0, 0);
  juntosui_shot_hora("21:33");
  /* Entrada pelo hero do Cinema B, antes de a sala ocupar a pagina. */
  DetHeroDados hero = { .titulo = titulo.titulo, .meta = "Drama · Mistério · 2022–2025 · 2 temporadas",
    .tmdb = "8,4", .primario = "Continuar T2:E4", .progresso = "T2:E4 · Vale da aflição",
    .progressoDir = "27 min restantes", .progressoPct = .51f, .vitrine = 1,
    .sinopse = "Mark lidera uma equipe de funcionários de escritório cujas memórias foram divididas cirurgicamente entre a vida no trabalho e a vida pessoal.",
    .focoEtiqueta = DET_HERO_JUNTOS };
  for (i = 0; i < DET_HERO_N; i++) hero.tem[i] = i != DET_HERO_TRAILER; // titulo de teste sem trailer
  juntosui_shot_tmdb(hero.tmdb);
  hero.etiqueta[DET_HERO_JUNTOS] = "Assistir Juntos";
  hero.foco[DET_HERO_JUNTOS] = 1;
  for (i = 0; i < 40; i++) {
    if (i == 25) esperarTexturas();
    txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); tex_bombear(3);
    glClear(GL_COLOR_BUFFER_BIT);
    GLuint t = tex_obter_hero(arte);
    if (t) { dethero_fundo(t, tex_aspecto(arte), 1); dethero_veus(1); }
    if (titulo.logo[0]) {
      hero.logo = tex_obter_logo_larg_qualquer(titulo.logo, 640);
      hero.logoAspecto = tex_aspecto(titulo.logo);
    }
    dethero_desenhar(&hero, 1, NULL);
    juntosui_desenhar_relogio(1850, 43, 1);
    if (i == 39) { F(t != 0); captura("01-titulo"); }
    SDL_GL_SwapWindow(win); SDL_Delay(15);
  }
  if (getenv("PLATEIA_SO_TITULO")) { gravaTudo(); return falhas != 0; }
  motor.sala.n = 2;
  juntosui_sala_abriu(); seq("abre", 9, 2); quadros(50); captura("02-sala"); if (getenv("PLATEIA_TEMA")) { gravaTudo(); return 0; }     // so as cores
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RIGHT; juntosui_evento_sdl(&e); } seq("foco", 9, 2); quadros(25); captura("03-sala-convidar-foco"); F(juntosui_shot_foco_atual() == 1);
  tecla(SDLK_DOWN); F(juntosui_shot_foco_atual() == 1);     // as pessoas nao recebem foco
  captura("04a-barra-repouso");
  tecla(SDLK_UP); tecla(SDLK_RIGHT); quadros(20); captura("04b-barra-foco");
  tecla(SDLK_RETURN); F(strstr(ult(), "reacao") != NULL);
  motor.sala.m[0].celOn = 1; quadros(5);
  for (i = 0; i < 8; i++) tecla(SDLK_RIGHT); tecla(SDLK_RETURN); quadros(60); captura("04c-teclado");
  { const char *q = "Ja estou indo"; SDL_Event e = {0}; e.type = SDL_TEXTINPUT; for (; *q; q++) { e.text.text[0] = *q; e.text.text[1] = 0; juntosui_evento_sdl(&e); quadros(1); } }
  quadros(10); captura("04d-texto");
  for (i = 0; i < 5; i++) tecla(SDLK_DOWN); for (i = 0; i < 3; i++) tecla(SDLK_RIGHT);
  tecla(SDLK_RETURN); quadros(30); captura("04d2-enviado"); F(strstr(ult(), "Ja estou indo") != NULL); F(!teclado_aberto()); motor.sala.m[0].celOn = 0;
  tecla(SDLK_UP); for (i = 0; i < 8; i++) tecla(SDLK_RIGHT); tecla(SDLK_RETURN); quadros(60);
  tecla(SDLK_UP); tecla(SDLK_RIGHT); quadros(20); captura("04d3-frases"); tecla(SDLK_RETURN); quadros(30); F(strstr(ult(), "ja_volto") != NULL); F(!teclado_aberto());
  tecla(SDLK_DOWN); quadros(10);
  tecla(SDLK_s); quadros(30); captura("04e-botao-ilha"); tecla(SDLK_s); quadros(30);
  motor.sala.m[0].celOn = 1; quadros(40); captura("04f-celular"); quadros(260); captura("04g-pilula-celular"); motor.sala.m[0].celOn = 0; quadros(10);
  motor.sala.n = 3;
  for (i = 0; i < 3; i++) snprintf(motor.sala.m[i].st, sizeof motor.sala.m[i].st, "pronto");
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_LEFT; juntosui_evento_sdl(&e); } seq("acende", 12, 5); quadros(50); captura("06-sala-prontos");
  evento_(JSV_REACAO, "nuvio:1", "desconhecida", NULL);
  jsm_definir_infantil(&motor, 1);
  evento_(JSV_CHAT, "nuvio:0", NULL, "Texto oculto");
  evento_(JSV_FRASE, "nuvio:0", "volta_10s", NULL);
  evento_(JSV_DIGITANDO, "nuvio:0", NULL, NULL);
  F(juntosui_shot_conversa_n() == 0);
  jsm_definir_infantil(&motor, 0);
  // a conversa na espera: fica, quebra linha, e so a reacao passa
  evento_(JSV_CHAT, "nuvio:0", NULL, "Cheguei! Só um minuto que a pipoca está quase"); quadros(20);
  evento_(JSV_CHAT, "nuvio:1", NULL, "Eu também"); quadros(10); evento_(JSV_REACAO, "nuvio:1", "festa", NULL); quadros(10);
  evento_(JSV_CHAT, "nuvio:h", NULL, "Sem pressa"); quadros(10);
  evento_(JSV_CHAT, "nuvio:0", NULL, "Alguém lembra onde parou? Eu lembro que o Mark tinha acabado de descobrir uma coisa sobre a Lumon e o episódio terminou bem na hora em que ele ia contar para a Helly");
  evento_(JSV_DIGITANDO, "nuvio:1", NULL, NULL); quadros(50); captura("06b-conversa-espera");
  evento_(JSV_CHAT, "nuvio:1", NULL, "Foi no elevador"); quadros(420); captura("06c-conversa-fica"); F(juntosui_shot_conversa_n() == 5);
  // convidar: celular pareado e QR
  juntosui_shot_qr_estado(2, "Henrique"); tecla(SDLK_RIGHT); quadros(20); { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; juntosui_evento_sdl(&e); e.type = SDL_KEYUP; juntosui_evento_sdl(&e); } seq("convite", 12, 2); quadros(75);
  captura("08-convite-celular"); i = juntosui_shot_foco_conv_atual(); F(i == 2);     // Rafa e Bia ja estao: comeca no Caio
  tecla(SDLK_RIGHT); F(juntosui_shot_foco_conv_atual() == 3); tecla(SDLK_RIGHT); quadros(30); captura("09-convite-rola");
  tecla(SDLK_DOWN); F(juntosui_shot_foco_conv_atual() == -3); tecla(SDLK_RIGHT); F(juntosui_shot_foco_conv_atual() == -1); tecla(SDLK_UP); F(juntosui_shot_foco_conv_atual() >= 0);
  // a lista com busca: 24 amigos, filtro sem acento, teclas
  { static const char *M[24] = { "Rafa", "Bia", "Caio", "Gustavo", "Duda", "Érica", "Marcos Vinícius", "Ana Clara", "Leandro", "Júlia", "Tati", "Otávio",
      "Pedro H.", "Sofia", "Nando", "Lívia", "Dragon", "mures", "Macaba", "Zeca", "Helô", "Igor", "Yasmin", "Beto" }; int j;
    juntosui_shot_amigos(M, 24); fotosAmigos(art, 24); quadros(10);
    for (j = 0; j < 20; j++) tecla(SDLK_RIGHT); F(juntosui_shot_foco_conv_atual() == 7);
    tecla(SDLK_DOWN); quadros(20); captura("09c-convite-buscar"); F(juntosui_shot_foco_conv_atual() == -3);
    { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; juntosui_evento_sdl(&e); e.type = SDL_KEYUP; juntosui_evento_sdl(&e); }
    seq("lista", 9, 2); quadros(50); captura("09d-lista"); F(juntosui_digitando() == 1);
    for (j = 0; j < 12; j++) tecla(SDLK_DOWN); quadros(30); captura("09e-lista-rola");
    { const char *q = "erica"; SDL_Event e = {0}; e.type = SDL_TEXTINPUT; for (; *q; q++) { e.text.text[0] = *q; e.text.text[1] = 0; F(juntosui_evento_sdl(&e) == 1); quadros(2); } }
    quadros(30); captura("09f-lista-filtro"); F(juntosui_shot_lista_n() == 1);
    for (j = 0; j < 5; j++) tecla(SDLK_BACKSPACE); F(juntosui_shot_lista_n() == 24);
    { SDL_Event e = {0}; e.type = SDL_TEXTINPUT; snprintf(e.text.text, sizeof e.text.text, "xq"); juntosui_evento_sdl(&e); } quadros(20); captura("09g-lista-vazia"); F(juntosui_shot_lista_n() == 0);
    tecla(SDLK_ESCAPE); F(juntosui_shot_lista_n() == 24 && juntosui_digitando()); tecla(SDLK_ESCAPE); quadros(30); F(!juntosui_digitando() && juntosui_aberta() && juntosui_shot_foco_conv_atual() == -3); captura("09h-volta");
    juntosui_shot_amigos((const char *const *)amigos, 5); fotosAmigos(art, 5); tecla(SDLK_UP); quadros(20); }
  // convite que o servidor recusa: a pessoa volta a poder ser chamada
  snprintf(salaId, sizeof salaId, "0123456789abcdef0123456789abcdef"); tecla(SDLK_RETURN); juntosui_erro("convite"); quadros(6); captura("09b-convite-falhou");
  snprintf(urlCelular, sizeof urlCelular, "https://fixture.invalid/juntos/K7M2QX");
  urlCelularEm = agoraPasso;
  juntosui_shot_qr_estado(0, NULL); quadros(30); captura("10a-qr-com-busca");
  juntosui_shot_amigos((const char *const *)amigos, 3); fotosAmigos(art, 3);
  quadros(30); F(juntosui_shot_conv_scroll() == 0); captura("10-convite-qr");
  juntosui_shot_amigos((const char *const *)amigos, 5); fotosAmigos(art, 5);
  // O celular le o QR. Ao desconectar, a TV solicita um novo bilhete.
  { JsSala z; static const char *M1 = "{\"t\":\"membro\",\"id\":\"nuvio:h\",\"nome\":\"Henrique\",\"st\":\"pronto\",\"anf\":true,\"on\":true,\"cel\":true,\"celOn\":%s}"; char j[300]; char av[256]; (void)z;
    snprintf(av, sizeof av, "%s", motor.sala.m[0].av);
    snprintf(j, sizeof j, M1, "true"); jsm_receber(&motor, j, SDL_GetTicks64()); snprintf(motor.sala.m[0].av, sizeof motor.sala.m[0].av, "%s", av);
    F(motor.sala.m[0].celOn == 1); seq("cel", 12, 3); quadros(60); captura("10b-celular-conectado");
    tecla(SDLK_ESCAPE); quadros(30); tecla(SDLK_RETURN); quadros(60); captura("10c-reabre-conectado");
    snprintf(j, sizeof j, M1, "false"); nEnv = 0; jsm_receber(&motor, j, SDL_GetTicks64()); snprintf(motor.sala.m[0].av, sizeof motor.sala.m[0].av, "%s", av);
    quadros(60); captura("10d-celular-piscou"); F(strstr(ult(), "celular") != NULL);
    snprintf(urlCelular, sizeof urlCelular, "https://fixture.invalid/juntos/renovado");
    urlCelularEm = agoraPasso; quadros(40); captura("10e-qr-volta"); }
  tecla(SDLK_ESCAPE); quadros(35);
  // ajustes
  tecla(SDLK_RIGHT); tecla(SDLK_RETURN); quadros(45); captura("11-ajustes");
  tecla(SDLK_DOWN); quadros(20); captura("11b-foco");
  juntosui_pediu_fontes(); tecla(SDLK_RETURN); quadros(10); F(juntosui_pediu_fontes() == 1);
  { static Stream fl[6]; static const int alt[6] = { 2160, 2160, 1080, 1080, 720, 720 };
    for (int q = 0; q < 6; q++) { snprintf(fl[q].rotulo, sizeof fl[q].rotulo, "Severance"); snprintf(fl[q].provedor, sizeof fl[q].provedor, "AIOStreams Stable"); snprintf(fl[q].url, sizeof fl[q].url, "https://fixture.invalid/%d.mkv", q); fl[q].altura = alt[q]; fl[q].tamanhoMB = 23000 - q * 3000; snprintf(fl[q].descricao, sizeof fl[q].descricao, "Severance.S02E04.%dp.WEB-DL.DV.HDR10+.DDP5.1.Atmos.H265", alt[q]); }
    stream_definir_alvo(motor.sala.ep); stream_definir_lista(fl, 6); stream_definir_atual(0); stream_folha_abrir();
    for (int q = 0; q < 70; q++) { agoraPasso += 20; txt_novo_quadro(); tex_novo_quadro(); gfx_novo_quadro(); tex_bombear(3); glClear(GL_COLOR_BUFFER_BIT);
      juntosui_atualizar(agoraPasso); stream_folha_atualizar(0.02f, agoraPasso); juntosui_desenhar(agoraPasso); stream_folha_desenhar(agoraPasso); if (q == 69) captura("11c-folha-titulo"); SDL_GL_SwapWindow(win); SDL_Delay(12); }
    { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE; stream_folha_evento(&e); }
    for (int q = 0; q < 40; q++) { agoraPasso += 20; stream_folha_atualizar(0.02f, agoraPasso); }
    stream_definir_lista(NULL, 0); }
  tecla(SDLK_RETURN); tecla(SDLK_DOWN);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); quadros(45); captura("11d-espera");
  tecla(SDLK_RIGHT); quadros(30); captura("11e-espera60"); tecla(SDLK_RETURN); F(strstr(ult(), "espera") != NULL); quadros(50);
  tecla(SDLK_DOWN); tecla(SDLK_RETURN); quadros(45); captura("11f-controle"); tecla(SDLK_ESCAPE); quadros(30); captura("11g-volta"); tecla(SDLK_ESCAPE); quadros(30);
  // contagem
  motor.sala.rel.estado = JSE_TOCANDO;
  juntosui_shot_contagem(3); quadros(12); captura("12-contagem-3"); juntosui_shot_contagem(1); quadros(12); captura("13-contagem-1"); juntosui_shot_contagem(0);
  // o filme comeca direto
  juntosui_shot_player(1); filme = 1;
  motor.sala.rel.estado = JSE_TOCANDO; motor.sala.rel.t0 = jsr_servidor(&motor.rel, (double)SDL_GetTicks64()) - 10; motor.prontoAnterior = 1; motor.playArmado = 0;
  quadros(18); captura("14-entra-em-foco");
  for (i = 0; i < 100 && juntosui_shot_cinema() >= 0; i++) quadros(1);
  F(juntosui_shot_cinema() < 0);
  quadros(58); captura("15-nome-do-episodio"); F(!juntosui_aberta());
  quadros(260);
  for (i = 0; i < motor.sala.n; i++) snprintf(motor.sala.m[i].st, sizeof motor.sala.m[i].st, "tocando");
  // reacoes
  evento_(JSV_REACAO, "nuvio:0", "susto", NULL); quadros(14); evento_(JSV_REACAO, "nuvio:1", "susto", NULL); quadros(20); captura("16-reagem");
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; juntosui_evento_sdl(&e); quadros(40); e.type = SDL_KEYUP; juntosui_evento_sdl(&e); }
  F(juntosui_shot_camada_atual() == 6); quadros(20); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); quadros(15); captura("17-regua");
  for (i = 0; i < 4; i++) tecla(SDLK_RIGHT); quadros(25); captura("18-regua-escrever");
  for (i = 0; i < 3; i++) tecla(SDLK_LEFT); tecla(SDLK_RETURN); F(strstr(ult(), "fogo") != NULL); evento_(JSV_REACAO, "nuvio:h", "fogo", NULL);
  evento_(JSV_DIGITANDO, "nuvio:0", NULL, NULL); quadros(40); captura("19-escrevendo");
  evento_(JSV_CHAT, "nuvio:0", NULL, "Olha a cara do Mark"); seq("msg", 9, 4); quadros(60); captura("20-mensagem");
  // escrever
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; juntosui_evento_sdl(&e); quadros(40); e.type = SDL_KEYUP; juntosui_evento_sdl(&e); }
  for (i = 0; i < 6; i++) tecla(SDLK_RIGHT); { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; juntosui_evento_sdl(&e); e.type = SDL_KEYUP; juntosui_evento_sdl(&e); } seq("escreve", 9, 3); quadros(50); captura("21-escrever"); F(juntosui_shot_camada_atual() == F10_CAM_ESCREVER);
  // digitar na propria Ilha; OK envia; Voltar guarda nada
  { const char *q = "Eu sabia que ele ia desco"; SDL_Event e = {0}; e.type = SDL_TEXTINPUT;
    for (; *q; q++) { e.text.text[0] = *q; e.text.text[1] = 0; F(juntosui_evento_sdl(&e) == 1); quadros(1); } }
  F(strstr(ult(), "digitando") != NULL); quadros(20); captura("21b-escrever-texto");
  tecla(SDLK_BACKSPACE); tecla(SDLK_RETURN); F(strstr(ult(), "\"chat\"") && strstr(ult(), "ia desc\"")); F(!juntosui_aberta());
  evento_(JSV_CHAT, "nuvio:h", NULL, "Eu sabia que ele ia descobrir"); quadros(18);
  evento_(JSV_DIGITANDO, "nuvio:1", NULL, NULL); quadros(32); captura("21c-enviada");
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; juntosui_evento_sdl(&e); quadros(40); e.type = SDL_KEYUP; juntosui_evento_sdl(&e); }
  for (i = 0; i < 6; i++) tecla(SDLK_RIGHT); tecla(SDLK_RETURN); quadros(10);
  for (i = 0; i < 3; i++) tecla(SDLK_RIGHT); tecla(SDLK_RETURN); F(strstr(ult(), "volta_10s") != NULL); evento_(JSV_FRASE, "nuvio:h", "volta_10s", NULL); quadros(50); captura("22-frase-enviada"); F(!juntosui_aberta());
  // pedido
  evento_(JSV_FRASE, "nuvio:0", "volta_10s", NULL); quadros(85);
  F(tex_aspecto("deploy/app/art/icones/aj_rotate-ccw.png") > 0);
  F(tex_aspecto("deploy/app/art/icones/aj_x.png") > 0);
  captura("23-pedido"); F(juntosui_shot_camada_atual() == F10_CAM_VOLTAR);
  tecla(SDLK_RETURN); F(strstr(ult(), "\"seek\"") && strstr(ult(), "2450")); quadros(30);
  // painel
  evento_(JSV_CHAT, "nuvio:1", NULL, "Eu avisei"); quadros(20);
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_PAGEUP; juntosui_evento_sdl(&e); } seq("painel", 9, 3); quadros(60); captura("24-painel"); F(juntosui_shot_camada_atual() == 8);
  tecla(SDLK_RETURN); tecla(SDLK_RIGHT); quadros(20); captura("25-painel-acoes");
  i = nEnv; tecla(SDLK_RETURN); F(nEnv == i); quadros(10); captura("25b-remover-confirma"); tecla(SDLK_RETURN); F(strstr(ult(), "remover") && strstr(ult(), "nuvio:0")); F(!juntosui_aberta());
  { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_PAGEUP; juntosui_evento_sdl(&e); } quadros(20); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_RETURN); F(strstr(ult(), "anfitriao") && strstr(ult(), "nuvio:1"));
  tecla(SDLK_ESCAPE); quadros(40);
  // resumo
  { static const char *K[] = { "risada", "susto", "coracao", "fogo", "festa" }; static const char *Q[] = { "nuvio:h", "nuvio:0", "nuvio:1" };
    posFalsa = 1620; quadros(2);
    for (i = 0; i < 12; i++) { posFalsa = 1650 + i * 118 + (i * 37) % 60; quadros(1); evento_(JSV_REACAO, Q[(i * 2 + i / 3) % 3], K[(i * 3) % 5], NULL); }
    posFalsa = 3240; quadros(2); }
  temMotor = 0; fase = JF_OCIOSO; juntosui_sala_fechou(); juntosui_shot_player(0); filme = 0;
  F(juntosui_shot_camada_atual() == F10_CAM_RESUMO);
  juntosui_sala_fechou(); F(juntosui_shot_camada_atual() == F10_CAM_RESUMO); quadros(110); captura("26-resumo-luz"); quadros(170); captura("27-resumo");
  tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); F(juntosui_shot_foco_atual() == 2);
  tecla(SDLK_RETURN); quadros(30); F(!juntosui_aberta());
  gravaTudo();
  printf("plateia: %d falha(s)\n", falhas);
  return falhas != 0;
}
