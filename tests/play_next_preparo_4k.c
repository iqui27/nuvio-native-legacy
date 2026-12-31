// Preparo do Próximo com a memória real. Só as fronteiras de rede e
// configuração vêm dos dublês do worker. Nenhuma lista de E2 é instalada.
#ifdef NDEBUG
#error "Este ensaio depende de asserções ativas"
#endif
#define NV_TEST_PREF_REAL
#define main worker_original
#include "fontefalha_worker.c"
#undef main
#include "dados.h"

void audioext_alvo(const char *id) { (void)id; }
static char atualLab[32], alvoLab[32];
static Stream oferta[3], entradas[3], instalada[2];
static int casos, entregas4k, entregasHD, renovadas, interrupcoes, semFonte, sondas;

enum Cenario {
  NORMAL, AUSENTE, BLOQUEADA, EPISODIO, INGLES, SEM_NOME, SEM_PROVA, INSTALACAO,
  CHAVE, CORTE, MANUAL, ORDEM, LIMITE, EXPLICITA, MEMORIA, SEM_CACHE,
  SEM_INSTALACAO, SEM_CHAVE, SEM_INDICE, MESMO_PACOTE, ORIGEM_HD, SEM_AUDIO,
  SEM_EPISODIO, LEGENDA, DV, ORIGEM_DV, OUTRO_PROVEDOR, OUTRO_CODEC, HDR, ATMOS,
  ADDON, DIRETA_B, DIRETA_C, DIRETAS, MEMORIA_AUTO, INSTALADA, OUTRA_SERIE,
  OUTRA_TEMPORADA, SEM_E2, CANCELADA, RENOVAR, PERFIL
};

static void criarOfertas(enum Cenario caso) {
  for (int i = 0; i < 3; i++) {
    Stream *s = &oferta[i];
    int ep = i == 0 ? 1 : i == 2 && caso == EPISODIO ? 3 : 2;
    int ingles = i == 2 && caso == INGLES;
    const char *edicao = i == 2 && caso == CORTE ? "Extended." : "";
    const char *release = i == 2 ? "OUT" : "LAB";
    const char *codec = caso == OUTRO_CODEC && i == 2 ? "AVC" : "HEVC";
    const char *faixa = caso == HDR && i == 2 ? "HDR10" : "SDR";
    memset(s, 0, sizeof *s);
    s->altura = i == 1 || (i == 0 && caso == ORIGEM_HD) ? 1080 : 2160;
    s->emCache = s->arquivoReal = 1;
    s->fileIdx = i + 6;
    s->addonIdentidade = 71;
    memset(s->infoHash, 'a' + i, 40);
    strcpy(s->addonChave, "grupo-fixture");
    strcpy(s->provedor, "Laboratorio");
    strcpy(s->bingeGroup, i == 2 ? "H" : "G");
    strcpy(s->audioIdiomas, ingles ? "en" : "pt-BR");
    strcpy(s->container, "mkv");
    if (caso == DIRETAS || (caso == DIRETA_B && i < 2) || (caso == DIRETA_C && i == 2)) {
      s->infoHash[0] = 0;
      s->fileIdx = -1;
      snprintf(s->url, sizeof s->url, "https://fixture.invalid/%c.mkv", 'A' + i);
    }
    snprintf(s->arquivo, sizeof s->arquivo,
             "Show.S01E%02d.%s%dp.WEB-DL.%s.%s.EAC3.5.1.%s-%s.mkv",
             ep, edicao, s->altura, codec, faixa, ingles ? "ENG" : "PTBR", release);
    snprintf(s->rotulo, sizeof s->rotulo, "S01E%02d %s%dp WEB-DL %s %s EAC3 5.1 %s %s",
             ep, edicao, s->altura, codec, faixa, ingles ? "English" : "PT-BR", release);
  }
  if (caso == OUTRA_SERIE) strcpy(oferta[2].arquivo, "Other.S01E02.2160p.WEB-DL.HEVC.SDR.EAC3.5.1.PTBR-OUT.mkv");
  if (caso == OUTRA_TEMPORADA) strcpy(oferta[2].arquivo, "Show.S02E02.2160p.WEB-DL.HEVC.SDR.EAC3.5.1.PTBR-OUT.mkv");
  if (caso == LEGENDA) strcpy(oferta[2].legendaIdiomas, "en");
  if (caso == DV) oferta[2].dolbyVision = 1;
  if (caso == ORIGEM_DV) oferta[0].dolbyVision = 1;
  if (caso == ATMOS) oferta[2].dolbyAtmos = 1;
  if (caso == OUTRO_PROVEDOR) strcpy(oferta[2].provedor, "Outro");
  if (caso == SEM_NOME) oferta[2].arquivo[0] = 0;
  if (caso == SEM_PROVA) oferta[2].arquivoReal = 0;
  if (caso == INSTALACAO) oferta[2].addonIdentidade++;
  if (caso == CHAVE) strcpy(oferta[2].addonChave, "outra-instalacao");
  if (caso == SEM_CACHE) oferta[2].emCache = 0;
  if (caso == SEM_INSTALACAO)
    for (int i = 0; i < 3; i++) oferta[i].addonIdentidade = 0;
  if (caso == SEM_CHAVE)
    for (int i = 0; i < 3; i++) oferta[i].addonChave[0] = 0;
  if (caso == SEM_INDICE) oferta[2].fileIdx = -1;
  if (caso == MESMO_PACOTE) strcpy(oferta[2].infoHash, oferta[1].infoHash);
  if (caso == SEM_AUDIO) oferta[2].audioIdiomas[0] = 0;
  if (caso == SEM_EPISODIO) strcpy(oferta[2].arquivo, "Show.2160p.WEB-DL.HEVC.SDR.EAC3.5.1.PTBR-OUT.mkv");
}

