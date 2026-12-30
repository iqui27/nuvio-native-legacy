/* Cópia privada de testes. Cada execução recebe uma lista antes e depois. */
#define main roteiroLegMem
#include "tests/legmemoria.c"
#undef main
#ifdef NDEBUG
#error "Estes controles exigem assert."
#endif
#ifdef NV_TB_QUEIMA
static int escondida = -1;
int video_tpk_leg_oculta(int i) { return i == escondida; }
int video_tpk_queimar_desejada(void) { return -1; }
int faixasmkv_imagem_overlay(const char *c) { return c && !strcmp(c, "S_HDMV/PGS"); }
#endif

/* u comum sem título, f forçada, s SDH, g completa, l letreiros.
 * As outras letras representam metadados alterados ou incompletos. */
static void lista(const char *plano) {
  assert(strlen(plano) > 0 && strlen(plano) <= sizeof leg / sizeof leg[0]);
  nLeg = (int)strlen(plano);
  for (int i = 0; i < nLeg; ++i) {
    char c = plano[i];
    const char *idi = c == 'e' ? "eng" : c == 'b' || c == 'F' ? "pt-BR" :
                      c == 'p' || c == 'T' ? "pt-PT" : c == 'z' ? "und" : "por";
    int t = strchr("fFTh", c) ? LING_LEG_FORCADA : c == 'l' ? LING_LEG_LETREIROS :
            c == 's' ? LING_LEG_SDH : c == 'g' ? LING_LEG_COMPLETA : LING_LEG_COMUM;
    int num = c == 'd' ? 7 : c == 'D' ? 64 : c == 'm' ? 0 : c == 'j' ? -2 : i;
    faixa(i, idi, num, t);
    leg[i].ordinalMkv = c == 'i' ? -1 : i;
    leg[i].stream_id = -1;
    leg[i].letreiro = t == LING_LEG_FORCADA || t == LING_LEG_LETREIROS || c == 'k';
    strcpy(leg[i].codec, c == 'j' ? "S_HDMV/PGS" : c == 'w' ? "S_TEXT/ASS" : "S_TEXT/UTF8");
    const char *r = ling_tipo_legenda_rotulo(t);
    snprintf(leg[i].rotulo, sizeof leg[i].rotulo, "%s%s%s", ling_nome(idi), r ? "  ·  " : "", r ? r : "");
    if (c == 'n' || c == 'h') { memset(leg[i].nome, 'A', 47); leg[i].nome[47] = 0; }
    if (c == 'r') { memset(leg[i].rotulo, 'r', 47); leg[i].rotulo[47] = 0; }
    if (c == 'x') strcpy(leg[i].nome, "Português (Portugal)");
    if (c == 'q') strcpy(leg[i].rotulo, "Português (Brasil)");
  }
}
static void manual(int i) {
  aberta = 1;
  faixas_escolher_embutida(i);
  aberta = 0;
}
static int resultado(void) {
  return legOverlayEsperando >= 0 ? legOverlayEsperando : ativa;
}

int main(int argc, char **argv) {
  assert(argc == 7);
  const char *inicio = argv[1], *fim = argv[2], *modo = argv[6];
  int escolha = atoi(argv[3]);
  assert(escolha >= -2 && escolha < (int)strlen(inicio));
  forcadaAuto = atoi(argv[5]);
  strcpy(aud[0].idioma, argv[4]);
  legmem_definir_perfil(1);
  ling_local_legenda("pt");
  titulo("tt9900011:1:1");
  lista(inicio);
  if (!strcmp(modo, "origem_incompleta")) estadoSondaLegMem = 0;
  if (escolha != -2) manual(escolha);
  if (!strcmp(modo, "antiga")) {
    LegMem pre = *legmem_do_titulo(item.imdb);
    pre.id[0] = 0;
    legmem_guardar(&pre);
  }
  legmem_definir_perfil(2);
  assert(!legmem_do_titulo(item.imdb) && !legmem_ultima()[0]);
  legmem_definir_perfil(1);
  titulo("tt9900011:1:2");
  const LegMem *m = legmem_do_titulo(item.imdb);
  assert((m != NULL) == (escolha != -2));
  char id[24];
  strcpy(id, m && m->id[0] ? m->id : "-");
  char *antes = dados_ler("legmemoria-p1.txt");
  if (!strcmp(modo, "trocar_perfil")) legmem_definir_perfil(2);
  ativa = legOverlayEsperando = legOverlayNoGo = -1;
  estadoSondaLegMem = 2;
  pedidosSondaLegMem = 0;
  int espera = -1, durante = 0;
  lista(fim);
#ifdef NV_TB_QUEIMA
  if (!strcmp(modo, "queima")) escondida = 1;
#endif
  if (!strncmp(modo, "tardia", 6)) {
    if (strcmp(modo, "tardia_tipada")) lista("uu");
    estadoSondaLegMem = 0;
    legAuto = 1;
    legAutoDesde = 0;
    for (Uint32 t = 1000; t <= 1064; t += 16) legendaAutomatica(t);
    espera = legAuto && legOverlayEsperando < 0 && ativa == -1;
    if (!strcmp(modo, "tardia_prazo")) {
      legendaAutomatica(legAutoDesde + FX_AUTO_EMB_MS - 1);
      assert(!espera || legAuto);
      legendaAutomatica(legAutoDesde + FX_AUTO_EMB_MS);
    } else {
      if (!strcmp(modo, "tardia_desligar")) { manual(-1); durante = 1; }
      if (!strcmp(modo, "tardia_manual")) { manual(0); durante = 1; }
      lista(fim);
      estadoSondaLegMem = 1;
      legendaAutomatica(1500);
    }
    assert(pedidosSondaLegMem == 1);
  } else {
    abrir(-1);
  }
  assert(!legAuto);
  int obtida = resultado();
  int reaberta = -1;
  if (!strcmp(modo, "reprocessar")) {
    lista(inicio);
    reaberta = abrir(-1);
    assert(reaberta == escolha);
  }
  legmem_definir_perfil(2);
  assert(!legmem_do_titulo(item.imdb));
  legmem_definir_perfil(1);
  m = legmem_do_titulo(item.imdb);
  char *depois = dados_ler("legmemoria-p1.txt");
  if (!durante) assert((!antes && !depois) || (antes && depois && !strcmp(antes, depois)));
  else if (!strcmp(modo, "tardia_desligar")) assert(m && !strcmp(m->idioma, "none"));
  else assert(m && m->numero == 0 && !m->id[0]);
  free(antes); free(depois);
  printf("OP\t%s\t%d\t%d\t%d\t%d\n", id, obtida, espera, pedidosSondaLegMem, reaberta);
  return 0;
}
