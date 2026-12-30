/* As decisões são de produção. Vídeo ativo, catálogo e disco de perfil são os
 * substitutos da bancada legmemoria. Nenhuma função do player acessa rede. */
#define main roteiro_do_repositorio
#define faixasmkv_overlay sobreposicao_da_bancada
#include "tests/legmemoria.c"
#undef faixasmkv_overlay
#undef main
#include "audiomemoria.h"

#define N 4
static VideoFaixa som[N];
static int quantSomBancada;
#ifdef TESTE_ROTULO_ANDROID
#include "rotulo_android.h"
#endif

/* A variante nova também notifica o seletor de fontes. Ele não é objeto da prova. */
void stream_continuidade_audio(const char *id, int agora) { (void)id; (void)agora; }

static void listar(const char *caminho) {
  MkvFaixa itens[2 * N + 4];
  unsigned char buf[128 * 1024];
  FILE *arq = fopen(caminho, "rb");
  assert(arq);
  size_t lidos = fread(buf, 1, sizeof buf, arq);
  assert(lidos > 0 && !ferror(arq));
  fclose(arq);
  memset(itens, 0, sizeof itens);
  int n = mkv_faixas_do_trecho(buf, (long)lidos, itens, 2 * N + 4, NULL, 0, NULL);
  int sons = 0, textos = 0;
  for (int i = 0; i < n; i++) {
    sons += itens[i].tipo == 2;
    textos += itens[i].tipo == 17;
  }
  assert(n == sons + N + 1 && (sons == N || sons == 2) && textos == N);
  quantSomBancada = sons;
  memset(som, 0, sizeof som);
  memset(leg, 0, sizeof leg);
  nLeg = N;
  nAdds = 0;
  for (int i = 0; i < N; i++) {
    som[i].numero = leg[i].numero = i;
    leg[i].ordinalMkv = -1;
  }
  int aplicadas = faixasmkv_aplicar(som, sons, leg, N, itens, n);
  assert(aplicadas == sons + N);
  for (int i = 0; i < N; i++) {
    assert(leg[i].ordinalMkv == i);
    if (i < sons) assert(!strcmp(som[i].codec, "A_AC3"));
    assert(!strcmp(leg[i].codec, "S_TEXT/UTF8"));
  }
#ifdef TESTE_ROTULO_ANDROID
  projetarAndroid(itens, n);
#endif
  for (int i = 0; i < N; i++) {
    printf("FX\t%d\t%s\t%d\t%s\t%s\t%d\t%s\n", i, som[i].idioma, som[i].canais,
           som[i].rotulo, leg[i].idioma, leg[i].tipoLeg, leg[i].rotulo);
  }
}

static void selecionar(int guardarAudio, int guardarLegenda) {
  AudioCand candidatos[N];
  for (int i = 0; i < quantSomBancada; i++) {
    const VideoFaixa *f = &som[i];
    candidatos[i] = (AudioCand){ f->idioma, f->codec, f->rotulo, f->canais,
        audioesc_dts_truehd(f->codec, f->rotulo), 1, video_audio_numero_memoria(f) };
  }
  int origem, audio = audioesc_escolher(candidatos, quantSomBancada, &origem);
  assert(audio >= 0 && audio < quantSomBancada && guardarAudio < quantSomBancada);
  if (guardarAudio >= 0) audio = guardarAudio;
  /* O vídeo falso de tests/legmemoria.c só publica a faixa que já toca. */
  aud[0] = som[audio];
  if (guardarAudio >= 0) escolherAudioLembrando(0);
#ifdef TESTE_ROTULO_ANDROID
  if (audioesc_tem_lembrada()) printf("BYTES\t%zu\n", strlen(audioesc_lembrada()->rotulo));
#endif
  int texto = abrir(-1);
  if (guardarLegenda >= 0) {
    aberta = 1;
    faixas_escolher_embutida(guardarLegenda);
    aberta = 0;
    texto = ativa;
    assert(texto == guardarLegenda);
  }
  assert(!legAuto);
  const LegMem *lm = legmem_do_titulo("tt9900011");
  printf("ESCOLHA\t%d\t%d\t%d\t%d\t%d\t%s\n", audio, texto, origem,
         audioesc_tem_lembrada(), lm != NULL, lm && lm->id[0] ? lm->id : "-");
}

int main(int argc, char **argv) {
  assert(argc == 9);
  int ma = atoi(argv[4]), ml = atoi(argv[5]);
  assert(ma >= -1 && ma < N && ml >= -1 && ml < N);
  int modo = atoi(argv[7]), episodio = atoi(argv[8]);
  assert(modo >= 0 && modo <= 2 && (episodio == 0 || episodio == 1));
  modonoite_simular_capacidade(modo == 2 ? MN_CAP_PROCESSA : MN_CAP_ESTEREO);
  modonoite_armar(modo ? MN_SUAVE : MN_DESLIGADO);
  ling_local_audio(argv[3]);
  ling_local_legenda("pt");
  forcadaAuto = 1;
  audioesc_definir_memoria(audiomem_ler, audiomem_gravar);
  audiomem_definir_perfil(1);
  legmem_definir_perfil(1);
  titulo("tt9900011:1:1");
  audioesc_fonte_binge("grupo-A");
  audioesc_titulo("tt9900011:1:1");
  listar(argv[1]);
  selecionar(ma, ml);
  /* Recarregar as tabelas serializadas, sem propagar a escolha automática. */
  audiomem_definir_perfil(2);
  legmem_definir_perfil(2);
  audiomem_definir_perfil(1);
  legmem_definir_perfil(1);
  assert(!audioesc_tem_lembrada());
  const char *proximo = episodio ? "tt9900011:1:2" : "tt9900011:1:1";
  titulo(proximo);
  audioesc_fonte_binge(argv[6]);
  audioesc_titulo(proximo);
  assert(!!audioesc_tem_lembrada() == (ma >= 0));
  assert(!!legmem_do_titulo("tt9900011") == (ml >= 0));
  listar(argv[2]);
  selecionar(-1, -1);
  return 0;
}
