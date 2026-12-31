// Reproduz a URL entregue pelo roteador após retomar um filme.
// O servidor é local. A TV, o relógio do decodificador e o pedido de UI são simulados.
// O seletor, as sondas, o recuo e a gravação do player usam o código da aplicação.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define sessao_usuario lab_conta
#define perfis_ativo lab_perfil
#define video_pronto lab_pronto
#define video_falhou lab_falha
#define video_url_atual lab_url

#ifdef VOLTA_PLAYER
#include "../src/player.c"

// Estado mínimo de um filme interrompido antes dos créditos.
// O fechamento da janela e identidadeValida não são exercitados.
void lab_saida_filme(void) {
  idx = epT = epE = 0;
  comVideo = 1;
  duracaoSeg = 7200;
  posSeg = 120;
  lembrarFonte();
}
#else
#define sessao_logada lab_logada
#define desc_sessao_aberta lab_logada
#define detail_aberto lab_detalhe
#define detail_indice lab_indice
#define detail_ep_foco lab_foco
#define detail_pediu_reproduzir lab_pedido
#define detail_retomar_explicito lab_continuar
#define player_abrir lab_abrir
#define player_aberto lab_aberto
#define player_indice lab_indice
#define player_episodio_atual lab_episodio
#define player_definir_fonte lab_fonte
#define player_definir_retomada_fonte lab_ponto
#define player_carregando lab_carregando
#define video_duracao lab_duracao
#include "../src/app.c"

static const char *filme = "tt7000001";
static int pedir, tocando, pronto, falhou, chamadas;
static double retomada;
static char entregue[3][256];
static Stream fontes[2], anterior;
void lab_saida_filme(void);

int lab_logada(void) { return 1; }
int lab_detalhe(void) { return pedir; }
int lab_indice(void) { return 0; }
int lab_foco(int *t, int *e) { *t = *e = 0; return 0; }
int lab_pedido(void) { int r = pedir; pedir = 0; return r; }
int lab_continuar(void) { return cwRetomar; }
void lab_abrir(int i, const char *url) { assert(!i && !url); tocando = 1; }
int lab_aberto(void) { return tocando; }
void lab_episodio(int *t, int *e) { *t = *e = 0; }
int lab_pronto(void) { return pronto; }
int lab_falha(void) { return falhou; }
double lab_duracao(void) { return pronto ? 7200 : 0; }
int lab_carregando(void) { return !pronto; }
void lab_ponto(double p) { retomada = p; }
const char *lab_conta(void) { return "perfil-ficticio"; }
int lab_perfil(void) { return 1; }
const char *lab_url(void) { return chamadas ? entregue[chamadas - 1] : ""; }
void lab_fonte(const char *url) {
  if (!url || !*url) return;
  assert(chamadas < 3 && strlen(url) < sizeof entregue[0]);
  strcpy(entregue[chamadas++], url);
}

static void criar(Stream *s, int altura, const char *caminho, unsigned porta) {
  memset(s, 0, sizeof *s);
  strcpy(s->provedor, "Laboratorio");
  snprintf(s->rotulo, sizeof s->rotulo, "Filme %dp WEB-DL", altura);
  snprintf(s->arquivo, sizeof s->arquivo, "Filme.2026.Theatrical.%dp.WEB-DL.HEVC.DDP5.1.PT-BR-LAB.mp4", altura);
  strcpy(s->descricao, s->arquivo);
  strcpy(s->audioIdiomas, "pt");
  snprintf(s->url, sizeof s->url, "http://127.0.0.1:%u/%s", porta, caminho);
  s->altura = altura; s->mp4 = 1;
}

static void inicio(const char *dir, unsigned porta, int prioridade, int outra4k) {
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
  FILE *f = fopen(caminho, "w"); assert(f);
  // Equilíbrio usa os padrões. Só a prioridade muda no segundo grupo.
  if (prioridade) fputs("fontePrioridadeLocal 1\n", f);
  assert(fclose(f) == 0);
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  ajustes_iniciar(); ajustes_dir(dir); fontefalha_dir(dir);
  assert(!ajustes_fonte_manual() && !ajustes_fonte_primeira());
  assert(ajustes_fonte_prioridade() == prioridade && ajustes_link_reusar());
  assert(ajustes_link_prazo_s() == 86400 && !fontefalha_ativa());
  fontepref_definir_perfil(lab_perfil());
  fontepref_configurar(ajustes_fonte_grupo(), 0, ajustes_fonte_grupo(), ajustes_fonte_grupo_sessoes());
  fontevolta_definir_arquivo(dados_ler, dados_gravar, dados_apagar);
  fontevolta_configurar(ajustes_link_reusar(), ajustes_link_prazo_s());
  fontesmortas_definir_escopo(lab_conta(), lab_perfil());
  fontesmortas_iniciar();
  CatItem c = {0};
  strcpy(c.tipo, "movie"); strcpy(c.imdb, filme); strcpy(c.titulo, "Filme");
  c.progresso = 40;
  cat_definir(&c, 1);
  criar(&fontes[0], 1080, "copia1080.mp4", porta);
  criar(&fontes[1], 2160, outra4k ? "outra2160.mp4" : "copia2160.mp4", porta);
  stream_definir_alvo(filme); stream_definir_lista(fontes, 2);
  assert(stream_lista_do_alvo(filme) && stream_n_candidatas() == 2);
  assert(stream_automatico() == 1);
  assert(stream_vod_falhou_ha(0) < 0 && stream_vod_falhou_ha(1) < 0);
  perfilSessaoAplicada = perfis_sessao_geracao();
}

