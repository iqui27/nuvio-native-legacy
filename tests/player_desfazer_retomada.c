// DESFAZER A RETOMADA: quem retoma direto tem 8 s para voltar, sem perder o
// ponto salvo; o ponto daqui que outro aparelho substituiu tambem volta. E o
// "Assistir do comeco" das Opcoes guarda o ponto como o da pergunta.
// Inclui a fixture do trailer (pipeline falso, player.c real).
#define main fixture_main
#include "player_visto_trailer.c"
#undef main
#include <stdlib.h>
#include "idioma.h"
#include "streams.h"

void player_shot_ponteiro(int clique);

int nv_base_visto_titulo(const char *imdb, const char *tipo, const int *temporadas,
                         int nt, int visto, int destinos);

static double pontoLocal(const char *chave) {
  ProgRegistro r;
  prog_invalidar();
  return prog_por_chave(chave, &r) ? r.posSeg : -1.0;
}
static double daqui(const char *chave) {
  double p = -1.0;
  prog_invalidar();   // o que sobrevive a reabrir o app
  return prog_anterior(chave, &p, NULL) ? p : -1.0;
}
static void tecla(SDL_Keycode k) { actionKey(SDL_KEYDOWN, k, 0); actionKey(SDL_KEYUP, k, 0); }
static void quadros(int n) { for (int i = 0; i < n; i++) quadro(); }
static void passarMs(int ms) { quadros(ms / QUADRO_MS + 1); }
static int noAr(void) { return player_shot_desfazer(NULL, NULL); }

static void item(const char *id, int pct, const char *meta, const char *tipo) {
  CatItem c = {0};
  strcpy(c.imdb, id); strcpy(c.tipo, tipo); c.progresso = pct;
  if (meta) snprintf(c.meta, sizeof c.meta, "%s", meta);
  cat_definir(&c, 1);
  nTrakt = nVisto = 0; creditos = 0;
}

// "Continuar": a escolha ja foi feita, o filme abre direto no ponto.
static void continuar(const char *id) {
  player_retomar_decidido(id);
  pos = 0;
  player_abrir(0, fonte);
  quadros(20);
}
static void salvo(const char *id, double ponto, double d) {
  assert(prog_gravar_local(id, 0, 0, ponto, d, 1));
  item(id, (int)(ponto * 100 / d), NULL, "movie");
  dur = d;
}

static void ofertaEOk(void) {
  double p, d;
  salvo("tt91000001", 1122, 3600);
  continuar("tt91000001");
  assert(!player_retomar_pergunta_aberta());
  assert(player_shot_desfazer(&p, &d) && fabs(p - 1122) < 2 && d == 0);
  assert(!pausado && fabs(pos - 1122) < 2);
  // O OK segurado nao responde nem pausa.
  actionKey(SDL_KEYDOWN, SDLK_RETURN, 1);
  assert(noAr() && !pausado && pos > 1000);
  tecla(SDLK_RETURN);
  assert(pos == 0 && !pausado && !noAr());
  assert(!strcmp(player_shot_toast_texto(nv_test_ticks()),
                 "Do início. O ponto em 18:42 continua guardado."));
  assert(player_pediu_guarda() && !player_pediu_guarda());
  // Nem o checkpoint nem a saida gravam antes do ponto guardado.
  tocar(60, 1);
  player_shot_checkpoint();
  assert(fabs(pontoLocal("tt91000001") - 1122) < 2);
  player_encerrar();
  assert(fabs(pontoLocal("tt91000001") - 1122) < 2);

  // Depois dos 8 s o OK e o de sempre.
  salvo("tt91000002", 1122, 3600);
  continuar("tt91000002");
  assert(noAr());
  passarMs(8200);
  assert(!noAr());
  tecla(SDLK_RETURN);
  assert(pausado && fabs(pos - 1122) < 2);
  player_encerrar();
  puts("oferta e OK: PASS");
}

static void teclas(void) {
  static const SDL_Keycode K[] = { SDLK_PAUSE, SDLK_RIGHT, SDLK_LEFT, SDLK_DOWN, SDLK_UP };
  for (unsigned i = 0; i < sizeof K / sizeof *K; i++) {
    char id[16];
    snprintf(id, sizeof id, "tt9100001%u", i);
    salvo(id, 1122, 3600);
    continuar(id);
    assert(noAr());
    tecla(K[i]);
    if (K[i] == SDLK_PAUSE) assert(pausado);   // Play/Pause continua pausando
    quadros(3);
    assert(!noAr());
    player_shot_esconder();
    passarMs(1000);
    assert(!noAr());                            // nao volta
    player_encerrar();
  }
  salvo("tt91000019", 1122, 3600);
  continuar("tt91000019");
  assert(noAr());
  tecla(SDLK_ESCAPE);                           // Voltar sai como sempre
  assert(player_quer_sair());
  player_encerrar();
  puts("teclas: PASS");
}

