// Comparativo de rotas. Mantém a escolha e a verificação reais e fornece
// catálogo, respostas do add-on, serviço sintético e o receptor de vídeo.
#ifdef NDEBUG
#error "O ensaio exige asserções ativas"
#endif
#define avisos_atualizar ensaioAvisos
#define sessao_logada ensaioLogin
#define desc_sessao_aberta ensaioSessao
#define addons_buscar ensaioBuscar
#define addons_buscar_legendas ensaioLegendas
#include "fontepref.h"
static int observarGrupo(const char *id);
#define fontepref_binge_tocando observarGrupo
#include "app.c"
#undef fontepref_binge_tocando
#include "intro.h"
#include <assert.h>
#include <stdatomic.h>

static const char serieLab[] = "tt4000020";
static const char alvoLab[] = "tt4000020:1:2";
static const char *ordem, *controle;
static Stream oferta[3], listaLab[3];
static int origemLab, manualLab, politicaLab, memoriaLab, doAddon;
static int agrupada = -1, entregue = -1, consultas, entregas, buscas;
static atomic_int sondas, primeira = -1, ultima = -1;

static int modo(const char *nome) { return !strcmp(controle, nome); }

int ensaioLogin(void) { return 1; }
int ensaioSessao(void) { return 1; }
void ensaioAvisos(float dt, Uint32 agora) { (void)dt; (void)agora; }
void ensaioLegendas(const char *id, const char *tipo) { (void)id; (void)tipo; }
static int semIntro(const char *url, char **body, int *status) {
  (void)url; *body = NULL; *status = 204; return 204;
}
static int observarGrupo(const char *id) {
  int i = fontepref_binge_tocando(id);
  consultas++;
  agrupada = i < 0 ? -1 : stream_item(i)->fileIdx - 6;
  return i;
}

static void publicarOferta(void) {
  char lancamento[3][FONTEPREF_LANC];
  char audio[3][FONTEPREF_TRILHA];
  for (int i = 0; i < 3; ++i) {
    Stream *s = &oferta[i];
    int ep = i == 0 ? 1 : 2;
    const char *release = i == 2 ? "OUT" : "LAB";
    int ingles = i == 2 && modo("ingles");
    int hdr = i == 2 && modo("hdr");
    const char *faixa = hdr ? "HDR10" : "SDR";
    const char *edicao = "";
    if (modo("estendida")) edicao = i == 2 ? "Theatrical." : "Extended.";
    if (modo("cinema")) edicao = i == 2 ? "Extended." : "Theatrical.";
    if (modo("igual")) edicao = "Extended.";
    s->altura = i == 0 ? origemLab : (i == 1 ? 1080 : 2160);
    s->emCache = s->arquivoReal = 1;
    s->fileIdx = i + 6;
    memset(s->infoHash, 'a' + i, 40);
    strcpy(s->provedor, i == 2 && modo("provedor") ? "Segundo" : "Laboratorio");
    if (!modo("sem_id")) {
      s->addonIdentidade = i == 2 && modo("outro_id") ? 72 : 71;
      strcpy(s->addonChave, i == 2 && modo("outra_chave") ? "segunda-fixture" : "grupo-fixture");
    }
    strcpy(s->bingeGroup, i == 2 ? "H" : "G");
    strcpy(s->container, "mkv");
    strcpy(s->audioIdiomas, ingles ? "en" : "pt-BR");
    snprintf(s->arquivo, sizeof s->arquivo,
             "Show.S01E%02d.%s%dp.WEB-DL.HEVC.%s.EAC3.5.1.%s-%s.mkv",
             ep, edicao, s->altura, faixa, ingles ? "ENG" : "PTBR", release);
    snprintf(s->rotulo, sizeof s->rotulo, "S01E%02d %s%dp WEB-DL HEVC %s EAC3 5.1 %s %s",
             ep, edicao, s->altura, faixa, ingles ? "English" : "PT-BR", release);
    assert(stream_audio_tem(s, "pt") == !ingles && !stream_e_mp4(s));
    if (ingles) assert(stream_audio_tem(s, "en"));
    if (*edicao) assert(stream_edicao(s) && !strncmp(edicao, stream_edicao(s), strlen(edicao) - 1));
    fontepref_lancamento(s, lancamento[i], sizeof lancamento[i]);
    fontepref_trilha(s, audio[i], sizeof audio[i]);
    assert(!strncmp(lancamento[i], i == 2 ? "out|" : "lab|", 4));
    assert(strstr(lancamento[i], "|webdl|hevc|"));
    assert(!!strstr(lancamento[i], "|hdr") == hdr);
    if (!ingles) assert(!strcmp(audio[0], audio[i]));
  }
  assert(!stream_outro_corte(&oferta[0], &oferta[1]));
  assert(stream_outro_corte(&oferta[0], &oferta[2]) == (modo("estendida") || modo("cinema")));
  assert((oferta[0].addonIdentidade != oferta[2].addonIdentidade) == modo("outro_id"));
  assert(!!strcmp(oferta[0].addonChave, oferta[2].addonChave) == modo("outra_chave"));
  assert((!oferta[0].addonIdentidade && !oferta[0].addonChave[0]) == modo("sem_id"));
  assert((!strcmp(lancamento[0], lancamento[1])) == (origemLab == 1080));
  assert(strcmp(lancamento[0], lancamento[2]) && strcmp(lancamento[1], lancamento[2]));
}

