// Página de filme, pedido CW e worker reais. O backend e a chegada
// síncrona da lista de fontes são controlados pelo laboratório.
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define sessao_logada lab_logada
#define desc_sessao_aberta lab_logada
#define sessao_usuario lab_conta
#define perfis_ativo lab_perfil
#define video_pronto lab_pronto
#define video_falhou lab_falha
#define video_duracao lab_duracao
#define video_url_atual lab_url
#define player_carregando lab_carregando
#define player_aberto lab_aberto
#define player_abrir lab_abrir
#define player_indice lab_indice
#define player_episodio_atual lab_episodio
#define player_definir_fonte lab_fonte
#define player_definir_retomada_fonte lab_ponto
#define player_retomar_decidido lab_retomar
#define addons_buscar lab_listar
#define addons_buscar_legendas lab_legendas
#include "app.c"

static const char *filme = "tt7000001";
static const char *caso, *fase;
static int porta, abertoLab, prontoLab, erroLab, explicito, entregas;
static double pontoLab;
static char rota[3][256];
static Stream fontes[2], salva;
static int qtd = 2;
void lab_saida_filme(void);

int lab_logada(void) { return 1; }
int lab_indice(void) { return 0; }
int lab_perfil(void) { return 1; }
const char *lab_conta(void) { return "perfil-ficticio"; }
int lab_aberto(void) { return abertoLab; }
int lab_pronto(void) { return prontoLab; }
int lab_falha(void) { return erroLab; }
int lab_carregando(void) { return !prontoLab; }
double lab_duracao(void) { return prontoLab ? 7200.0 : 0; }
void lab_episodio(int *t, int *e) { *t = *e = 0; }
void lab_ponto(double p) { pontoLab = p; }
void lab_retomar(const char *id) { explicito = id && !strcmp(id, filme); }
const char *lab_url(void) { return entregas ? rota[entregas-1] : ""; }
void lab_abrir(int i, const char *url) {
  assert(!i && !url);
  rv_player_origem(NULL, NULL, 0);
  abertoLab = 1;
}
void lab_fonte(const char *url) {
  rv_player_origem(NULL, NULL, 0);
  if (!url || !*url) return;
  assert(entregas < 3 && strlen(url) < sizeof rota[0]);
  strcpy(rota[entregas++], url);
}
void lab_listar(const char *id, const char *tipo) {
  assert(!strcmp(id, filme) && !strcmp(tipo, "movie"));
  stream_definir_lista(fontes, qtd);
}
void lab_legendas(const char *id, const char *tipo) { (void)id; (void)tipo; }
static int eh(const char *c) { return !strcmp(caso, c); }
static int etapa(const char *e) { return !strcmp(fase, e); }

static void montar(Stream *s, int altura, const char *nome) {
  int alternativa = altura == 2160 && etapa("volta");
  memset(s, 0, sizeof *s);
  s->altura = altura; s->mp4 = 1;
  snprintf(s->url, sizeof s->url, "http://127.0.0.1:%d/%s", porta, nome);
  strcpy(s->provedor, "Laboratorio");
  snprintf(s->rotulo, sizeof s->rotulo, "Filme %dp WEB-DL", altura);
  snprintf(s->arquivo, sizeof s->arquivo, "Filme.2026.%s.%dp.WEB-DL.HEVC.DDP5.1.PT-BR-LAB.mp4",
           alternativa && eh("edicao") ? "Extended" : "Theatrical", altura);
  strcpy(s->descricao, s->arquivo);
  strcpy(s->audioIdiomas, alternativa && eh("idioma") ? "en" : "pt");
  s->filtroLido = 1;
  s->filtro.valores[FONTEFILTRO_VISUAL] = fontefiltro_valores(FONTEFILTRO_VISUAL,
    alternativa && eh("hdr") ? "HDR" : alternativa && eh("incerta") ? "" : "SDR");
  s->filtro.valores[FONTEFILTRO_CANAIS] = fontefiltro_valores(FONTEFILTRO_CANAIS,
    alternativa && eh("canais") ? "2.0" : "5.1");
  s->filtro.valores[FONTEFILTRO_AUDIO] = fontefiltro_valores(FONTEFILTRO_AUDIO, "DD+");
  s->filtro.valores[FONTEFILTRO_ENCODE] = fontefiltro_valores(FONTEFILTRO_ENCODE, "HEVC");
  assert(s->filtro.valores[FONTEFILTRO_CANAIS] && s->filtro.valores[FONTEFILTRO_AUDIO]);
}