static void semOferta(void) {
  // Ponto abaixo do minimo e titulo concluido.
  salvo("tt91000020", 100, 3600);
  continuar("tt91000020");
  assert(!noAr());
  player_encerrar();
  salvo("tt91000021", 3500, 3600);
  continuar("tt91000021");
  assert(!noAr());
  player_encerrar();
  // Sem "Continuar": a pergunta aparece e, respondida, nao ha oferta.
  salvo("tt91000022", 1122, 3600);
  pos = 0; player_abrir(0, fonte); quadros(5);
  assert(player_retomar_pergunta_aberta() && !noAr());
  player_retomar_pergunta_responder(1);
  quadros(20);
  assert(!noAr());
  player_encerrar();
  // Do inicio (Minha noite, cenas, partes, sala do Juntos).
  salvo("tt91000023", 1122, 3600);
  player_retomar_decidido("tt91000023");
  pos = 0; player_abrir(0, NULL); player_do_inicio(); player_definir_fonte(fonte); quadros(20);
  assert(!noAr());
  player_encerrar();
  // Sessao passiva.
  salvo("tt91000024", 1122, 3600);
  player_retomar_decidido("tt91000024");
  player_passivo_armar();
  pos = 0; player_abrir(0, NULL); player_passivo_abrir(0.4); player_definir_fonte(fonte); quadros(20);
  assert(!noAr());
  player_encerrar();
  // Troca de fonte, renovacao de link, volta do fundo: o ponto vem do app.
  salvo("tt91000025", 1122, 3600);
  player_retomar_decidido("tt91000025");
  pos = 0; player_abrir(0, NULL); player_definir_retomada_fonte(1500);
  player_definir_fonte(fonte); quadros(20);
  assert(fabs(pos - 1500) < 2 && !noAr());
  player_encerrar();
  // Fonte mais curta que o ponto: comeca do inicio, sem oferta.
  salvo("tt91000026", 5000, 7200);
  dur = 4000;
  continuar("tt91000026");
  assert(pos < 5 && !noAr());
  player_encerrar();
  // Canal.
  salvo("tt91000027", 1122, 3600);
  item("tt91000027", 31, NULL, "tv");
  continuar("tt91000027");
  assert(!noAr());
  player_encerrar();
  // Partes e Assistir juntos: a mesma regra da pergunta.
  assert(player_regra_perguntar_retomar(1122, 3600, 31, 90, 0, 0, 0, 0));
  assert(!player_regra_perguntar_retomar(1122, 3600, 31, 90, 0, 0, 1, 0));
  assert(!player_regra_perguntar_retomar(1122, 3600, 31, 90, 0, 0, 0, 1));
  puts("exclusoes: PASS");
}

static void umaVez(void) {
  // Fonte que muda no meio da sessao nao oferece de novo.
  salvo("tt91000030", 1122, 3600);
  continuar("tt91000030");
  assert(noAr());
  player_voltar_a_esperar();
  assert(!noAr());
  pos = 0; player_definir_fonte(fonte); quadros(20);
  assert(!noAr());
  player_encerrar();
  puts("uma vez por abertura: PASS");
}

static void prioridade(void) {
  // Aviso de duracao ja no ar: a oferta nao entra, nem depois dele.
  salvo("tt91000040", 1122, 3600);
  item("tt91000040", 31, "2 h 30 min", "movie");
  continuar("tt91000040");
  assert(player_aviso_duracao_ativo() && !noAr());
  passarMs(13000);
  assert(!noAr());
  player_encerrar();
  // Aviso de falha chega com a oferta no ar: ela cede e nao volta.
  salvo("tt91000041", 1122, 3600);
  continuar("tt91000041");
  assert(noAr());
  player_toast_ex("falha", 2000, "aj_triangle-alert", PLR_TOM_FALHA);
  quadros(2);
  assert(!noAr());
  passarMs(2500);
  assert(!noAr());
  tecla(SDLK_RETURN);
  assert(pausado && pos > 1000);
  player_encerrar();
  // Falha antes de a oferta entrar: ela nao aparece quando o aviso vence.
  salvo("tt91000042", 1122, 3600);
  player_retomar_decidido("tt91000042");
  pos = 0; player_abrir(0, NULL); player_definir_fonte(fonte);
  player_toast_ex("falha", 2000, "aj_triangle-alert", PLR_TOM_FALHA);
  quadros(20);
  assert(!noAr());
  passarMs(2500);
  assert(!noAr());
  player_encerrar();
  puts("prioridade dos avisos: PASS");
}