void ensaioBuscar(const char *id, const char *tipo) {
  assert(!strcmp(id, alvoLab) && !strcmp(tipo, "series"));
  buscas++;
  assert(buscas == 1);
  int n = (int)strlen(ordem);
  assert(n > 0 && n <= 3);
  for (int i = 0; i < n; ++i) {
    int k = ordem[i] - 'A';
    assert(k >= 0 && k < 3 && strchr(ordem, ordem[i]) == ordem + i);
    listaLab[i] = oferta[k];
  }
  stream_definir_lista(listaLab, n);
  assert(stream_n() == n && stream_lista_do_alvo(alvoLab));
}

// Cada oferta tem seu próprio hash. Até o arquivo errado abriria, se pedido.
int nextServico(int servico, const char *hash, int arquivo, char *url, unsigned tam, int *fora) {
  int i = arquivo - 6;
  assert(servico == DEBRID_RD && i >= 0 && i < 3 && !strcmp(hash, oferta[i].infoHash));
  if (fora) *fora = 0;
  if (!atomic_fetch_add(&sondas, 1)) primeira = i;
  ultima = i;
  snprintf(url, tam, "https://fixture.invalid/%c.mkv", 'A' + i);
  return 1;
}
int nextCache(const char *hash, int arquivo, char *url, unsigned tam, int *fora) {
  return nextServico(DEBRID_RD, hash, arquivo, url, tam, fora);
}
int nextVideo(const char *url) {
  char letra;
  assert(sscanf(url, "https://fixture.invalid/%c.mkv", &letra) == 1);
  entregue = letra - 'A';
  assert(entregue >= 0 && entregue < 3 && strchr(ordem, letra));
  entregas++;
  return 1;
}

