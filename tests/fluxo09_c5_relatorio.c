#include "ajustes.h"
#include "avisos.h"
#include "dados.h"
#include "farolconsent.h"
#include "farolconsentui.h"
#include "farolenvioui.h"
#include "faroltexto.h"
#include "idioma.h"
#include "gpunivel.h"
#include "idiomacod.h"
#include "layout.h"
#include "perfis.h"
#include "player.h"
#include <time.h>
#include "nv_tokens.h"
#include "resolver.h"
#include "resolverregra.h"
#include "fluxo00_shot_common.h"
#include <stdatomic.h>

extern void ajustes_teste_tema(int tema, int vidro);

static atomic_int offline, conta = 1, pedidos_log;
static int idioma = IDIOMA_PT, reduzidas, vidro;
static char fundo[1024];
static Fluxo00Shot shot;
static const char *destino, *base;
static const char qr_inerte[] = "http://192.0.2.1";

/* O transporte real recebe apenas credenciais sintéticas. A sessão de log é isolada. */
int avisos_registro_cabecalhos(const char **cab, char *aut, size_t nAut,
                                    char *via, size_t nVia, char *chave, size_t nChave) {
  (void)chave;
  (void)nChave;
  if (!atomic_load(&conta)) return 0;
  snprintf(aut, nAut, "Authorization: Bearer tok-farol-18");
  snprintf(via, nVia, "X-Nuvio-Auth: nuvio");
  cab[0] = aut;
  cab[1] = via;
  cab[2] = "Content-Type: application/json";
  cab[3] = NULL;
  return 1;
}

void avisos_enviar_registro_atual(void) { atomic_fetch_add(&pedidos_log, 1); }
int rede_saude_offline(void) { return atomic_load(&offline); }
int __wrap_ajustes_animacoes_reduzidas(void) { return reduzidas; }
int __wrap_ajustes_idioma(void) { return idioma; }

const char *__real_i18n(const char *s);
const char *__wrap_i18n(const char *s) {
  /* Os novos textos entram separadamente na integração. O catálogo real
   * continua a traduzir todas as chaves existentes, incluindo FT_GOSTO_VAI_*. */
  static const struct { const char *pt, *en, *es; } textos[] = {
#include "fluxo09_c5_idioma.h"
    { NULL, NULL, NULL }
  };
  if (s && (idioma == IDIOMA_EN || idioma == IDIOMA_ES)) {
    for (int i = 0; textos[i].pt; i++)
      if (strcmp(s, textos[i].pt) == 0) return idioma == IDIOMA_EN ? textos[i].en : textos[i].es;
  }
  return __real_i18n(s);
}
const ContaPerfil *__wrap_perfis_item_ativo(void) {
  static const ContaPerfil alex = { .nome = "Alex", .corHex = "#2B204F" };
  return &alex;
}
int __wrap_player_ultimo_titulo(CatItem *item, int *temporada, int *episodio) {
  if (item) {
    memset(item, 0, sizeof *item);
    snprintf(item->titulo, sizeof item->titulo, "Dune: Part Two");
  }
  if (temporada) *temporada = 0;
  if (episodio) *episodio = 0;
  return 1;
}

time_t __wrap_time(time_t *resultado) {
  const time_t fixo = 1797197580; /* 13/12/2026 21:33 UTC */
  if (resultado) *resultado = fixo;
  return fixo;
}

static void tecla(void (*evento)(const SDL_Event *), SDL_Keycode codigo, int repetida) {
  SDL_Event e = { .type = SDL_KEYDOWN };
  e.key.keysym.sym = codigo;
  e.key.repeat = repetida;
  evento(&e);
}

static void capturar(const char *nome, void (*desenhar)(float, float, float)) {
  char arq[1024];
  assert(snprintf(arq, sizeof arq, "%s/%s-%s.png", destino, nome, vidro ? "G" : "S") < (int)sizeof arq);
  for (int quadro = 0; quadro < 12; quadro++) {
    glClearColor(0.036f, 0.041f, 0.058f, 1.0f);
    fluxo00_shot_quadro(shot, (Uint32)quadro * 16);
    GLuint tex = tex_obter_larg(fundo, SHOT_W);
    assert(tex);
    gfx_rect((GfxRect){ 0, 0, SHOT_W, SHOT_H }, tex, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1);
    gfx_modal_blur_invalidar();
    desenhar(0, 0, 1);
    if (!vidro) assert(!gfx_modal_blur_passadas);
  }
  fluxo00_shot_png(shot, arq);
  printf("%s 1920x1080\n", nome);
}