// Um pull com a posicao de outro aparelho.
static void deFora(const char *id, double ponto, double d) {
  ProgRegistro r = {0};
  snprintf(r.contentId, sizeof r.contentId, "%s", id);
  strcpy(r.tipo, "movie");
  r.posSeg = ponto; r.durSeg = d; r.lastWatchedMs = prog_agora_ms() + 60000;
  assert(prog_aplicar_remoto(&r));
}
static void daTv(const char *id, double ponto, double d) {
  const char *chave = id;
  assert(prog_gravar_local(id, 0, 0, ponto, d, 1));
  prog_marcar_empurrados(&chave, 1);
}

static void guardar(void) {
  daTv("tt91000050", 1122, 3600);
  assert(daqui("tt91000050") < 0);
  deFora("tt91000050", 2470, 3600);
  assert(daqui("tt91000050") == 1122);
  // Outro pull por cima do que ja veio de fora: o daqui continua.
  { ProgRegistro r; assert(prog_por_chave("tt91000050", &r));
    r.posSeg = 2800; r.lastWatchedMs += 1000; assert(prog_aplicar_remoto(&r)); }
  assert(daqui("tt91000050") == 1122);
  // Outro perfil nao ve.
  perfis_definir_ativo(2); prog_invalidar();
  assert(daqui("tt91000050") < 0);
  perfis_definir_ativo(1); prog_invalidar();
  // Progresso daqui, mais novo, limpa.
  assert(prog_gravar_local("tt91000050", 0, 0, 2900, 3600, 1));
  assert(daqui("tt91000050") < 0);
  // Diferenca pequena, ponto curto e pull concluido nao guardam.
  daTv("tt91000051", 1000, 3600); deFora("tt91000051", 1050, 3600);
  assert(daqui("tt91000051") < 0);
  daTv("tt91000052", 110, 3600); deFora("tt91000052", 2000, 3600);
  assert(daqui("tt91000052") < 0);
  daTv("tt91000053", 1000, 3600); deFora("tt91000053", 3500, 3600);
  assert(daqui("tt91000053") < 0);
  // Retirado, ocultado, marcado e removido limpam.
  daTv("tt91000054", 1000, 3600); deFora("tt91000054", 2000, 3600);
  prog_marcar_removido("tt91000054");
  assert(daqui("tt91000054") < 0);
  daTv("tt91000055", 1000, 3600); deFora("tt91000055", 2000, 3600);
  prog_ocultar_continuar("tt91000055");
  assert(daqui("tt91000055") < 0);
  daTv("tt91000056", 1000, 3600); deFora("tt91000056", 2000, 3600);
  prog_remover("tt91000056");
  assert(daqui("tt91000056") < 0);
  daTv("tt91000057", 1000, 3600); deFora("tt91000057", 2000, 3600);
  nv_base_visto_titulo("tt91000057", "movie", NULL, 0, 1, 0);
  assert(daqui("tt91000057") < 0);
  // Arquivo corrompido: ignorado.
  assert(dados_gravar("retomaanterior.txt", "lixo\n1\tx\tnan\t3\t4\n\n"));
  assert(daqui("tt91000057") < 0);
  // Logout apaga.
  daTv("tt91000058", 1000, 3600); deFora("tt91000058", 2000, 3600);
  prog_esquecer_tudo();
  assert(!dados_ler("retomaanterior.txt"));
  puts("ponto daqui guardado e limpo: PASS");
}

static void outroAparelho(void) {
  double p, d;
  daTv("tt91000060", 1122, 3600);
  deFora("tt91000060", 2470, 3600);
  item("tt91000060", (int)(2470 * 100 / 3600), NULL, "movie");
  dur = 3600;
  prog_invalidar();
  continuar("tt91000060");
  assert(player_shot_desfazer(&p, &d) && fabs(p - 2470) < 2 && fabs(d - 1122) < 2);
  tecla(SDLK_RETURN);
  assert(fabs(pos - 1122) < 2 && !pausado);
  assert(!strcmp(player_shot_toast_texto(nv_test_ticks()),
                 "Em 18:42. O ponto em 41:10 continua guardado."));
  assert(daqui("tt91000060") < 0);
  tocar(60, 1);
  player_shot_checkpoint();
  assert(fabs(pontoLocal("tt91000060") - 2470) < 2);
  player_encerrar();
  assert(fabs(pontoLocal("tt91000060") - 2470) < 2);
  puts("outro aparelho: PASS");
}

