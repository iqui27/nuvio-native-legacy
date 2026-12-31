// O pedido passa por app.c e pelas rotinas reais de catálogo, perfil,
// preferência, abertura do player e verificação de fontes. O teste emite
// o gesto da Home e controla os dados remotos e a entrada do decodificador.
#ifdef NDEBUG
#error "O ensaio exige asserções ativas"
#endif
#define avisos_atualizar proximoAvisos
#ifdef PROXIMO_ORIGINAL
#include "app_next_manual.c"
#else
#define sessao_logada proximoLogada
#define desc_sessao_aberta proximoDesc
#define addons_buscar proximoBuscar
#define addons_buscar_legendas proximoLegendas
#define home_pediu_tocar proximoTocar
#define home_item_focado proximoItem
#include "fontepref.h"
static int observarGrupo(const char *id);
#define fontepref_binge_tocando observarGrupo
#include "../src/app.c"
#undef fontepref_binge_tocando
#include "intro.h"
#include <assert.h>
#include <stdatomic.h>
#endif

void proximoAvisos(float dt, Uint32 agora) { (void)dt; (void)agora; }

#ifndef PROXIMO_ORIGINAL
static const char serie[] = "tt4000020";
static const char alvo[] = "tt4000020:1:2";
static const char pacote[] = "0123456789abcdef0123456789abcdef01234567";
static CatItem tituloLab;
static CatEp episodiosLab[3];
static const char *caso, *ordemLab;
static char buscado[80];
static int gesto, buscasLab, buscasFicha, videoEp, videosLab, guardarLab, manualLab, politicaLab;
static atomic_int sondasLab, primeiroEp, ultimoEp;
static int grupoEp, prioridadeLab, gruposLab;

// Observe a decisão que o app consumiu. Nenhuma segunda escolha na bancada.
static int observarGrupo(const char *id) {
  int i = fontepref_binge_tocando(id);
  grupoEp = i < 0 ? 0 : stream_item(i)->fileIdx - 5;
  gruposLab++;
  return i;
}

int proximoLogada(void) { return 1; }
int proximoDesc(void) { return 1; }
int proximoTocar(void) { int v = gesto; gesto = 0; return v; }
int proximoItem(HomeItem *it) {
  *it = (HomeItem){.indice = 0, .rect = {96, 160, 420, 260},
                   .titulo = tituloLab.titulo, .meta = tituloLab.meta};
  return 1;
}
static int semIntro(const char *url, char **body, int *status) {
  (void)url; *body = NULL; *status = 204; return 204;
}
void proximoLegendas(const char *id, const char *tipo) { (void)id; (void)tipo; }
static Stream arquivoLab(int e) {
  Stream s = {0};
  s.altura = 2160; s.emCache = 1; s.arquivoReal = 1; s.fileIdx = e + 5;
  strcpy(s.provedor, "Laboratorio");
  strcpy(s.rotulo, "2160p WEB-DL HEVC");
  strcpy(s.bingeGroup, "lab|2160p|web");
  strcpy(s.infoHash, pacote);
  snprintf(s.arquivo, sizeof s.arquivo, "Show.S01E%02d.2160p.WEB-DL.HEVC-LAB.mkv", e);
  return s;
}
void proximoBuscar(const char *id, const char *tipo) {
  assert(!strcmp(tipo, "series"));
  snprintf(buscado, sizeof buscado, "%s", id);
  buscasLab++;
  // A página pode antecipar a lista sem o player pedir reprodução.
  if (!player_aberto()) buscasFicha++;
  int n = (int)strlen(ordemLab);
  assert(n > 0 && n <= 3);
  Stream listaLab[3];
  for (int i = 0; i < n; i++) {
    int e = ordemLab[i] - '0';
    assert(e >= 1 && e <= 3);
    listaLab[i] = arquivoLab(e);
  }
  stream_definir_lista(listaLab, n);
  assert(stream_n() == n && stream_lista_do_alvo(id));
}