static void passo(float segundos) {
  farolenvioui_passo(segundos, NULL, NULL, NULL, NULL, NULL);
}

#ifndef FLUXO09_BASELINE
static void aguardar(FarolEnvioUiTela tela) {
  for (int i = 0; i < 500 && farolenvioui_tela() == FEUI_ENVIANDO; i++) {
    SDL_Delay(5);
    passo(0);
  }
  if (farolenvioui_tela() != tela) {
    FarolEnvioInfo info;
    farolenvio_info(&info);
    fprintf(stderr, "esperado=%d tela=%d estado=%d motivo=%d http=%d\n",
            tela, farolenvioui_tela(), info.estado, info.motivo, info.http);
  }
  assert(farolenvioui_tela() == tela);
}

#endif

static void abrir(const char *rota) {
  char url[256];
  farolenvio_teste_esquecer();
  farolenvioui_esquecer();
  dados_apagar(FAROLENVIO_PENDENTE_ARQ);
  dados_apagar(FAROLENVIO_ENVIADOS_ARQ);
  assert(snprintf(url, sizeof url, "%s/%s", base, rota) < (int)sizeof url);
#ifdef FLUXO09_BASELINE
  farolenvio_definir_url(url);
  farolenvioui_definir_url(qr_inerte);
#else
  farolenvioui_definir_url(url);
  farolenvioui_definir_url_qr(qr_inerte);
#endif
  farolenvioui_abrir(RES_S_TRAVA, RESOLVER_FASE_SINTOMA, 0, NULL, NULL, NULL, "7K2Q4M");
  passo(1);
  assert(farolenvioui_tela() == FEUI_TELA4_CONFIRMA);
#ifdef FLUXO09_BASELINE
  assert(farolenvioui_foco() == FEUI_B_MANDAR);
#else
  assert(farolenvioui_foco() == FEUI_B_AGORA_NAO);
#endif
  assert(!farolenvioui_incluir_log());
}

#ifndef FLUXO09_BASELINE
static void mandar(void) {
  tecla(farolenvioui_evento, SDLK_RIGHT, 0);
  assert(farolenvioui_foco() == FEUI_B_MANDAR);
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  assert(farolenvioui_tela() == FEUI_ENVIANDO);
}
#endif

static void provar_switch(void) {
  abrir("ok");
  tecla(farolenvioui_evento, SDLK_UP, 0);
  assert(farolenvioui_foco() == FEUI_B_TOGGLE_LOG);
#ifdef FLUXO09_BASELINE
  capturar("B17-antes-off", farolenvioui_desenhar);
#else
  capturar("B17-depois-off", farolenvioui_desenhar);
#endif
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  assert(farolenvioui_incluir_log());
#ifndef FLUXO09_BASELINE
  tecla(farolenvioui_evento, SDLK_RETURN, 1);
  assert(farolenvioui_incluir_log());
#endif
  passo(1);
#ifdef FLUXO09_BASELINE
  capturar("B17-antes-on", farolenvioui_desenhar);
#else
  capturar("B17-depois-on", farolenvioui_desenhar);
#endif
  tecla(farolenvioui_evento, SDLK_ESCAPE, 0);
  assert(farolenvioui_tela() == FEUI_FECHADO);
  abrir("ok");
  assert(!farolenvioui_incluir_log());
  assert(atomic_load(&pedidos_log) == 0);
}

