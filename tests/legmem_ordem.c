// A série mantém o idioma e a escolha de diálogo ou letreiros mesmo quando
// o MKV seguinte reutiliza o número da faixa. Mesma bancada de #383.
#define main roteiroLegMem
#include "legmemoria.c"
#undef main

#ifdef NDEBUG
#error "legmem_ordem requer assert"
#endif

#ifdef NV_TB_QUEIMA
// Só o backend é simulado. A máscara das faixas com queima vem de faixas.c.
static int ocultaLegMem = -1;
int video_tpk_leg_oculta(int i) { return i == ocultaLegMem; }
int video_tpk_queimar_desejada(void) { return -1; }
int faixasmkv_imagem_overlay(const char *c) { return c && !strcmp(c, "S_HDMV/PGS"); }
#endif

enum Tipo { FULL, FLAG, FORCED, SIGNS, SDH, SDH_NOME, COMUM, LETREIRO, FULL_EN, FORCED_EN };
static const struct {
  const char *nome;
  int forcada, sdh;
  char marcador;
} descr[] = {
  [FULL] = { "Full + Songs", 0, 0, 'c' },
  [FLAG] = { "Portuguese", 1, 0, 'f' },
  [FORCED] = { "Forced", 0, 0, 'f' },
  [SIGNS] = { "Signs & Songs", 0, 0, 'f' },
  [SDH] = { "Portuguese", 0, 1, 'c' },
  [SDH_NOME] = { "Portuguese SDH", 0, 0, 'c' },
  [COMUM] = { "Portuguese", 0, 0, 0 },
  [LETREIRO] = { "", 0, 0, 'f' }, // backend antigo só marca letreiro
  [FULL_EN] = { "English Full", 0, 0, 'c' },
  [FORCED_EN] = { "English", 1, 0, 'f' }
};

static void pista(int i, int numero, enum Tipo t) {
  const char *nome = descr[t].nome;
  int tipo = ling_tipo_legenda(nome, descr[t].forcada, descr[t].sdh);
  faixa(i, t == FULL_EN || t == FORCED_EN ? "eng" : "por", numero, tipo);
  leg[i].letreiro = t == LETREIRO || ling_letreiro(nome, descr[t].forcada);
  snprintf(leg[i].nome, sizeof leg[i].nome, "%s", nome);
  snprintf(leg[i].rotulo, sizeof leg[i].rotulo, "%s", nome);
  strcpy(leg[i].codec, numero < 0 ? "S_HDMV/PGS" : "S_TEXT/UTF8");
}

static int sondaPendente(void) {
  // webOS/TPK anunciam números e idiomas antes de ler nomes e flags.
  for (int j = 0; j < 3; j++) pista(j, j, COMUM);
  ativa = -1; legAuto = 1; legAutoDesde = 0;
  estadoSondaLegMem = pedidosSondaLegMem = 0;
  for (Uint32 t = 1000; t <= 1064; t += 16) legendaAutomatica(t);
  assert(pedidosSondaLegMem == 1);
  return legAuto && ativa == -1 && legOverlayEsperando == -1;
}

// Sem metadados, respeitar o prazo existente. Uma intervenção manual
// durante a leitura encerra o automático, inclusive depois da resposta.
static int limiteOuEscolha(int escolha) {
  titulo("tt1234567:1:1");
  pista(0, 0, FULL);
  aberta = 1; faixas_escolher_embutida(0); aberta = 0;
  titulo("tt1234567:1:2");
  int ok = sondaPendente();
  if (escolha == -2) {
    legendaAutomatica(legAutoDesde + FX_AUTO_EMB_MS - 1);
    ok = ok && legAuto && legOverlayEsperando == -1;
    legendaAutomatica(legAutoDesde + FX_AUTO_EMB_MS);
    ok = ok && !legAuto && legOverlayEsperando == 0;
  } else {
    aberta = 1; faixas_escolher_embutida(escolha); aberta = 0;
    estadoSondaLegMem = 1;
    pista(0, 0, FLAG); pista(1, 1, FULL); pista(2, 2, SDH);
    legendaAutomatica(1500);
    const LegMem *m = legmem_do_titulo(item.imdb);
    ok = ok && !legAuto && legOverlayEsperando == escolha && m &&
         (escolha < 0 ? !strcmp(m->idioma, "none") : m->tipo == 'e' && m->numero == escolha);
  }
  assert(pedidosSondaLegMem == 1);
  estadoSondaLegMem = 2;
  printf("LEGMEM %s 1 %d\n", escolha == -2 ? "prazo" : escolha < 0 ? "desligar" : "manual", ok);
  return !ok;
}