static void doComecoPelasOpcoes(void) {
  int tv = player_osd_novo();
  player_shot_estado(nv_test_ticks(), pos, dur, 1, 0, tv, 0);
  for (int i = 0; i < 3; i++) tecla(!tv ? SDLK_RIGHT : i == 0 ? SDLK_DOWN : SDLK_LEFT);
  tecla(SDLK_RETURN);
  quadros(30);
  assert(player_opcoes_aberta());
  tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  assert(pos == 0 && player_pediu_guarda());
}

static void assistirDoComeco(void) {
  salvo("tt91000070", 1122, 3600);
  assert(ajustes_shot_valor("plrBotoesLadoLocal", 0));
  sessao("tt91000070", 31, 3600);
  tocar(5, 1);
  doComecoPelasOpcoes();
  tocar(60, 1);
  player_shot_checkpoint();
  assert(pontoLocal("tt91000070") >= 1120);
  player_encerrar();
  assert(pontoLocal("tt91000070") >= 1120);
  puts("assistir do comeco: PASS");
}

// Retomou em 31%, andou ate 67% com checkpoint: o ponto a guardar e o de agora,
// nao o da abertura (o item e uma copia congelada).
static void assistirDoComecoAdiante(void) {
  salvo("tt91000071", 1122, 3600);
  sessao("tt91000071", 31, 3600);
  tocar(5, 1);
  pos = 2400; tocar(5, 1);
  player_shot_checkpoint();
  double salvoEm = pontoLocal("tt91000071");
  assert(salvoEm >= 2400);
  doComecoPelasOpcoes();
  tocar(5, 1);
  pos = 1300; tocar(5, 1);
  player_shot_checkpoint();
  assert(pontoLocal("tt91000071") == salvoEm);
  player_encerrar();
  assert(pontoLocal("tt91000071") == salvoEm);
  puts("assistir do comeco adiante: PASS");
}

// Marcar um episodio nao apaga o ponto guardado dos outros.
static void marcarEpisodio(void) {
  ProgRegistro r = {0};
  assert(prog_gravar_local("tt91000080", 1, 2, 1122, 3600, 1));
  { char chave[48]; const char *c = chave; prog_chave(chave, sizeof chave, "tt91000080", 1, 2);
    prog_marcar_empurrados(&c, 1);
    assert(prog_por_chave(chave, &r));
    r.posSeg = 2470; r.lastWatchedMs = prog_agora_ms() + 60000;
    assert(prog_aplicar_remoto(&r));
    assert(daqui(chave) == 1122);
    VistoPar outro = {1, 1}, este = {1, 2};
    unsigned char tem = 0;
    visto_episodios_item(-1, "tt91000080", "series", &outro, 1, 1, 0);
    visto_episodios_item_simkl(-1, "tt91000080", "series", &outro, &tem, 1, 1, 0);
    assert(daqui(chave) == 1122);
    visto_episodios_item(-1, "tt91000080", "series", &este, 1, 1, 0);
    assert(daqui(chave) < 0); }
  puts("marcar um episodio: PASS");
}

// Magic Remote: levar o cursor ate o botao nao derruba a oferta.
static void cursor(void) {
  salvo("tt91000090", 1122, 3600);
  continuar("tt91000090");
  assert(noAr());
  player_shot_ponteiro(0);
  quadros(3);
  assert(noAr());
  player_shot_ponteiro(1);
  assert(pos == 0 && !noAr());
  player_encerrar();
  puts("cursor: PASS");
}

int main(void) {
  assert(SDL_Init(SDL_INIT_TIMER) == 0); dados_iniciar(""); ling_local_legenda("none");
  ticks = 1;
  assert(ajustes_shot_valor("idioma", IDIOMA_PT + 1));
  setvbuf(stdout, NULL, _IONBF, 0);
  assistirDoComeco();
  assistirDoComecoAdiante();
  marcarEpisodio();
  cursor();
  ofertaEOk();
  teclas();
  semOferta();
  umaVez();
  prioridade();
  guardar();
  outroAparelho();
  puts("desfazer retomada: PASS");
  return 0;
}