#ifndef FLUXO09_BASELINE
static void provar_consentimento(void) {
  static const struct { int id; const char *nome; } idiomas[] = {
    { IDIOMA_PT, "P2c-pt" }, { IDIOMA_EN, "P2c-en" }, { IDIOMA_ES, "P2c-es" },
  };
  reduzidas = 1;
  farolconsent_teste_zera();
  for (size_t i = 0; i < sizeof idiomas / sizeof idiomas[0]; i++) {
    idioma = idiomas[i].id;
    size_t n;
    const char *const *vai = farolconsent_vai_junto(&n);
    if (idioma != IDIOMA_PT) {
      for (size_t j = 0; j < n; j++) assert(strcmp(i18n(vai[j]), vai[j]));
    }
    farolconsentui_abrir();
    assert(farolconsentui_foco() == FCUI_B_AGORA_NAO);
    if (idioma == IDIOMA_PT) capturar("P2a-pt", farolconsentui_desenhar);
    tecla(farolconsentui_evento, SDLK_RIGHT, 0);
    assert(farolconsentui_foco() == FCUI_B_OPCOES);
    tecla(farolconsentui_evento, SDLK_RETURN, 0);
    assert(farolconsentui_foco() == FCUI_B_AGORA_NAO);
    capturar(idiomas[i].nome, farolconsentui_desenhar);
    tecla(farolconsentui_evento, SDLK_UP, 0);
    assert(farolconsentui_foco() == FCUI_B_VAITOCAR);
    int anterior = farolconsentui_vaitocar_pendente();
    tecla(farolconsentui_evento, SDLK_UP, 0);
    assert(farolconsentui_foco() == FCUI_B_PERMITIR);
    if (idioma == IDIOMA_PT) capturar("P2d-pt", farolconsentui_desenhar);
    tecla(farolconsentui_evento, SDLK_DOWN, 0);
    tecla(farolconsentui_evento, SDLK_RETURN, 0);
    assert(farolconsentui_vaitocar_pendente() != anterior);
    assert(farolconsent_estado() == FAROL_CONSENT_NAO_PERGUNTADO);
    tecla(farolconsentui_evento, SDLK_ESCAPE, 0);
    assert(farolconsentui_foco() == FCUI_B_OPCOES);
    assert(farolconsentui_vaitocar_pendente() == anterior);
    tecla(farolconsentui_evento, SDLK_LEFT, 0);
    tecla(farolconsentui_evento, SDLK_RETURN, 0);
    assert(!farolconsentui_aberto());
    assert(farolconsent_estado() == FAROL_CONSENT_NAO_PERGUNTADO);
  }
  idioma = IDIOMA_PT;
  int compAnterior = ajustes_vaitocar();
  farolconsentui_abrir();
  tecla(farolconsentui_evento, SDLK_RIGHT, 0);
  tecla(farolconsentui_evento, SDLK_RETURN, 0);
  tecla(farolconsentui_evento, SDLK_UP, 0);
  tecla(farolconsentui_evento, SDLK_RETURN, 0);
  tecla(farolconsentui_evento, SDLK_UP, 0);
  tecla(farolconsentui_evento, SDLK_RETURN, 0);
  assert(!farolconsentui_aberto() && farolconsent_estado() == FAROL_CONSENT_SIM);
  assert(ajustes_vaitocar() != compAnterior);
  ajustes_definir_vaitocar(compAnterior);
  assert(farolconsent_definir(FAROL_CONSENT_NAO_PERGUNTADO));
  reduzidas = 0;
}

static int ler_enviados(ResolverEnviado *enviados) {
  char *dados = dados_ler(FAROLENVIO_ENVIADOS_ARQ);
  int n = resolverregra_enviados_ler(dados, (long)time(NULL), enviados, RES_ENVIADOS_MAX);
  free(dados);
  return n;
}