static void esperar_sonda(int estado) {
  Uint32 inicio = SDL_GetTicks();
  while (fontevolta_conferencia() == FV_CONFERINDO && SDL_GetTicks() - inicio < 8000) SDL_Delay(1);
  assert(fontevolta_conferencia() == estado);
}

static void terminar_escolha(int esperado) {
  Uint32 inicio = SDL_GetTicks();
  while ((aguardandoFonte || fioFonteVivo) && SDL_GetTicks() - inicio < 12000) {
    SDL_Delay(1);
    app_atualizar(0, SDL_GetTicks());
  }
  assert(!aguardandoFonte && !fioFonteVivo);
  assert(stream_atual() == esperado && !strcmp(lab_url(), fontes[esperado].url));
  assert(fonteVODAutomatica && stream_item(esperado)->conferencia == FA_OK);
}

int main(int argc, char **argv) {
  assert(argc == 4);
  const char *dir = getenv("NUVIO_DADOS"), *caso = argv[1];
  int prioridade = atoi(argv[2]);
  unsigned porta = (unsigned)atoi(argv[3]);
  assert(dir && *dir && porta && porta < 65536);
  int depois = !strcmp(caso, "apos_token");
  inicio(dir, porta, prioridade, depois);
  int manual = !strcmp(caso, "manual") || !strcmp(caso, "manual_sem_link");
  int guardada = !strcmp(caso, "guardada") || !strcmp(caso, "manual") || depois;
  int recuo = !strcmp(caso, "falha") || !strcmp(caso, "token") || !strcmp(caso, "sonda");
  int token = !strcmp(caso, "token") || !strcmp(caso, "sonda");
  int salvar = !strcmp(caso, "salvar") || !strcmp(caso, "escolher");
  assert(salvar || recuo || guardada || manual || !strcmp(caso, "normal") || !strcmp(caso, "continuar"));
  if (salvar) {
    // Mesma URL. A escolha explícita deixa também uma preferência separada,
    // como em app.c, quando manual == 1.
    if (!strcmp(caso, "escolher")) assert(fontepref_guardar(filme, &fontes[0]) == 1);
    stream_definir_atual(0); lab_fonte(fontes[0].url); pronto = 1;
    lab_saida_filme();
    assert(fontevolta_pegar(filme, lab_conta(), lab_perfil(), SDL_GetTicks(), &anterior));
    assert(!strcmp(anterior.url, fontes[0].url));
    return 0;
  }
  assert(!!fontepref_do_titulo(filme) == manual);
  if (guardada) {
    assert(fontevolta_pegar(filme, lab_conta(), lab_perfil(), SDL_GetTicks(), &anterior));
    assert(anterior.altura == 1080 && !strcmp(anterior.url, fontes[0].url));
  } else if (recuo) {
    criar(&anterior, 2160, token ? "copia2160.mp4?token=velho" : "expirada2160.mp4", porta);
    fontevolta_guardar(filme, lab_conta(), lab_perfil(), &anterior, 0, SDL_GetTicks());
  } else {
    assert(!fontevolta_pegar(filme, lab_conta(), lab_perfil(), SDL_GetTicks(), &anterior));
  }

  unsigned geracao = stream_lista_geracao();
  pedir = 1;
  cwRetomar = strcmp(caso, "normal") != 0;
  app_atualizar(0, SDL_GetTicks());
  assert(tocando && !pedir);
  if (guardada || recuo) {
    assert(voltaAtiva && !aguardandoFonte && chamadas == 1);
    assert(!strcmp(lab_url(), anterior.url) && stream_atual() == -1);
    esperar_sonda(recuo ? FV_FALHOU : FV_OK);
  }
  if (recuo) {
    falhou = strcmp(caso, "sonda") != 0;
    fonteFalhaPos = 120;
    vigiarFonteGuardada();
    assert(aguardandoFonte == 1 && !voltaAtiva && retomada == 120);
    assert(!fontevolta_pegar(filme, lab_conta(), lab_perfil(), SDL_GetTicks(), NULL));
    assert((fontesmortas_idade(&fontes[1]) >= 0) == (token && falhou));
    falhou = 0;
    terminar_escolha(!strcmp(caso, "token") ? 0 : 1);
    assert(chamadas == 2);
    if (!strcmp(caso, "token")) {
      // A URL veio do worker real após o recuo. Simular só o progresso da
      // reprodução e o fechamento, para reabrir em outro processo com nova 4K.
      pronto = 1;
      lab_saida_filme();
      assert(fontevolta_pegar(filme, lab_conta(), lab_perfil(), SDL_GetTicks(), &anterior));
      assert(!strcmp(anterior.url, fontes[0].url) && !fontepref_do_titulo(filme));
    }
  } else if (!guardada) {
    terminar_escolha(manual ? 0 : 1);
    assert(chamadas == 1);
  }
  assert(geracao == stream_lista_geracao() && stream_lista_do_alvo(filme));
  assert(stream_n() == 2);
  int worker = fonteJob.tipo == FJOB_ADDON;
  assert(worker == !guardada);
  int pos = stream_automatico();
  assert(pos == (!strcmp(caso, "token") ? 0 : 1));
  printf("VOLTA %s,%s,%d,%d,%d,%d,%d,%d\n",
         prioridade ? "maxima" : "equilibrio", caso, !!fontepref_do_titulo(filme), stream_n_candidatas(),
         stream_item(pos)->altura, worker,
         chamadas, !strcmp(lab_url(), fontes[0].url) ? 1080 : 2160);
  return 0;
}
#endif