#ifdef NV_TB_QUEIMA
static int comQueima(enum Tipo manual) {
  titulo("tt1234567:1:1");
  pista(0, 0, manual);
  aberta = 1; faixas_escolher_embutida(0); aberta = 0;
  titulo("tt1234567:1:2");
  pista(0, 0, manual == FULL ? SDH : FULL);
  pista(1, 1, manual); strcpy(leg[1].codec, "S_TEXT/ASS");
  pista(2, 2, manual);
  ocultaLegMem = 1;
  int obtida = abrir(-1);
  ocultaLegMem = -1;
  printf("LEGMEM %s 2 %d\n", manual == FULL ? "queima_full" : "queima_flag", obtida);
  return obtida != 2;
}
#endif

static const struct Caso {
  const char *nome, *audio;
  int autoForcada;
  enum Tipo manual, atual[3];
  int esperada, pgs;
  const char *regiao[3];
  int tardia;
} casos[] = {
  { "full_flag",      "eng", 1, FULL, { FLAG, FULL, SDH }, 1 },
  { "full_nome",      "por", 1, FULL, { FORCED, FULL, SDH }, 1 },
  { "full_signs",     "eng", 1, FULL, { SIGNS, SDH, FULL }, 2 },
  { "full_letreiro",  "por", 0, FULL, { LETREIRO, FULL_EN, FULL }, 2 },
  { "flag_full",      "por", 1, FLAG, { FULL, FLAG, SDH }, 1 },
  { "flag_outro",     "eng", 1, FLAG, { FULL, FORCED_EN, FLAG }, 2 },
  { "signs_manual",   "eng", 0, SIGNS, { FULL, SIGNS, SDH }, 1 },
  { "flag_sdh",       "eng", 1, FLAG, { SDH, SIGNS, FULL }, 1 },
  { "sdh_flag",       "por", 1, SDH, { FLAG, SDH, FULL_EN }, 1 },
  { "full_sdh",       "por", 1, FULL, { SDH, FULL, FLAG }, 1 },
  { "sdh_full",       "por", 1, SDH_NOME, { FULL, SDH, FLAG }, 1 },
  { "sdh_dupla",      "por", 1, SDH_NOME, { FULL, SDH, SDH_NOME }, 0 },
  { "full_dupla",     "eng", 1, FULL, { SDH, FULL, FULL }, 0 },
  { "full_so_en",     "eng", 1, FULL, { SDH, FULL_EN, FLAG }, 0 },
  { "sdh_sem_nome",   "eng", 1, SDH, { FULL, SDH, FLAG }, 0 },
  { "full_pgs",       "eng", 1, FULL, { FLAG, FULL, SDH }, 1, 1 },
  { "flag_sem_num",   "eng", 1, FLAG, { FULL_EN, FLAG, FULL }, 1 },
  { "flag_sem_tipo",  "eng", 1, FLAG, { COMUM, FLAG, FULL }, 1 },
  { "flag_sem_pt",    "por", 1, FLAG, { FULL, FORCED_EN, SDH }, -1 },
  { "full_sem_pt",    "eng", 1, FULL, { FLAG, FULL_EN, SIGNS }, -1 },
  { "exata_full",     "por", 1, FULL, { FULL, FULL, FLAG }, 0 },
  { "exata_sdh",      "eng", 1, SDH, { SDH, FULL, FLAG }, 0 },
  { "exata_forcada",  "eng", 0, FLAG, { FLAG, FULL, FORCED }, 0 },
  { "antiga_sem_id",  "eng", 1, COMUM, { FLAG, FULL, SDH }, 0 },
  { "sem_tipo",       "por", 1, FULL, { COMUM, FULL_EN, FLAG }, 0 },
  { "full_br",        "eng", 1, FULL, { SDH, FULL, FULL }, 2, 0, { "pt-BR", "pt-PT", "pt-BR" } },
  { "sdh_br",         "eng", 1, SDH_NOME, { FULL, SDH, SDH }, 2, 0, { "pt-BR", "pt-PT", "pt-BR" } },
  { "full_so_pt",     "eng", 1, FULL, { SDH, FULL, FLAG }, 0, 0, { "pt-BR", "pt-PT", "pt-BR" } },
  { "flag_br",        "eng", 1, FLAG, { FULL, FLAG, FLAG }, 2, 0, { "pt-BR", "pt-PT", "pt-BR" } },
  { "full_tardia",    "eng", 1, FULL, { FLAG, FULL, SDH }, 1, .tardia = 1 },
  { "flag_tardia",    "eng", 1, FLAG, { FULL, SDH, FLAG }, 2, .tardia = 1 },
  { "sdh_tardia",     "eng", 1, SDH_NOME, { FULL, SDH, FLAG }, 1, .tardia = 1 }
};