static void provar_lista(void) {
  ResolverEnviado originais[RES_ENVIADOS_MAX], restantes[RES_ENVIADOS_MAX];
  char buf[RES_ENVIADOS_MAX * 40];
  abrir("ok");
  for (int i = 0; i < RES_ENVIADOS_MAX; i++) {
    snprintf(originais[i].codigo, sizeof originais[i].codigo, "R%05d", i);
    originais[i].quando = (long)time(NULL) - i * 60;
    originais[i].sintoma = RES_S_TRAVA;
  }
  assert(resolverregra_enviados_serializar(originais, RES_ENVIADOS_MAX, buf, sizeof buf));
  assert(dados_gravar(FAROLENVIO_ENVIADOS_ARQ, buf));
  farolenvioui_abrir_lista(RESOLVER_FASE_SINTOMA);
  for (int i = 0; i < 500 && farolenvio_em_voo(); i++) { SDL_Delay(5); passo(0); }
  assert(!farolenvio_em_voo());
  int primeira = farolenvioui_foco();
  assert(primeira != FEUI_B_FECHAR && primeira != FEUI_B_MANDAR);
  for (int i = 1; i < RES_ENVIADOS_MAX; i++) {
    tecla(farolenvioui_evento, SDLK_DOWN, 0);
    assert(farolenvioui_foco() == primeira + i);
  }
  capturar("R08-lista-cheia-pt", farolenvioui_desenhar);
  tecla(farolenvioui_evento, SDLK_DOWN, 0);
  assert(farolenvioui_foco() == FEUI_B_FECHAR);
  tecla(farolenvioui_evento, SDLK_RIGHT, 0);
  assert(farolenvioui_foco() == FEUI_B_MANDAR);
  tecla(farolenvioui_evento, SDLK_UP, 0);
  assert(farolenvioui_foco() == primeira + RES_ENVIADOS_MAX - 1);
  tecla(farolenvioui_evento, SDLK_RETURN, 1);
  assert(ler_enviados(restantes) == RES_ENVIADOS_MAX);
  for (int n = RES_ENVIADOS_MAX - 1; n >= 0; n--) {
    tecla(farolenvioui_evento, SDLK_RETURN, 0);
    int recarregar = 0;
    assert(farolenvioui_passo(0, NULL, NULL, NULL, &recarregar, NULL) && recarregar);
    assert(farolenvioui_tela() == FEUI_LISTA_ENVIADOS);
    assert(farolenvioui_foco() == (n > 0 ? primeira + n - 1 : FEUI_B_FECHAR));
    assert(ler_enviados(restantes) == n);
    for (int i = 0; i < n; i++) assert(strcmp(restantes[i].codigo, originais[i].codigo) == 0);
  }
  farolenvioui_abrir_lista(RESOLVER_FASE_SINTOMA);
  assert(farolenvioui_foco() == FEUI_B_FECHAR);
  tecla(farolenvioui_evento, SDLK_ESCAPE, 0);
  int voltou = 0;
  assert(farolenvioui_passo(0, NULL, NULL, &voltou, NULL, NULL) && voltou);
  puts("R08: 12 registros, rolagem, exclusão individual, persistência e saídas");
}

static void provar_envio(void) {
  abrir("ok");
  capturar("P2b-pt", farolenvioui_desenhar);
  capturar("R01-pt", farolenvioui_desenhar);
  tecla(farolenvioui_evento, SDLK_UP, 0);
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  assert(farolenvioui_incluir_log());
  tecla(farolenvioui_evento, SDLK_DOWN, 0);
  if (farolenvioui_foco() == FEUI_B_MANDAR) tecla(farolenvioui_evento, SDLK_LEFT, 0);
  assert(farolenvioui_foco() == FEUI_B_AGORA_NAO);
  capturar("R01-anexo-pt", farolenvioui_desenhar);
  mandar();
  aguardar(FEUI_TELA5_ENVIADO);
  capturar("T4-000", farolenvioui_desenhar);
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  assert(farolenvioui_tela() == FEUI_TELA5_ENVIADO);
  passo(.080f);
  capturar("T4-050", farolenvioui_desenhar);
  passo(.080f);
  capturar("T4-100", farolenvioui_desenhar);
  capturar("R02-pt", farolenvioui_desenhar);
  assert(strcmp(farolenvioui_qr_url(), "http://192.0.2.1/v1/farol/r/7K2Q4M") == 0);
  assert(farolenvioui_qr_ativo());
  assert(strcmp(farolenvioui_codigo_exibir(), "NV-7K2Q-4M") == 0);
  assert(atomic_load(&pedidos_log) == 1);
  atomic_store(&pedidos_log, 0);

  reduzidas = 1;
  abrir("ok");
  farolenvioui_definir_url_qr(NULL);
  mandar();
  aguardar(FEUI_TELA5_ENVIADO);
  assert(!farolenvioui_qr_ativo() && !*farolenvioui_qr_url());
  capturar("T4-RM", farolenvioui_desenhar);
  reduzidas = 0;
  assert(atomic_load(&pedidos_log) == 0);

  atomic_store(&offline, 1);
  abrir("ok");
  mandar();
  aguardar(FEUI_PENDENTE);
  capturar("R03-pt", farolenvioui_desenhar);
  tecla(farolenvioui_evento, SDLK_RIGHT, 0);
  assert(farolenvioui_foco() == FEUI_B_CANCELAR);
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  assert(!farolenvioui_ativo());
  atomic_store(&offline, 0);

  abrir("r422");
  mandar();
  aguardar(FEUI_FALHOU_RECUSOU);
  capturar("R04-pt", farolenvioui_desenhar);

  abrir("r429");
  mandar();
  aguardar(FEUI_FALHOU_429);
  capturar("R05-pt", farolenvioui_desenhar);
  tecla(farolenvioui_evento, SDLK_RIGHT, 0);
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  assert(farolenvioui_tela() == FEUI_LISTA_ENVIADOS);
  capturar("R08-pt", farolenvioui_desenhar);
  tecla(farolenvioui_evento, SDLK_RIGHT, 0);
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  assert(farolenvioui_tela() == FEUI_TELA4_CONFIRMA && !farolenvioui_incluir_log());

  atomic_store(&conta, 0);
  abrir("ok");
  mandar();
  aguardar(FEUI_FALHOU_SEM_CONTA);
  capturar("R06-pt", farolenvioui_desenhar);
  tecla(farolenvioui_evento, SDLK_RIGHT, 0);
  tecla(farolenvioui_evento, SDLK_RETURN, 0);
  int pedido = 0;
  assert(farolenvioui_passo(0, &pedido, NULL, NULL, NULL, NULL) && pedido == RESOLVER_PEDIU_CONTAS);
  atomic_store(&conta, 1);

  abrir("corrigido");
  mandar();
  aguardar(FEUI_TELA6_CORRIGIDO);
  capturar("R07-pt", farolenvioui_desenhar);

  abrir("lento");
  mandar();
  tecla(farolenvioui_evento, SDLK_ESCAPE, 0);
  int voltou = 0;
  assert(farolenvioui_passo(.080f, NULL, NULL, &voltou, NULL, NULL) && voltou);
  assert(!farolenvioui_ativo() && !farolenvioui_qr_ativo());
  for (int i = 0; i < 500 && farolenvio_em_voo(); i++) {
    SDL_Delay(5);
    passo(.005f);
  }
  assert(!farolenvio_em_voo() && farolenvioui_tela() == FEUI_FECHADO);
  assert(atomic_load(&pedidos_log) == 0);
}
#endif