// O servidor responderia com sucesso mesmo para o episódio errado. A
// proteção deve vir do aplicativo antes de gastar a primeira tentativa.
int nextServico(int servico, const char *hash, int arquivo, char *url, unsigned tam, int *fora) {
  (void)servico;
  assert(!strcmp(hash, pacote) && arquivo >= 6 && arquivo <= 8);
  if (fora) *fora = 0;
  int e = arquivo - 5;
  if (!atomic_fetch_add(&sondasLab, 1)) primeiroEp = e;
  ultimoEp = e;
  snprintf(url, tam, "https://fixture.invalid/episode-%d.mp4", e);
  return 1;
}
int nextCache(const char *hash, int arquivo, char *url, unsigned tam, int *fora) {
  return nextServico(DEBRID_RD, hash, arquivo, url, tam, fora);
}
int nextVideo(const char *url) {
  assert(sscanf(url, "https://fixture.invalid/episode-%d.mp4", &videoEp) == 1);
  videosLab++;
  return 1; // Só registra a entrega. Nenhum frame é simulado.
}

static int eh(const char *nome) { return !strcmp(caso, nome); }
static void publicarEpisodios(void) {
  cat_definir_episodios(0, episodiosLab, eh("fim") ? 1 : 3);
  assert(cat_episodios_finais(0, serie));
}

static void configurarLab(const char *dir) {
  dados_iniciar(dir);
  assert(!strcmp(dados_dir(), dir));
  intro_definir_buscador(semIntro);
  char path[512];
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  FILE *f = fopen(path, "w"); assert(f);
  fprintf(f, "escolherFonteManual %d\nproximoAutoLocal 0\nfonteGrupoLocal 0\n"
             "classifPlayerLocal 1\nfontePrioridadeLocal %d\n", !manualLab, prioridadeLab);
  assert(!fclose(f));
  ajustes_iniciar(); ajustes_dir(dir);
  assert(ajustes_fonte_manual() == manualLab && ajustes_proximo_auto());
  assert(ajustes_fonte_prioridade() == prioridadeLab && perfis_ativo() == 1);
  assert(ajustes_fonte_primeira() == (prioridadeLab == 3));
  assert(ajustes_fonte_grupo() == (prioridadeLab != 3));
  // Simule uma preferência que já existia antes dos ajustes do quadro.
  // O app a desliga em Do add-on, mesmo com E1 tocando no mesmo grupo.
  fontepref_definir_perfil(1); fontepref_configurar(1, 3600, 1, 1);
  fontefalha_dir(dir);
  assert(fontefalha_definir_provedores(politicaLab) && fontefalha_ativa() == politicaLab);
  debrid_habilitar(1);
  debrid_definir_chave("realdebrid", "fixture-rd");
  assert(debrid_servico_disponivel(DEBRID_RD));
  strcpy(tituloLab.imdb, serie); strcpy(tituloLab.tipo, "series");
  strcpy(tituloLab.titulo, "Show");
  tituloLab.temporada = tituloLab.nTemporadas = tituloLab.temporadas[0] = 1;
  tituloLab.episodio = eh("retomar") ? 2 : 1;
  tituloLab.progresso = eh("retomar") ? 35 : 100;
  for (int i = 0; i < 3; i++) {
    episodiosLab[i].temporada = 1; episodiosLab[i].episodio = i + 1;
  }
  cat_definir(&tituloLab, 1);
  tela = TELA_HOME;
  perfis_manter_ativo();  // Home de quem já escolheu o perfil.
  assert(!perfis_precisa_escolher());
  perfilSessaoAplicada = perfis_sessao_geracao();
  Stream anterior = arquivoLab(1);
  if (guardarLab) assert(fontepref_guardar(serie, &anterior) == 1);
  assert(!!fontepref_do_titulo(serie) == guardarLab);
}