int main(void) {
  int falhas = 0;
  legmem_definir_perfil(1);
  ling_local_legenda("es");
  nAdds = 0;
  nLeg = 4;
  for (size_t i = 0; i < sizeof casos / sizeof *casos; i++) {
    const struct Caso *c = &casos[i];
    int numero = c->pgs ? -2 : 0;
    forcadaAuto = c->autoForcada;
    strcpy(aud[0].idioma, c->audio);
    titulo("tt1234567:1:1");
    pista(0, numero, c->manual);
    if (c->regiao[0]) strcpy(leg[0].idioma, "pt-BR");
    pista(1, 1, c->manual == FULL ? FLAG : FULL);
    pista(2, 2, SDH);
    pista(3, 3, FULL_EN);
    aberta = 1; faixas_escolher_embutida(0); aberta = 0;
    legmem_definir_perfil(2);
    assert(!legmem_do_titulo("tt1234567"));
    legmem_definir_perfil(1);
    titulo("tt1234567:1:2");
    const LegMem *m = legmem_do_titulo(item.imdb);
    assert(m && m->tipo == 'e' && m->numero == numero);
    assert(!strcmp(m->idioma, c->regiao[0] ? "pt-br" : "por"));
    assert(m->id[0] == descr[c->manual].marcador && !m->id[1]);
    int aguardou = !c->tardia || sondaPendente();
    if (c->tardia) estadoSondaLegMem = 1;
    for (int j = 0; j < 3; j++) {
      pista(j, c->pgs ? -2 - j : j, c->atual[j]);
      if (c->regiao[j]) strcpy(leg[j].idioma, c->regiao[j]);
    }
    if (c->tardia) legendaAutomatica(1500);
    int obtida = c->tardia ? ativa : abrir(-1);
    if (c->tardia) assert(pedidosSondaLegMem == 1);
    estadoSondaLegMem = 2;
    printf("LEGMEM %s %d %d\n", c->nome, c->esperada, obtida);
    if (!aguardou || obtida != c->esperada) falhas++;
    assert(!legAuto && !legExternaId[0]);
    // O automático não substitui a vontade manual nem regrava o novo número.
    legmem_definir_perfil(2);
    legmem_definir_perfil(1);
    m = legmem_do_titulo(item.imdb);
    assert(m && m->numero == numero && m->id[0] == descr[c->manual].marcador);
  }
  falhas += limiteOuEscolha(-2);
  falhas += limiteOuEscolha(2);
  falhas += limiteOuEscolha(-1);
#ifdef NV_TB_QUEIMA
  falhas += comQueima(FULL);
  falhas += comQueima(FLAG);
#endif
  legmem_esquecer();
  return falhas ? 1 : 0;
}
