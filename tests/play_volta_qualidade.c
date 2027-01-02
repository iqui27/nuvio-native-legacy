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
#define video_bufferando_ms lab_parado
#define video_fonte_tocou lab_tocou
#define video_pos lab_pos
#define addons_estado lab_addons
#define stream_folha_aberta lab_folha
#define video_reconectando lab_reconectando
#define rede_saude_offline lab_offline
#define redesonda_respostas lab_respostas
#define video_tocando lab_tocando
#define player_pausa_pessoa lab_pausada
#define player_pausar lab_pausar
#define player_erro_fonte lab_cartao
#define redesonda_passo lab_pergunta
#define player_fonte_url lab_url
#define video_erro_texto lab_erro
#define stream_folha_recarregar lab_recarregar
#define player_inicio_motivo lab_motivo
#include "../src/app.c"
#undef addons_estado
#undef stream_folha_aberta
#undef stream_folha_recarregar
int stream_folha_recarregar(void);
AddEstado addons_estado(void);
int stream_folha_aberta(void);

static const char *filme = "tt7000001";
static PlayMotivo motivoPlay;
void lab_motivo(PlayMotivo m) { motivoPlay = m; }
static int pedir, tocando, pronto, falhou, chamadas;
static double retomada = -1;
static unsigned parado;
static int comChave;
static int buscando, folha;
static int reconectando, offline, perguntas, recarregar_, semSinal, pausada, cartoes;
static unsigned respostas;
static double posLab = 700;
static const char *erro = "";
static int politica, semSaida, desligada, escolhida;
static char entregue[5][256];
static Stream fontes[2], anterior;
void lab_saida_filme(void);

AddEstado lab_addons(void) { return buscando ? ADD_BUSCANDO : addons_estado(); }
int lab_reconectando(void) { return reconectando; }
int lab_offline(void) { return offline; }
unsigned lab_respostas(void) { return respostas; }
int lab_tocando(void) { return pronto && !pausada; }
int lab_pausada(void) { return pausada; }
void lab_pausar(int p) { pausada = p; }
void lab_cartao(void) { cartoes++; }
void lab_pergunta(unsigned agora) { (void)agora; perguntas++; }
const char *lab_erro(void) { return erro; }
int lab_recarregar(void) { int r = recarregar_ || stream_folha_recarregar(); recarregar_ = 0; return r; }
int lab_folha(void) { return folha || stream_folha_aberta(); }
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
unsigned lab_parado(void) { return parado; }
int lab_tocou(void) { return pronto && !semSinal; }   // so a LG informa
double lab_pos(void) { return pronto ? posLab : 0; }
const char *lab_conta(void) { return "perfil-ficticio"; }
int lab_perfil(void) { return 1; }
const char *lab_url(void) { return chamadas ? entregue[chamadas - 1] : ""; }
void lab_fonte(const char *url) {
  if (!url || !*url) return;
  assert(chamadas < 5 && strlen(url) < sizeof entregue[0]);
  strcpy(entregue[chamadas++], url);
  parado = 0;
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
  if (comChave) strcpy(s->addonChave, "lab");
}