static int ler(void) {
  assert(fontevolta_pegar(filme, lab_conta(), 1, SDL_GetTicks(), &salva));
  return rv_origem(filme, lab_conta(), 1, salva.url);
}

static void configurar(int maxima, int preparar) {
  const char *dir = getenv("NUVIO_DADOS");
  assert(dir && *dir);
  char path[1024];
  snprintf(path, sizeof path, "%s/ajustes.txt", dir);
  FILE *f = fopen(path, "w"); assert(f);
  if (maxima) fputs("fontePrioridadeLocal 1\n", f);
  if (preparar) fputs("fontePrepararLocal 0\n", f);
  assert(fclose(f) == 0);
  dados_iniciar(dir); assert(!strcmp(dados_dir(), dir));
  ajustes_iniciar(); ajustes_dir(dir); fontefalha_dir(dir);
  assert(ajustes_fonte_prioridade() == maxima && ajustes_link_reusar());
  assert(!ajustes_fonte_manual() && !ajustes_fonte_primeira() && !fontefalha_ativa());
  assert(preparoAtivo() == preparar);
  fontepref_definir_perfil(1);
  fontepref_configurar(ajustes_fonte_grupo(), 0, ajustes_fonte_grupo(), ajustes_fonte_grupo_sessoes());
  fontevolta_definir_arquivo(dados_ler, dados_gravar, dados_apagar);
  fontevolta_configurar(1, ajustes_link_prazo_s());
  fontesmortas_definir_escopo(lab_conta(), 1); fontesmortas_iniciar();
  perfilSessaoAplicada = perfis_sessao_geracao();
  CatItem c = {0};
  strcpy(c.tipo, "movie"); strcpy(c.imdb, filme); strcpy(c.titulo, "Filme");
  c.progresso = 40;
  cat_definir(&c, 1);
  montar(&fontes[0], 1080, "hd.mp4");
  montar(&fontes[1], 2160, etapa("inicial") ? "origem.mp4?token=velho" :
         etapa("recuo") || eh("marcada") ? "origem.mp4?token=novo" : "outra.mp4");
  if ((etapa("recuo") && eh("so_sonda")) || (etapa("volta") && eh("sem_4k"))) qtd = 1;
}

static void sonda(int estado) {
  Uint32 t = SDL_GetTicks();
  while (fontevolta_conferencia() == FV_CONFERINDO && SDL_GetTicks()-t < 8000) SDL_Delay(1);
  assert(fontevolta_conferencia() == estado);
}

static void aguardar(int soJob) {
  Uint32 t = SDL_GetTicks();
  while ((fioFonteVivo || (!soJob && aguardandoFonte)) && SDL_GetTicks()-t < 12000) {
    SDL_Delay(1);
    if (soJob) processarFonteJob(); else app_atualizar(0, SDL_GetTicks());
  }
  assert(!fioFonteVivo && (soJob || !aguardandoFonte));
}

static int altura(void) {
  if (!strcmp(lab_url(), fontes[0].url)) return 1080;
  if (!strcmp(lab_url(), fontes[1].url)) return 2160;
  return 0;
}

static void abrir_ficha(void) {
  HomeItem it = {0};
  it.indice = 0; it.titulo = "Filme"; it.arte = ""; it.genero = ""; it.meta = "";
  detail_abrir(&it);
  assert(detail_aberto() && detail_ciclo() && detail_indice() == 0);
}

static void acionar(void) {
  // Mesmo vínculo de alvo e perfil do cartão em app.c.
  cwRetomar = 1;
  cwVincular(cwCapturar(cat_item(0), SDL_GetTicks(), 1));
  assert(cwPedidoValido());
  detail_pedir_reproduzir();
  rotearDetalhe();
  assert(abertoLab && explicito && !cwPedido.ativo);
}