static void conferirInstalada(unsigned ger, unsigned rev, unsigned pref) {
  if (stream_lista_geracao() != ger || stream_revisao() != rev)
    fprintf(stderr, "preparo caso=%d geracao=%u/%u revisao=%u/%u\n",
            casos, ger, stream_lista_geracao(), rev, stream_revisao());
  assert(stream_lista_geracao() == ger && stream_revisao() == rev);
  assert(stream_n() == 2 && stream_lista_do_alvo(atualLab) && !stream_lista_do_alvo(alvoLab));
  assert(stream_atual() == 0 && stream_preferida() == 0);
  assert(!stream_automatico_excluida(0) && stream_automatico_excluida(1));
  for (int i = 0; i < 2; i++) assert(!memcmp(stream_item(i), &instalada[i], sizeof(Stream)));
  assert(fontepref_revisao() == pref);
}

static void ensaiar(enum Cenario caso, const char *ordem, int politica) {
  resetar();
  snprintf(atualLab, sizeof atualLab, "tt%07d:1:1", 4000020 + casos);
  snprintf(alvoLab, sizeof alvoLab, "tt%07d:1:2", 4000020 + casos);
  prioridadeTeste = caso == ADDON ? 3 : 0;
  disponiveis = 1u << DEBRID_RD;
  manualTeste = caso == MANUAL;
  if (caso == ORDEM) ordemUsoTeste = FR_ORDEM_ESTRITA;
  if (caso == LIMITE) qualidadeTeste = "1080p";
  criarOfertas(caso);
  FonteFiltroConfig filtro = {0};
  if (caso == BLOQUEADA) {
    filtro.excluir[FONTEFILTRO_RESOLUCAO] = fontefiltro_valores(FONTEFILTRO_RESOLUCAO, "2160p");
    assert(filtro.excluir[FONTEFILTRO_RESOLUCAO]);
  }
  assert(fontefalha_filtro_definir(&filtro));
  assert(fontefalha_definir_provedores(politica) && fontefalha_ativa() == politica);

  // A exclusão do índice 1 é da lista instalada. A candidata vencedora
  // pode ter esse mesmo índice no preparo sem herdar a exclusão.
  Stream tela[2] = {oferta[0], oferta[0]};
  tela[1].fileIdx = 16;
  stream_definir_alvo(atualLab);
  stream_definir_lista(tela, 2);
  stream_definir_atual(0);
  stream_preferir(0);
  assert(stream_automatico_excluir(1));
  for (int i = 0; i < 2; i++) memcpy(&instalada[i], stream_item(i), sizeof(Stream));
  if (caso == MEMORIA) assert(fontepref_guardar(atualLab, &oferta[0]));
  if (caso == MEMORIA_AUTO) assert(fontepref_auto_guardar(atualLab, &oferta[0]));
  assert(!!fontepref_do_titulo(atualLab) == (caso == MEMORIA));
  assert(!!fontepref_memoria(atualLab) == (caso == MEMORIA || caso == MEMORIA_AUTO));
  fontepref_tocando(atualLab, caso == INSTALADA ? stream_item(0) : &oferta[0]);
  char grupo[8];
  assert(fontepref_tocando_de(alvoLab, NULL, 0, grupo, sizeof grupo) && !strcmp(grupo, "G"));
  unsigned ger = stream_lista_geracao(), rev = stream_revisao(), pref = fontepref_revisao();
  int total = (int)strlen(ordem);
  int preservar = caso == NORMAL || caso == INSTALADA || caso == MEMORIA || caso == MEMORIA_AUTO ||
                  caso == DIRETAS ||
                  caso == RENOVAR || caso == PERFIL || caso == CANCELADA;
  int esperado = preservar ? 2 : 1;
  // A ordem explícita do add-on continua soberana entre arquivos de E2.
  if (caso == ADDON) esperado = strchr(ordem, 'B') < strchr(ordem, 'C') ? 1 : 2;
  int index = -1;
  for (int i = 0; i < total; i++) {
    entradas[i] = oferta[ordem[i] - 'A'];
    if (ordem[i] == 'A' + esperado) index = i;
  }
  assert((index < 0) == (caso == SEM_E2));
  StreamPreparo *p = stream_preparo_criar_alvo(entradas, total, caso == EXPLICITA ? index : -1, alvoLab);
  assert(p && stream_preparo_contexto_atual(p));
  if (caso == NORMAL) {
    manualTeste = 1;
    assert(!stream_preparo_contexto_atual(p));
    manualTeste = 0;
    assert(stream_preparo_contexto_atual(p));
  }
  stream_preparo_definir_episodio(p, 1, 2);
  int quantidade;
  const Stream *copia = stream_preparo_lista(p, &quantidade);
  assert(copia && copia != entradas && quantidade == total);
  memset(entradas, 0, sizeof entradas);
  for (int i = 0; i < total; i++) {
    const Stream *original = &oferta[ordem[i] - 'A'];
    assert(copia[i].fileIdx == original->fileIdx && !strcmp(copia[i].url, original->url));
    assert(!strcmp(copia[i].infoHash, original->infoHash) && !copia[i].cacheNativo);
  }
  conferirInstalada(ger, rev, pref);
  assert(!nPedidos && !nHttp);
  if (caso == PERFIL) {
    perfilTeste++;
    assert(!stream_preparo_contexto_atual(p));
  }
  if (caso == CANCELADA) cancelar = 1; // Cancela enquanto a resposta está em trânsito.
  Stream resultado = {0};
  int indice = -1;
  FonteFalhaSessao *sessao = NULL;
  int r = stream_preparo_resolver(p, foiCancelado, NULL, &resultado, &indice, &sessao);
  if (caso == SEM_E2) {
    assert(!r && indice == -1 && !nPedidos && !nHttp && !resultado.url[0]);
    semFonte++;
  } else if (caso == PERFIL || caso == CANCELADA) {
    assert(r == -1 && indice == -1 && !sessao && nPedidos == (caso == CANCELADA) && !nHttp);
    assert(!resultado.url[0] && !copia[index].url[0] && !copia[index].cacheNativo);
    interrupcoes++;
  } else {
    if (r != 1 || indice != index || nPedidos + nHttp != 1)
      fprintf(stderr, "preparo caso=%d ordem=%s politica=%d retorno=%d esperado=%d indice=%d sondas=%d\n",
              caso, ordem, politica, r, index, indice, nPedidos + nHttp);
    assert(r == 1 && indice == index && nPedidos + nHttp == 1);
    const Stream *original = &oferta[esperado];
    assert(resultado.altura == original->altura && resultado.fileIdx == original->fileIdx);
    assert(resultado.url[0] && resultado.conferencia == FA_OK && !strcmp(resultado.url, copia[indice].url));
    if (original->infoHash[0]) {
      assert(nPedidos == 1 && pedidos[0].servico == DEBRID_RD && pedidos[0].arquivo == original->fileIdx);
      assert(!strcmp(pedidos[0].hash, original->infoHash));
      assert(resultado.emCache && !resultado.cacheNegado && resultado.cacheNativo);
      assert(copia[indice].emCache && !copia[indice].cacheNegado && copia[indice].cacheNativo);
    } else {
      assert(nHttp == 1 && !strcmp(resultado.url, original->url) && !resultado.cacheNativo);
    }
    if (caso == RENOVAR) {
      conferirInstalada(ger, rev, pref);
      Stream nova = {0};
      assert(!stream_preparo_renovar(p, (indice + 1) % total, foiCancelado, NULL, &nova));
      assert(nPedidos == 1);
      assert(stream_preparo_renovar(p, indice, foiCancelado, NULL, &nova));
      assert(nPedidos == 2 && pedidos[1].arquivo == resultado.fileIdx);
      assert(!strcmp(pedidos[1].hash, resultado.infoHash) && !nHttp);
      assert(nova.emCache && nova.cacheNativo && !nova.cacheNegado && nova.fileIdx == resultado.fileIdx);
      assert(copia[indice].cacheNativo && !strcmp(copia[indice].url, nova.url));
      renovadas++;
    }
    assert(!!sessao == politica && (!sessao || fontefalha_tentativas(sessao) == 1));
    if (esperado == 2) entregas4k++; else entregasHD++;
  }
  conferirInstalada(ger, rev, pref);
  assert(fontepref_tocando_de(alvoLab, NULL, 0, grupo, sizeof grupo) && !strcmp(grupo, "G"));
  const FontePref *mem = fontepref_memoria(alvoLab);
  assert(!!mem == (caso == MEMORIA || caso == MEMORIA_AUTO));
  if (mem) assert(mem->altura == 2160 && !strcmp(mem->bingeGroup, "G"));
  sondas += nPedidos + nHttp;
  fontefalha_sessao_liberar(sessao);
  stream_preparo_liberar(p);
  conferirInstalada(ger, rev, pref);
  casos++;
}