int main(int argc, char **argv) {
  assert(argc == 3 && getenv("NUVIO_DADOS"));
  destino = argv[1];
  base = argv[2];
  const char prefixo[] = "http://127.0.0.1:";
  size_t inicio = sizeof prefixo - 1;
  assert(strncmp(base, prefixo, inicio) == 0);
  const char *porta = base + inicio;
  size_t digitos = strspn(porta, "0123456789");
  assert(digitos > 0 && digitos <= 5 && !porta[digitos]);
  assert(atoi(porta) > 0 && atoi(porta) <= 65535);
  dados_iniciar(getenv("NUVIO_DADOS"));
  ajustes_dir(getenv("NUVIO_DADOS"));
  setenv("TZ", "UTC", 1);
  tzset();
  ajustes_acento_entrada(1);
  gpun_definir_nivel(0);
  layout_tela_definir(SHOT_W, SHOT_H);
  shot = fluxo00_shot_iniciar("Fluxo 09 · Consentimento e relatório");
  gfx_icones_dir("deploy/app/art");
  farolenvio_teste_prazos(4500, 2000);
  const char *refs = getenv("FLUXO09_REFS");
  assert(refs);
  assert(snprintf(fundo, sizeof fundo, "%s/assets/BPG9N-limpo.png", refs) < (int)sizeof fundo);
  for (int i = 0; i < 200; i++) {
    fluxo00_shot_quadro(shot, 0);
    if (tex_obter_larg(fundo, SHOT_W)) break;
    SDL_Delay(10);
  }
  assert(tex_obter_larg(fundo, SHOT_W));
  for (vidro = 0; vidro <= 1; vidro++) {
    if (vidro) ajustes_teste_vidro_env();
    ajustes_teste_tema(-1, vidro);
    assert(!!ajustes_vidro() == vidro);
    provar_switch();
#ifndef FLUXO09_BASELINE
    provar_consentimento();
    provar_lista();
    provar_envio();
#endif
  }
  farolenvioui_esquecer();
  farolenvio_encerrar();
  tex_encerrar();
  txt_encerrar();
  gfx_encerrar();
  fluxo00_shot_fechar(shot);
  IMG_Quit();
  SDL_Quit();
  puts("fluxo09_c5_relatorio: OK");
}