static void fechar(void) {
  prontoLab = 1; erroLab = 0;
  lab_saida_filme();
}

int main(int argc, char **argv) {
  assert(argc == 5);
  fase = argv[1]; caso = argv[2];
  int maxima = atoi(argv[3]); porta = atoi(argv[4]);
  int preparar = etapa("volta") && !eh("padrao");
  int antecipar = preparar && !eh("mesmo_quadro");
  configurar(maxima, preparar);
  if (etapa("inicial")) {
    abrir_ficha(); acionar(); aguardar(0);
    assert(altura() == 2160 && entregas == 1 && fonteJob.tipo == FJOB_ADDON);
    fechar();
    assert(ler() == RV_AUTO_4K);
    puts("ETAPA origem_automatica");
    return 0;
  }
  if (etapa("recuo")) {
    assert(ler() == RV_AUTO_4K);
    if (eh("legado_4k")) fontevolta_guardar(filme, lab_conta(), 1, &salva, 0, SDL_GetTicks());
    abrir_ficha(); acionar();
    assert(entregas == 1 && !strcmp(lab_url(), salva.url) && voltaAtiva);
    sonda(FV_FALHOU);
    erroLab = !eh("so_sonda");
    fonteFalhaPos = 120;
    vigiarFonteGuardada();
    assert(pontoLab == 120 && aguardandoFonte == 1);
    erroLab = 0;
    if (eh("lista_reposta")) stream_definir_lista(fontes, qtd);
    aguardar(0);
    assert(altura() == 1080 && entregas == 2 && fonteJob.tipo == FJOB_ADDON);
    if (eh("perfil_trocado")) perfis_invalidar_sessao();
    if (eh("manual_depois")) {
      rv_player_origem(NULL, NULL, 0);
      assert(fontepref_guardar(filme, &fontes[0]));
    }
    fechar();
    int marca = ler();
    assert(marca == ((eh("legado_4k") || eh("so_sonda") || eh("perfil_trocado") ||
                      eh("lista_reposta") || eh("manual_depois")) ? 0 : RV_RECUO_HD));
    printf("ETAPA recuo_%d\n", marca);
    return 0;
  }
  assert(etapa("volta"));
  if (eh("legado_hd")) {
    assert(ler() == RV_RECUO_HD);
    fontevolta_guardar(filme, lab_conta(), 1, &salva, 0, SDL_GetTicks());
  }
  if (eh("manual")) assert(fontepref_guardar(filme, &fontes[0]));
  int origem = ler();
  assert(salva.altura == 1080);
  abrir_ficha();
  if (antecipar) {
    // Um ciclo extra com a página aberta, antes de entregar o pedido.
    rotearDetalhe();
    aguardar(1);
    if (eh("lista_trocada")) stream_definir_lista(fontes, qtd);
    if (eh("vencido")) preparo.quando -= FA_PREPARADA_VALE_MS + 5;
  }
  int pronta = preparo.tem && preparo.idx >= 0 ? stream_item(preparo.idx)->altura : 0;
  acionar();
  int emCurso = preparoRodando;
  aguardar(0);
  int primeira = altura();
  assert(entregas == 1);
  if (eh("pronta") || eh("erro_video")) {
    assert(pronta == 2160 && primeira == 2160 && rv.estado == RV_PROMOVIDA);
    assert(ler() == RV_RECUO_HD);
  } else {
    assert(primeira == 1080);
    sonda(FV_OK);
  }
  if (eh("erro_video")) {
    erroLab = 1;
    fonteFalhaPos = 120;
    tentarProximaFonteVOD();
    assert(entregas == 2 && altura() == 1080 && pontoLab == 120);
    assert(fontesmortas_idade(&fontes[1]) >= 0 && fontesmortas_idade(&fontes[0]) < 0);
    sonda(FV_OK);
  }
  if (eh("marcada") || eh("apos_erro")) assert(fontesmortas_idade(&fontes[1]) >= 0);
  printf("TEMP %s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
         maxima ? "maxima" : "equilibrio", caso, origem, antecipar, pronta, emCurso,
         primeira, altura(), entregas, (int)pontoLab, fontesmortas_idade(&fontes[1]) >= 0);
  return 0;
}