static void inicio(const char *dir, unsigned porta, int prioridade, int outra4k) {
  char caminho[1024];
  snprintf(caminho, sizeof caminho, "%s/ajustes.txt", dir);
  FILE *f = fopen(caminho, "w"); assert(f);
  // Equilíbrio usa os padrões. Só a prioridade muda no segundo grupo.
  if (prioridade) fputs("fontePrioridadeLocal 1\n", f);
  if (desligada) fputs("fonteReporLocal 0\n", f);
  if (escolhida) fputs("escolherFonteManual 0\n", f);
  assert(fclose(f) == 0);
  if (politica) {
    snprintf(caminho, sizeof caminho, "%s/fontefalha.txt", dir);
    f = fopen(caminho, "w"); assert(f);
    fputs(semSaida ? "provedores 1\naddons 0\n" : "provedores 1\naddons 1\n", f); assert(fclose(f) == 0);
  }
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  ajustes_iniciar(); ajustes_dir(dir); fontefalha_dir(dir);
  assert(ajustes_fonte_manual() == escolhida && !ajustes_fonte_repor() == desligada && !ajustes_fonte_primeira());
  assert(ajustes_fonte_prioridade() == prioridade && ajustes_link_reusar());
  assert(ajustes_link_prazo_s() == 86400 && fontefalha_ativa() == politica);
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

static void terminar_escolha_em(int esperado, const char *url) {
  Uint32 inicio = SDL_GetTicks();
  while ((aguardandoFonte || fioFonteVivo) && SDL_GetTicks() - inicio < 12000) {
    SDL_Delay(1);
    app_atualizar(0, SDL_GetTicks());
  }
  assert(!aguardandoFonte && !fioFonteVivo);
  assert(stream_atual() == esperado && !strcmp(lab_url(), url));
  assert(fonteVODAutomatica && stream_item(esperado)->conferencia == FA_OK);
}
static void terminar_escolha(int esperado) { terminar_escolha_em(esperado, fontes[esperado].url); }

// Aberta e andando pelo link guardado; o servidor do video para de responder.
// A internet responde: o corte dela e de tests/redesonda.c.
static void travada(const char *caso) {
  int fora = !strcmp(caso, "travada_fora"), so = !strcmp(caso, "travada_so") || desligada || escolhida || semSaida || !strcmp(caso, "travada_pacote") || !strcmp(caso, "travada_rotulo");
  int lista = !strcmp(caso, "travada_lista"), espera = !strcmp(caso, "travada_parcial") || !strcmp(caso, "travada_folha");
  pronto = 1;
  vigiarFonteGuardada();
  assert(guardadaTocando && !fonteVODAutomatica && stream_atual() == -1);
  parado = 0; app_atualizar(0, SDL_GetTicks());
  parado = VOD_FONTE_BUFFER_MS; app_atualizar(0, SDL_GetTicks());
  assert(guardadaTocando && !aguardandoFonte && chamadas == 1);
  if (lista) stream_definir_alvo("tt7000002"), stream_definir_lista(fontes, 2);
  buscando = !strcmp(caso, "travada_parcial"); folha = !strcmp(caso, "travada_folha");
  if (buscando) stream_definir_lista(fontes, 1); // o addon da que travou ainda nao respondeu
  parado = VOD_FONTE_BUFFER_MS + 1; app_atualizar(0, SDL_GetTicks());
  if (so || lista || espera) {
    // Sem outra fonte, ou com a lista de outro titulo, o filme nao para.
    assert(guardadaTocando && !aguardandoFonte && !fonteVODAutomatica && !fonteFalha && chamadas == 1);
    assert(voltaAtiva == 2 && stream_atual() == -1);
    assert(fontevolta_pegar(filme, lab_conta(), lab_perfil(), SDL_GetTicks(), NULL));
    if (so) return;
    buscando = folha = 0;
    stream_definir_alvo(filme); stream_definir_lista(fontes, 2);
    SDL_Delay(1100);
    app_atualizar(0, SDL_GetTicks());
  }
  assert(aguardandoFonte && !guardadaTocando && retomada == 700);
  assert(!fontevolta_pegar(filme, lab_conta(), lab_perfil(), SDL_GetTicks(), NULL));
  if (!strcmp(caso, "travada_espelhos")) {
    char espelho[256]; snprintf(espelho, sizeof espelho, "%s?token=bom2", fontes[1].url);
    terminar_escolha_em(0, espelho); return;
  }
  if (!strcmp(caso, "travada_servico")) { terminar_escolha_em(0, fontes[1].url); return; }
  if (!strcmp(caso, "travada_copia")) {
    assert(stream_automatico_excluida(0) && stream_automatico_excluida(2));
    terminar_escolha_em(1, fontes[0].url);
    return;
  }
  assert(fontesmortas_idade(&fontes[0]) < 0 && fontesmortas_idade(&fontes[1]) < 0);
  if (!strcmp(caso, "travada_politica")) assert(fonteFalha);
  terminar_escolha(fora ? 1 : 0);
  assert(chamadas == 2 && retomada == 700);
  // A fonte nova ja e do vigia comum: outra travada nao volta para a primeira.
  parado = 0; tentarProximaFonteVOD();
  assert(fonteVODAutomatica && stream_automatico_excluida(1) == (!fora && !fonteFalha));
}

static void quadro(void) { app_atualizar(0, SDL_GetTicks()); }
static void andar(void) {
  parado = 0;
  for (posLab = 698.8; posLab < 699.95; posLab += 0.3) quadro();
  posLab = 700; quadro();
  assert(vodTocou);
}
// O filme ja tocou e o player desistiu. `lista`: a fonte e a automatica da lista.
static void desistiu(const char *caso, int lista) {
  int fonteRuim = strstr(caso, "fonte") != NULL, recusa = strstr(caso, "recusa") != NULL;
  char antes[256];
  snprintf(antes, sizeof antes, "%s", lab_url());
  int n = chamadas, idx = stream_atual(), pausa = strstr(caso, "pausa") != NULL;
  semSinal = !fonteRuim && !recusa;
  andar(); assert(chamadas == n);
  pausada = pausa;
  reconectando = 1; perguntas = 0; quadro();
  assert(perguntas && chamadas == n && !aguardandoFonte);
  reconectando = 0; falhou = 1; erro = recusa ? "HTTP 403" : "";
  offline = !fonteRuim && !recusa;
  if (recusa) { assert(!segurarQuedaInternet() && queda == QUEDA_DA_FONTE); return; }
  if (fonteRuim) {
    // Ate alguem responder nao se decide nada; respondeu, a culpa e da fonte.
    quadro(); assert(queda == QUEDA_PERGUNTANDO && chamadas == n && !aguardandoFonte);
    respostas++;
    assert(!segurarQuedaInternet() && queda == QUEDA_DA_FONTE);
    quadro();
    // A lista tenta a mesma uma vez e depois troca: a regra de sempre.
    if (lista) assert(chamadas == n + 1 && fonteVODRetentou);
    return;
  }
  for (int i = 0; i < 5; i++) quadro();
  assert(queda == QUEDA_SEM_INTERNET && chamadas == n && !aguardandoFonte && retomada == 700);
  assert(stream_atual() == idx && !!fonteVODAutomatica == lista && !!guardadaTocando == !lista);
  for (int i = 0; i < 2; i++) assert(!stream_automatico_excluida(i) || lista);
  // Recarregar a lista sem internet nao abandona a espera.
  if (strstr(caso, "recarrega")) { recarregar_ = 1; quadro(); assert(queda == QUEDA_SEM_INTERNET && guardadaTocando); stream_definir_lista(fontes, 2); }
  falhou = 0; pronto = 0; quadro();
  assert(queda == QUEDA_SEM_INTERNET && chamadas == n);
  offline = 0; quadro();
  assert(queda == QUEDA_NAO && chamadas == n + 1 && !strcmp(lab_url(), antes) && retomada == 700);
  assert(!aguardandoFonte);
  if (strstr(caso, "duas")) {
    // Cai de novo antes de tocar: a mesma fonte continua sem culpa.
    falhou = 1; quadro(); assert(queda == QUEDA_PERGUNTANDO && chamadas == n + 1 && !aguardandoFonte);
    offline = 1; quadro(); assert(queda == QUEDA_SEM_INTERNET);
    falhou = 0; offline = 0; quadro(); n++;
    assert(queda == QUEDA_NAO && chamadas == n + 1 && !strcmp(lab_url(), antes) && retomada == 700);
  }
  pausada = 0;   // a espera despausa; quem tinha pausado encontra pausado
  pronto = 1; quadro(); assert(pausada == pausa); pausada = 0;
  for (int i = 0; i < 3; i++) quadro();
  assert(chamadas == n + 1 && !aguardandoFonte);
}
// Recarregar na folha com o filme no ar: travado depois, ainda troca.
static void recarregou(const char *caso, int lista) {
  int n = chamadas;
  double r = retomada;
  if (!lista) assert(guardadaTocando); else assert(fonteVODAutomatica);
  char antes[256]; snprintf(antes, sizeof antes, "%s", lab_url());
  andar();
  recarregar_ = 1; quadro();
  assert(chamadas == n && !aguardandoFonte && guardadaTocando && !strcmp(voltaFonte.url, antes) && retomada == r);
  stream_definir_alvo(filme); stream_definir_lista(fontes, 2);
  quadro(); assert(chamadas == n);
  if (strstr(caso, "erro")) {   // com a internet no ar
    falhou = 1; quadro(); respostas++; quadro();
    assert(aguardandoFonte && retomada == 700 && !cartoes);
    falhou = 0; terminar_escolha(1); return;
  }
  SDL_Delay(1100);
  parado = VOD_FONTE_BUFFER_MS + 1; quadro();
  assert(aguardandoFonte && retomada == 700);
  terminar_escolha(lista ? 1 : 0);
  assert(chamadas == n + 1);
}

// Aberta pelo Continuar, tocou e o player deu erro com a internet no ar.
static void errou(void) {
  andar();
  falhou = 1; quadro(); respostas++; quadro();
  if (desligada) {   // sem troca automatica: o cartao, nunca a imagem congelada
    assert(cartoes == 1 && !aguardandoFonte && chamadas == 1);
    quadro(); assert(cartoes == 1);
    return;
  }
  assert(aguardandoFonte && retomada == 700 && !cartoes);
  falhou = 0; terminar_escolha(1);
}

int main(int argc, char **argv) {
  assert(argc == 4);
  const char *dir = getenv("NUVIO_DADOS"), *caso = argv[1];
  int prioridade = atoi(argv[2]);
  unsigned porta = (unsigned)atoi(argv[3]);
  assert(dir && *dir && porta && porta < 65536);
  int depois = !strcmp(caso, "apos_token");
  int trava = !strncmp(caso, "travada", 7);
  comChave = trava;
  semSaida = !strcmp(caso, "travada_sem_saida");
  politica = !strcmp(caso, "travada_politica") || !strcmp(caso, "travada_recarregar_escolhida") || semSaida;
  desligada = !strcmp(caso, "travada_desligada") || !strcmp(caso, "travada_erro_desligada");
  escolhida = !strcmp(caso, "travada_escolhida") || !strcmp(caso, "travada_recarregar_escolhida");
  inicio(dir, porta, prioridade, depois);
  int manual = !strcmp(caso, "manual") || !strcmp(caso, "manual_sem_link");
  int guardada = !strcmp(caso, "guardada") || !strcmp(caso, "manual") || depois;
  int recuo = !strcmp(caso, "falha") || !strcmp(caso, "token") || !strcmp(caso, "sonda");
  int token = !strcmp(caso, "token") || !strcmp(caso, "sonda");
  int salvar = !strcmp(caso, "salvar") || !strcmp(caso, "escolher");
  assert(salvar || recuo || guardada || manual || trava || !strcmp(caso, "normal") || !strcmp(caso, "continuar"));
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
  } else if (trava) {
    if (!strcmp(caso, "travada_so")) stream_definir_lista(&fontes[1], 1);
    if (!strcmp(caso, "travada_copia")) {
      // Duas linhas iguais do arquivo que travou: nenhuma pode voltar.
      Stream tres[3] = { fontes[1], fontes[0], fontes[1] };
      strcat(tres[0].url, "?token=bom2"); strcat(tres[2].url, "?token=bom3");
      stream_definir_lista(tres, 3);
    }
    // O link com token mudou de URL: so a identidade do arquivo o reconhece.
    criar(&anterior, 2160, "copia2160.mp4?token=bom", porta);
    if (!strcmp(caso, "travada_fora")) strcpy(anterior.arquivo, "Outro.arquivo.mp4");
    if (!strcmp(caso, "travada_pacote")) {
      // O mesmo torrent com outro arquivo: outro episodio, nunca alternativa.
      for (int i = 0; i < 2; i++) { memset(fontes[i].infoHash, 'a', 40); fontes[i].fileIdx = i; }
      memset(anterior.infoHash, 'a', 40); anterior.fileIdx = 1;
      stream_definir_lista(fontes, 2);
      assert(stream_n() == 2);
    }
    // So rotulo, sem arquivo, tamanho ou grupo, e o token muda a cada busca.
    if (!strcmp(caso, "travada_rotulo") || !strcmp(caso, "travada_rotulo_duas") || !strcmp(caso, "travada_espelhos")) {
      for (int i = 0; i < 2; i++) { fontes[i].arquivo[0] = 0; strcpy(fontes[i].descricao, fontes[i].rotulo); }
      anterior.arquivo[0] = 0; strcpy(anterior.descricao, anterior.rotulo);
      if (!strcmp(caso, "travada_espelhos")) {
        // Dois espelhos com o mesmo rotulo: nao da para saber qual travou, mas ha outro.
        Stream dois[2] = { fontes[1], fontes[1] };
        strcat(dois[0].url, "?token=bom2"); strcat(dois[1].url, "?token=bom3");
        stream_definir_lista(dois, 2);
      } else if (caso[14]) stream_definir_lista(fontes, 2);
      else stream_definir_lista(&fontes[1], 1);
    }
    // Outro rotulo e outro debrid para o mesmo arquivo: e alternativa.
    if (!strcmp(caso, "travada_servico")) {
      strcpy(anterior.rotulo, "[RD+] Filme"); anterior.debridServico = 1;
      Stream so1 = fontes[1];
      strcpy(so1.rotulo, "[TB+] Filme"); so1.debridServico = 2;
      stream_definir_lista(&so1, 1);
    }
    fontevolta_guardar(filme, lab_conta(), lab_perfil(), &anterior, 0, SDL_GetTicks());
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
  if (guardada || recuo || trava) {
    assert(voltaAtiva && !aguardandoFonte && chamadas == 1);
    assert(!strcmp(lab_url(), anterior.url) && stream_atual() == -1);
    esperar_sonda(recuo ? FV_FALHOU : FV_OK);
  }
  if (trava && (strstr(caso, "queda") || strstr(caso, "recarregar") || strstr(caso, "erro"))) {
    int lista = strstr(caso, "_lista") != NULL;
    if (lista) travada("travada");
    else { pronto = 1; vigiarFonteGuardada(); assert(guardadaTocando); }
    if (strstr(caso, "queda")) desistiu(caso, lista);
    else if (strstr(caso, "recarregar")) {
      // Escolhida a mao com a politica ligada ja era do vigia: continua sendo.
      if (escolhida) guardadaAutomatica = 1;
      recarregou(caso, lista);
    } else errou();
    printf("VOLTA %s,%s,0,%d,%d,1,%d,%d\n", prioridade ? "maxima" : "equilibrio", caso, stream_n_candidatas(),
           stream_item(0)->altura, chamadas, !strcmp(lab_url(), fontes[0].url) ? 1080 : 2160);
    return 0;
  }
  if (trava) {
    travada(caso);
    printf("VOLTA %s,%s,0,%d,%d,1,%d,%d\n", prioridade ? "maxima" : "equilibrio", caso, stream_n_candidatas(),
           stream_item(stream_automatico())->altura, chamadas, !strcmp(lab_url(), fontes[0].url) ? 1080 : 2160);
    return 0;
  }
  if (recuo) {
    falhou = strcmp(caso, "sonda") != 0;
    fonteFalhaPos = 120;
    vigiarFonteGuardada();
    assert(aguardandoFonte == 1 && !voltaAtiva && retomada == 120);
    assert(motivoPlay == PM_FALHA);   // a carga seguinte diz por que veio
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