static void controleInstalada(void) {
  resetar();
  criarOfertas(NORMAL);
  stream_definir_lista(&oferta[0], 1);
  unsigned ger = stream_lista_geracao(), rev = stream_revisao();
  const char *url = "https://native.invalid/controle.mkv";
  assert(!stream_item(0)->cacheNativo);
  assert(!stream_falha_aplicar_sessao(0, ger, DEBRID_RD, url, perfilTeste + 1));
  assert(stream_revisao() == rev && !stream_item(0)->cacheNativo);
  assert(stream_falha_aplicar_sessao(0, ger, DEBRID_RD, url, perfilTeste));
  assert(stream_revisao() != rev && stream_lista_geracao() == ger);
  assert(stream_item(0)->cacheNativo && !strcmp(stream_item(0)->url, url));
  stream_definir_lista(&oferta[1], 1);
  rev = stream_revisao();
  assert(stream_lista_geracao() != ger);
  assert(!stream_falha_aplicar_sessao(0, ger, DEBRID_RD, url, perfilTeste));
  assert(stream_revisao() == rev && !stream_item(0)->url[0] && !stream_item(0)->cacheNativo);
}

int main(void) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && strstr(dir, "nuvio-next-4k."));
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  fontefalha_dir(dir);
  fontepref_definir_perfil(1);
  fontepref_configurar(1, 3600, 1, 1);
  fontepref_iniciar();
  const char *ordens[] = {"ABC","ACB","BAC","BCA","CAB","CBA","BC","CB"};
  for (int politica = 0; politica <= 1; politica++) {
    for (int caso = NORMAL; caso <= PERFIL; caso++) {
      if (caso == SEM_E2) ensaiar(caso, "A", politica);
      else if (caso == AUSENTE) {
        ensaiar(caso, "AB", politica); ensaiar(caso, "BA", politica); ensaiar(caso, "B", politica);
      } else for (size_t q = 0; q < sizeof ordens / sizeof *ordens; q++)
        ensaiar(caso, ordens[q], politica);
    }
  }
  controleInstalada();
  stream_definir_lista(NULL, 0);
  assert(casos == entregas4k + entregasHD + interrupcoes + semFonte);
  printf("PASS preparo 4K, %d casos, 2160p=%d 1080p=%d interrompidos=%d semE2=%d sondas=%d renovacoes=%d\n",
         casos, entregas4k, entregasHD, interrupcoes, semFonte, sondas - renovadas, renovadas);
  return 0;
}