static void configurar(const char *dir) {
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  intro_definir_buscador(semIntro);
  char path[512];
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  FILE *f = fopen(path, "w"); assert(f);
  fprintf(f, "escolherFonteManual %d\nproximoAutoLocal 0\nfonteGrupoLocal 0\n"
             "classifPlayerLocal 1\nfontePrioridadeLocal %d\n", !manualLab, doAddon ? 3 : 0);
  assert(!fclose(f));
  ajustes_iniciar(); ajustes_dir(dir);
  assert(ajustes_fonte_manual() == manualLab && ajustes_proximo_auto() && ajustes_fonte_grupo() == !doAddon);
  assert(ajustes_fonte_prioridade() == (doAddon ? 3 : 0) && ajustes_fonte_primeira() == doAddon);
  if (modo("hdr")) stream_definir_tela(1, 0);
  perfis_manter_ativo();
  assert(!perfis_precisa_escolher() && perfis_ativo() == 1);
  perfilSessaoAplicada = perfis_sessao_geracao();
  fontepref_definir_perfil(1); fontepref_configurar(1, 3600, 1, 1);
  fontefalha_dir(dir);
  assert(fontefalha_definir_provedores(politicaLab) && fontefalha_ativa() == politicaLab);
  debrid_habilitar(1);
  debrid_definir_chave("realdebrid", "fixture-rd");
  assert(debrid_servico_disponivel(DEBRID_RD));
  CatItem titulo = {0};
  CatEp eps[2] = {{0}};
  strcpy(titulo.imdb, serieLab); strcpy(titulo.tipo, "series"); strcpy(titulo.titulo, "Show");
  titulo.temporada = titulo.episodio = titulo.nTemporadas = titulo.temporadas[0] = 1;
  eps[0].temporada = eps[1].temporada = 1;
  eps[0].episodio = 1; eps[1].episodio = 2;
  cat_definir(&titulo, 1);
  cat_definir_episodios(0, eps, 2);
  assert(cat_episodios_finais(0, serieLab));
  tela = TELA_HOME;
}

static char rota(int i) { return i < 0 ? '-' : 'A' + i; }
int main(int argc, char **argv) {
  assert(argc == 6 || argc == 7);
  controle = argc == 7 ? argv[6] : "";
  doAddon = modo("addon");
  assert(!*controle || doAddon || modo("estendida") || modo("cinema") || modo("igual") ||
         modo("ingles") || modo("hdr") || modo("provedor") || modo("outro_id") ||
         modo("outra_chave") || modo("sem_id"));
  setvbuf(stdout, NULL, _IONBF, 0);
  origemLab = atoi(argv[1]); ordem = argv[2]; manualLab = atoi(argv[3]);
  politicaLab = atoi(argv[4]); memoriaLab = atoi(argv[5]);
  assert(origemLab == 1080 || origemLab == 2160);
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && strstr(dir, "nuvio-"));
  configurar(dir);
  publicarOferta();
  if (memoriaLab) assert(fontepref_guardar(serieLab, &oferta[0]) == 1);
  assert(!!fontepref_do_titulo(serieLab) == memoriaLab);
  player_abrir(0, NULL); player_definir_episodio(1, 1);
  fontepref_tocando(serieLab, &oferta[0]);
  abrirProximoEpisodio(1, 2, 1);
  assert(aguardandoFonte == 1 && escolhaDoNext(serieLab, NULL, 0));
  Uint32 inicio = SDL_GetTicks();
  for (int i = 0; i < 3 || aguardandoFonte || fioFonteVivo; ++i) {
    assert(SDL_GetTicks() - inicio < 6000);
    app_atualizar(0, SDL_GetTicks());
    if (fioFonteVivo) SDL_Delay(1);
  }
  int t = 0, e = 0;
  player_episodio_atual(&t, &e);
  assert(player_aberto() && t == 1 && e == 2 && perfis_ativo() == 1);
  assert(consultas == !doAddon && buscas == 1 && stream_lista_do_alvo(alvoLab));
  int folha = !!stream_folha_aberta();
  int altura = entregue < 0 ? 0 : oferta[entregue].altura;
  int ep = entregue < 0 ? 0 : entregue == 0 ? 1 : 2;
  printf("\n%s%s %d %s %d %d %d %c %d %c %c %c %d %d %d\n",
         *controle ? "EXTRA " : "ROTA", controle, origemLab, ordem,
         manualLab, politicaLab, memoriaLab, rota(agrupada), sondas, rota(primeira),
         rota(ultima), rota(entregue), ep, altura, folha);
  assert(entregas + folha == 1);
  if (entregas) {
    assert(sondas && stream_atual() >= 0);
    assert(stream_item(stream_atual())->fileIdx == entregue + 6);
  }
  limparFonteVOD(); player_encerrar(); intro_desligar();
  return 0;
}