static void abrirLab(void) {
  int atrasada = eh("tardio") || eh("perfil") || eh("sessao");
  if (!atrasada) publicarEpisodios();
  if (eh("proximo")) {
    Stream anterior = arquivoLab(1);
    player_abrir(0, NULL); player_definir_episodio(1, 1);
    fontepref_tocando(serie, &anterior);
    abrirProximoEpisodio(1, 2, 1);
    assert(aguardandoFonte == 1 && escolhaDoNext(serie, NULL, 0));
  } else {
    gesto = 1;
    app_atualizar(0, SDL_GetTicks());
    assert(!gesto);
    if (atrasada) {
      assert(cwEspera == 1 && !player_aberto() && !buscasLab);
      uint64_t g = perfis_sessao_geracao();
      if (eh("perfil")) perfis_definir_ativo(2);
      if (eh("sessao")) perfis_invalidar_sessao();
      // A tela já conhece o novo perfil. Não abrir a descoberta de conta.
      if (!eh("tardio")) {
        assert(!perfis_sessao_atual(g));
        perfilSessaoAplicada = perfis_sessao_geracao();
      }
      publicarEpisodios();
    }
  }
  Uint32 inicio = SDL_GetTicks();
  for (int i = 0; i < 3 || aguardandoFonte || fioFonteVivo; i++) {
    assert(SDL_GetTicks() - inicio < 6000);
    app_atualizar(0, SDL_GetTicks());
    if (fioFonteVivo) SDL_Delay(1);
  }
}

int main(int argc, char **argv) {
  assert(argc == 7);
  setvbuf(stdout, NULL, _IONBF, 0);
  caso = argv[1]; manualLab = atoi(argv[2]); guardarLab = atoi(argv[3]);
  ordemLab = argv[4]; politicaLab = atoi(argv[5]); prioridadeLab = atoi(argv[6]);
  assert(eh("proximo") || eh("continuar") || eh("retomar") || eh("tardio") ||
         eh("perfil") || eh("sessao") || eh("fim"));
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && strstr(dir, "nuvio-"));
  configurarLab(dir); abrirLab();
  int t = 0, e = 0;
  if (player_aberto()) player_episodio_atual(&t, &e);
  int cancelado = eh("perfil") || eh("sessao") || eh("fim");
  int temE2 = !!strchr(ordemLab, '2');
  int deveTocar = !cancelado && temE2 && (!manualLab || (eh("proximo") && prioridadeLab != 3));
  int deveAbrirFolha = !cancelado && !deveTocar;
  int folha = stream_folha_aberta();
  int usaGrupo = eh("proximo") && prioridadeLab != 3;
  printf("PROX %s %d %d %s %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
         caso, manualLab, guardarLab, ordemLab, politicaLab, prioridadeLab,
         perfis_ativo(), buscasLab - buscasFicha, buscasFicha, t, e, gruposLab, grupoEp,
         sondasLab, primeiroEp, ultimoEp, videoEp, folha);
  assert(perfis_ativo() == (eh("perfil") ? 2 : 1));
  if (cancelado) {
    assert(!player_aberto() && buscasLab == buscasFicha && !cwEspera);
  } else {
    assert(player_aberto() && t == 1 && e == 2);
    assert(buscasLab && !strcmp(buscado, alvo) && stream_lista_do_alvo(alvo));
    assert(!strcmp(cat_item(player_indice())->imdb, serie));
  }
  assert(videosLab == deveTocar && videoEp == 2 * deveTocar);
  assert(sondasLab == deveTocar && primeiroEp == 2 * deveTocar && ultimoEp == primeiroEp);
  assert(!!folha == deveAbrirFolha);
  // Mesmo que a fila automática corrija a sugestão depois, o grupo que
  // a busca encontrou precisa ser o do episódio novo ou ficar sem par.
  assert(gruposLab == usaGrupo && grupoEp == 2 * (usaGrupo && temE2));
  limparFonteVOD(); player_encerrar(); intro_desligar();
  return 0;
}
#endif
