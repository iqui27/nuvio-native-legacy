// Executa o gate e o cache da ficha de app.c com o roteador real. O relógio,
// os lotes de fontes e as fronteiras de rede são controlados pelo teste.
#define SDL_MAIN_HANDLED
#include "../src/app.c"
#include "../src/fonteauto.h"
#include <assert.h>

static const char alvoTeste[] = "tt1234567:1:1";
static const char baseTeste[] = "tt1234567";
static CatItem tituloTeste = { .imdb = "tt1234567", .tipo = "series" };
static AddonAba abasTeste[2];
static FonteFalhaCandidata candidatas[2];
static Stream amostra[2];
static unsigned rev, revAbas, listaTeste = 42, consultas;
static int perfilTeste = 1, episodioTeste = 1, parcial = 1, totalTeste = 1, alta = 1;
static int prazoTeste = 5000, manual, memoria, servidor, extras, trocaTeste, canal, ligado = 1;
static int idiomaTeste, ocultarTeste;
static uint64_t configTeste = 1;
static Uint32 relogio;

Uint32 SDL_GetTicks(void) { return relogio; }
int player_aberto(void) { return 0; }
int player_mini_ativo(void) { return 0; }
int player_quer_sair(void) { return 0; }
const char *player_id_canal(void) { return canal ? "canal" : ""; }
int player_indice(void) { return 0; }
void player_episodio_atual(int *t, int *e) { *t = 1; *e = episodioTeste; }
int detail_aberto(void) { return 1; }
int detail_indice(void) { return 0; }
int detail_ep_foco(int *t, int *e) { player_episodio_atual(t, e); return 1; }
const CatItem *cat_item(int i) { (void)i; return &tituloTeste; }
int cat_id_stream(int i, int t, int e, char *dst, unsigned n) {
  (void)i; snprintf(dst, n, "%s:%d:%d", baseTeste, t, e); return 1;
}
int stream_folha_aberta(void) { return 0; }
int stream_lista_do_alvo(const char *s) { return !strcmp(s, alvoTeste); }
int stream_lista_do_alvo_atual(void) { return 1; }
int stream_preferida(void) { return -1; }
int stream_n(void) { return totalTeste; }
const Stream *stream_item(int i) { return i >= 0 && i < totalTeste ? &amostra[i] : NULL; }
int stream_automatico_disponivel(int i) { return i >= 0 && i < totalTeste; }
Uint32 stream_idade_ms(void) { return 100; }
unsigned stream_lista_geracao(void) { return listaTeste; }
unsigned stream_lista_revisao(void) { return rev; }
uint64_t stream_preparo_config_atual(void) { return configTeste; }
int servidores_casamento_ativo(void) { return servidor; }
int addons_origem_extra_ativa(void) { return extras; }
int addons_busca_parcial(void) { return parcial; }
unsigned addons_parcial_rev(void) { return revAbas; }
AddEstado addons_estado(void) { return parcial ? ADD_BUSCANDO : ADD_PRONTO; }
int addons_parcial_abas(AddonAba *dst, int max) {
  assert(max >= 2); memcpy(dst, abasTeste, sizeof abasTeste); return 2;
}
void addons_drenar(void) {
  if (trocaTeste == 1) totalTeste++;
}
const FontePref *fontepref_memoria(const char *base) {
  static FontePref fp; assert(!strcmp(base, baseTeste)); return memoria ? &fp : NULL;
}
uint64_t perfis_sessao_geracao(void) { return (uint64_t)perfilTeste; }
int perfis_sessao_atual(uint64_t g) { return g == (uint64_t)perfilTeste; }
int perfis_sessao_travar(uint64_t g) { return perfis_sessao_atual(g); }
void perfis_sessao_destravar(void) {}
int perfis_ativo(void) { return perfilTeste; }
const char *sessao_usuario(void) { return ""; }
void debrid_contexto_capturar(DebridContexto *c) { memset(c, 0, sizeof *c); }
int debrid_servico_disponivel(int i) { return i == 0 || i == 1; }
unsigned fonteregra_versao(void) { return 0; }
int ajustes_fonte_preparar(void) { return ligado; }
int ajustes_fonte_ocultar(int regra) { return regra == 0 && ocultarTeste; }
int ajustes_fonte_idioma_audio(void) { return idiomaTeste; }
int ajustes_fonte_precarregar(void) { return 0; }
int ajustes_fonte_manual(void) { return manual; }
int ajustes_fonte_prazo_ms(void) { return prazoTeste; }
int ajustes_fonte_primeira(void) { return 0; }
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
static int ordemTeste, inverterTeste;
int ajustes_fonte_ordem_uso(void) { return ordemTeste; }
int fonteregra_ordem_rank(const char *nome) {
  int a = !strcmp(nome, "addon-a");
  return inverterTeste ? a : !a;
}
int ajustes_fonte_prioridade(void) { return 0; }
int ajustes_fonte_hdr(void) { return 0; }
int ajustes_fonte_conferir_varias(void) { return 0; }
int ajustes_fonte_tocar_conferindo(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_buffer_preset(void) { return 0; }
int ajustes_cache_seek_mb(void) { return 0; }
const char *ajustes_qualidade(void) { return ""; }

int stream_falha_previa_parcial(FonteFalhaSessao *s, unsigned geracao, int *idx, int *serv, int *q) {
  FonteFalhaRota r;
  assert(geracao == listaTeste); consultas++;
  if (trocaTeste == 2) rev++;
  if (trocaTeste == 3) revAbas++;
  if (trocaTeste == 4) listaTeste++;
  if (trocaTeste == 5) perfilTeste++;
  if (fontefalha_proxima(s, candidatas, totalTeste, 0, &r) != FONTEFALHA_PROXIMA) return 0;
  *idx = r.indice; *serv = r.servico; *q = alta;
  return 1;
}
int stream_falha_aplicar_sessao(int i, unsigned g, int serv, const char *url, uint64_t p) {
  assert(i == 0 && g == listaTeste && serv == 0 && perfis_sessao_atual(p) && url[0]); return 1;
}

static FonteFalhaSessao *previa(void) {
  relogio += 300;
  return previaFalhaParcial(alvoTeste, baseTeste, 0);
}

static void testarBloqueios(void) {
  assert(!previaFalhaParcial("tt1234567:1:2", baseTeste, 0));
  prazoTeste = -1; assert(!previa()); prazoTeste = 0;
  canal = 1; assert(!previa()); canal = 0;
  manual = 1; assert(!previa()); manual = 0;
  memoria = 1; assert(!previa()); memoria = 0;
  servidor = 1; assert(!previa()); servidor = 0;
  strcpy(buscaNextAlvo, alvoTeste); assert(!previa()); buscaNextAlvo[0] = 0;
  assert(!consultas);
  alta = 0; assert(!previa()); alta = 1;
  assert(!previaFalhaParcial(alvoTeste, baseTeste, 0) && consultas == 1);
  // A segunda leva do próprio add-on ainda não chegou.
  abasTeste[0].estado = ADDON_ABA_BUSCANDO; assert(!previa());
  abasTeste[0].estado = ADDON_ABA_PRONTO;
  // A ordem do auto-play pode ser diferente da ordem da recuperação.
  ordemTeste = FR_ORDEM_ESTRITA; inverterTeste = 1;
  assert(!previa());
  inverterTeste = 0;
  FonteFalhaSessao *primeira = previa(); assert(primeira);
  fontefalha_sessao_liberar(primeira);
  ordemTeste = FR_ORDEM_DESEMPATE; assert(!previa());
  ordemTeste = FR_ORDEM_NAO;
  // A política do perfil pode inverter a ordem de instalação.
  assert(fontefalha_addon_mover(abasTeste[1].chave, -1));
  assert(!previa());
  abasTeste[1].estado = ADDON_ABA_FALHOU;
  extras = 1; assert(!previa()); extras = 0;
  FonteFalhaSessao *s = previa(); assert(s); fontefalha_sessao_liberar(s);
  abasTeste[1].estado = ADDON_ABA_BUSCANDO;
  assert(fontefalha_addon_mover(abasTeste[0].chave, -1));
  // A chegada à fila precede a publicação na tela. Uma revisão, mudança
  // de perfil ou troca da lista também invalida a decisão antes do worker.
  for (trocaTeste = 1; trocaTeste <= 5; trocaTeste++) {
    assert(!previa()); totalTeste = 1;
  }
  trocaTeste = 0;
  candidatas[0].nativa = 0; assert(!previa()); candidatas[0].nativa = 1;
  prazoTeste = 5000;
}

static void testarRecuperacao(void) {
  FonteFalhaSessao *p = previa();
  assert(p && fontefalha_lista_parcial(p) && !fontefalha_tentativas(p));
  FonteFalhaSessao *s = fontefalha_sessao_clonar(p);
  fontefalha_sessao_liberar(p);
  assert(s && fontefalha_lista_parcial(s));
  FonteFalhaRota r;
  // O topo mudou antes da cópia do worker. Nem sequer reservar a outra rota.
  assert(fontefalha_proxima(s, &candidatas[1], 1, 1, &r) == FONTEFALHA_ESPERAR);
  assert(!fontefalha_tentar(s, &candidatas[1], 0) && !fontefalha_tentar(s, &candidatas[0], 1));
  assert(!fontefalha_tentativas(s));
  assert(fontefalha_proxima(s, candidatas, 2, 0, &r) == FONTEFALHA_PROXIMA);
  assert(r.indice == 0 && r.servico == 0 && fontefalha_tentar(s, candidatas, 0));
  assert(fontefalha_proxima(s, candidatas, 2, 1, &r) == FONTEFALHA_ESPERAR);
  assert(adotarPoliticaFonte(s, -1));
  totalTeste = 2;
  assert(!politicaPodeRetomar() && fontefalha_tentativas(s) == 1);
  parcial = 0;
  assert(politicaPodeRetomar() && !fontefalha_lista_parcial(s));
  assert(fontefalha_proxima(s, candidatas, 2, 1, &r) == FONTEFALHA_PROXIMA);
  assert(r.indice == 1 && r.servico == 0 && fontefalha_tentativas(s) == 1);
  fontefalha_sessao_liberar(s); fonteFalha = NULL;
  totalTeste = parcial = 1;
}

static void prepararLocal(void) {
  relogio += 300;
  assert(!previaFalhaParcial(alvoTeste, baseTeste, 1));
  assert(preparoRota.tem && !preparo.tem && !preparoRodando && !fioFonteVivo);
  assert(atomic_load(&fonteJob.estado) == FJOB_IDLE);
}
static void testarFichaParcial(void) {
  // Mesmo um hash já em cache e uma URL assinada ficam sem sonda. A
  // classificação não abre worker nem devolve uma sessão ao preparador.
  strcpy(amostra[0].infoHash, "hash");
  amostra[0].emCache = 1;
  prepararLocal();
  unsigned antes = consultas;
  FonteFalhaSessao *p = previaFalhaParcial(alvoTeste, baseTeste, 0);
  assert(p && !fontefalha_tentativas(p) && !preparoRota.tem && consultas == antes);
  fontefalha_sessao_liberar(p);
  assert(fontefalha_definir_provedores(0));
  prepararLocal();
  assert(preparoRota.servico == FONTEFALHA_DIRETA);
  amostra[0].infoHash[0] = 0; candidatas[0].nativa = 0; rev++;
  strcpy(amostra[0].url, "https://fixture.invalid/download?signature=test");
  prepararLocal();
  strcpy(buscaNextAlvo, alvoTeste); assert(!previa()); buscaNextAlvo[0] = 0;
  prazoTeste = -1; assert(!previa()); prazoTeste = 5000;
  for (int i = 0; i < 6; i++) {
    prepararLocal();
    antes = consultas;
    if (i == 0) rev++;
    if (i == 1) revAbas++;
    if (i == 2) listaTeste++;
    if (i == 3) configTeste++;
    if (i == 4) perfilTeste++;
    if (i == 5) relogio += 1100;
    p = previaFalhaParcial(alvoTeste, baseTeste, 0);
    assert(p && !fontefalha_tentativas(p) && consultas == antes + 1);
    fontefalha_sessao_liberar(p);
  }
  prepararLocal(); preparoInvalidar(); assert(!preparoRota.tem);
  ligado = 0; assert(!previaFalhaParcial(alvoTeste, baseTeste, 1) && !preparoRota.tem); ligado = 1;
  candidatas[0].nativa = 1; amostra[0].url[0] = 0;
  assert(fontefalha_definir_provedores(1));
}

static void guardar(void) {
  FonteJob *j = &fonteJob;
  memset(j, 0, sizeof *j);
  j->falha = fontefalha_sessao_nova(NULL, 3, -1); assert(j->falha);
  assert(fontefalha_tentar(j->falha, candidatas, 0));
  j->lembrada = -1; j->listaGeracao = listaTeste;
  j->preparoRodada = atomic_load(&preparoGeracao);
  j->sessaoPerfil = nv_perfil_sessao_ler();
  j->resultado = 0;
  j->falhaEstado = FONTEFALHA_PROXIMA;
  strcpy(j->url, "https://fixture.invalid/video");
  strcpy(j->id, alvoTeste);
  preparoContexto(&j->contexto);
  preparoGuardar(j);
  assert(!j->falha && preparo.tem);
}
static void testarFicha(void) {
  int idx;
  guardar();
  assert(preparoUsar(alvoTeste, -1, &idx) && idx == 0);
  assert(fontefalha_tentativas(fonteFalha) == 1 && !preparo.tem);
  fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  guardar(); perfilTeste++; preparoVigiar(); assert(!preparo.tem);
  guardar(); episodioTeste++; preparoVigiar(); assert(!preparo.tem); episodioTeste--;
  guardar(); ocultarTeste = 1; preparoVigiar(); assert(!preparo.tem);
  guardar(); idiomaTeste = 1; preparoVigiar(); assert(!preparo.tem);
  ling_local_audio("eng"); guardar(); ling_local_audio("por"); preparoVigiar(); assert(!preparo.tem);
  guardar(); ligado = 0; preparoVigiar(); assert(!preparo.tem);
}

static void testarFila(void) {
  // Compara a fila grande com a seleção de um item por vez, que dispensa
  // o vetor de índices usados. Inclui empates, grupos, teto e preferência.
  enum { N = 91 };
  long pontos[N];
  unsigned char acima[N], excl[N], usadas[N];
  signed char grupos[N];
  int rank[N], fila[N], um;
  for (int i = 0; i < N; i++) {
    pontos[i] = ((i * 7) % 17 - 8) * 3217L; rank[i] = (i * 13) % 7;
    acima[i] = i % 3 == 0; excl[i] = i % 13 == 0; grupos[i] = (i % 6) - 1;
  }
  for (int m = 0; m < 2; m++) for (int ordem = 0; ordem < 3; ordem++) {
    int n = fonteauto_fila_o(m, N, 12, pontos, acima, excl, grupos, rank, ordem, N, fila);
    memcpy(usadas, excl, sizeof usadas);
    for (int i = 0; i < n; i++) {
      assert(fonteauto_fila_o(m, N, 12, pontos, acima, usadas, grupos, rank, ordem, 1, &um) == 1);
      assert(fila[i] == um); usadas[um] = 1;
    }
    assert(!fonteauto_fila_o(m, N, 12, pontos, acima, usadas, grupos, rank, ordem, 1, &um));
  }
}

int main(int argc, char **argv) {
  assert(argc == 2);
  fontefalha_dir(argv[1]);
  assert(fontefalha_definir_provedores(1) && fontefalha_definir_addons(1));
  const char *chaves[2];
  for (int i = 0; i < 2; i++) {
    const char *nome = i ? "addon-b" : "addon-a";
    fontefalha_addon_chave(nome, abasTeste[i].chave, sizeof abasTeste[i].chave);
    strcpy(abasTeste[i].nome, nome);
    strcpy(amostra[i].provedor, nome);
    chaves[i] = abasTeste[i].chave;
    abasTeste[i].estado = i ? ADDON_ABA_BUSCANDO : ADDON_ABA_PRONTO;
    abasTeste[i].ordem = amostra[i].addonOrdem = candidatas[i].ordemAddon = i;
    strcpy(amostra[i].addonChave, chaves[i]); strcpy(candidatas[i].addon, chaves[i]);
    candidatas[i].indice = i; candidatas[i].nativa = 1; candidatas[i].identidade = nome;
  }
  fontefalha_addons_registrar(chaves, 2);
  if (NV_PLAY_PARCIAL_RECUPERACAO < 2) {
    assert(!previaFalhaParcial(alvoTeste, baseTeste, 1));
    assert(!consultas && !preparoRota.tem && !preparo.tem && !fioFonteVivo);
  }
  if (!NV_PLAY_PARCIAL_RECUPERACAO) {
    assert(!previa() && !consultas);
    assert(iniciarPoliticaFonte(-1, 0) && !fontefalha_lista_parcial(fonteFalha));
    fontefalha_sessao_liberar(fonteFalha); fonteFalha = NULL;
  } else {
    testarBloqueios(); testarRecuperacao();
    if (NV_PLAY_PARCIAL_RECUPERACAO == 2) testarFichaParcial();
  }
  testarFicha(); testarFila();
  printf("fonte_decisao_parcial: modo %d OK\n", NV_PLAY_PARCIAL_RECUPERACAO);
  return 0;
}
